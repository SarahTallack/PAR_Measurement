/**
 * @file ina219.c
 * @brief INA219 Bidirectional Current/Power Monitor Driver Implementation
 * @author STM32 Driver Team
 * @version 1.0.0
 * @date 2024
 */

/* Includes ------------------------------------------------------------------*/
#include "ina219.h"
#include <string.h>
#include <math.h>
#include "usart.h"

/* Private Defines -----------------------------------------------------------*/
#define INA219_CONFIG_RESET_VALUE       0x399F  /* Default reset value */
#define INA219_CALIBRATION_FACTOR       0.04096f /* Internal fixed value */
#define INA219_CURRENT_DIVIDER_MA       1000    /* mA to A conversion */
#define INA219_POWER_MULTIPLIER         20      /* Power LSB = 20 * Current LSB */

/* Configuration Register Bit Positions */
#define INA219_CONFIG_RESET_POS         15
#define INA219_CONFIG_BRNG_POS          13
#define INA219_CONFIG_PG_POS            11
#define INA219_CONFIG_BADC_POS          7
#define INA219_CONFIG_SADC_POS          3
#define INA219_CONFIG_MODE_POS          0

/* Configuration Register Bit Masks */
#define INA219_CONFIG_RESET_MASK        (1U << INA219_CONFIG_RESET_POS)
#define INA219_CONFIG_BRNG_MASK         (1U << INA219_CONFIG_BRNG_POS)
#define INA219_CONFIG_PG_MASK           (0x3U << INA219_CONFIG_PG_POS)
#define INA219_CONFIG_BADC_MASK         (0xFU << INA219_CONFIG_BADC_POS)
#define INA219_CONFIG_SADC_MASK         (0xFU << INA219_CONFIG_SADC_POS)
#define INA219_CONFIG_MODE_MASK         (0x7U << INA219_CONFIG_MODE_POS)

/* Bus Voltage Register Bit Masks */
#define INA219_BUS_VOLTAGE_MASK         0xFFF8  /* Bits 15-3 */
#define INA219_BUS_VOLTAGE_SHIFT        3
#define INA219_BUS_VOLTAGE_LSB          0.004f   /* 4mV */
#define INA219_BUS_CNVR_MASK           0x0002   /* Bit 1 */
#define INA219_BUS_OVF_MASK            0x0001   /* Bit 0 */

/* Shunt Voltage Register */
#define INA219_SHUNT_VOLTAGE_LSB        0.00001f /* 10μV */

/* Timing Constants */
#define INA219_RESET_DELAY_MS           1        /* Reset delay */
#define INA219_CONVERSION_DELAY_MS      1        /* Conversion delay */
#define INA219_REGISTER_DELAY_US        4        /* Register update delay */

/* Private Function Prototypes -----------------------------------------------*/
// static INA219_Error_t INA219_WriteRegister(INA219_Handle_t *handle, 
//                                           INA219_Register_t reg, uint16_t value);
// static INA219_Error_t INA219_ReadRegister(INA219_Handle_t *handle, 
//                                          INA219_Register_t reg, uint16_t *value);
static INA219_Error_t INA219_ModifyRegister(INA219_Handle_t *handle, 
                                           INA219_Register_t reg, 
                                           uint16_t mask, uint16_t value);
static INA219_Error_t INA219_LockDevice(INA219_Handle_t *handle);
static INA219_Error_t INA219_UnlockDevice(INA219_Handle_t *handle);
static int16_t INA219_ConvertToSigned(uint16_t value, uint8_t bits);
// static float INA219_GetShuntVoltageLSB(INA219_PGAGain_t gain);

/* Public Function Implementations -------------------------------------------*/

/**
 * @brief Initialize INA219 device
 * @param handle: Pointer to INA219 handle structure
 * @param hi2c: Pointer to I2C handle (should be hi2c2)
 * @param address: Device I2C address
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Init(INA219_Handle_t *handle, I2C_HandleTypeDef *hi2c, 
                          INA219_Address_t address)
{
    INA219_Error_t error;
    uint16_t configReg;
    
    /* Validate parameters */
    if (handle == NULL || hi2c == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    /* Initialize handle */
    memset(handle, 0, sizeof(INA219_Handle_t));
    handle->hi2c = hi2c;
    handle->address = address;
    handle->timeout = INA219_I2C_TIMEOUT_MS;
    handle->initialized = false;
    
#ifdef INA219_USE_FREERTOS
    /* Create mutex for thread safety */
    handle->mutex = osMutexCreate(NULL);
    if (handle->mutex == NULL) {
        return INA219_ERROR_NOT_READY;
    }
#endif
    
    /* Check if device is present */
    if (HAL_I2C_IsDeviceReady(hi2c, address << 1, 3, handle->timeout) != HAL_OK) {
        return INA219_ERROR_I2C;
    }
    
    /* Read configuration register to verify communication */
    error = INA219_ReadRegister(handle, INA219_REG_CONFIG, &configReg);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Reset device to known state */
    error = INA219_Reset(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Set default configuration */
    handle->config.busRange = INA219_BUS_RANGE_16V;
    handle->config.pgaGain = INA219_PGA_GAIN_4;
    handle->config.busADC = INA219_ADC_12BIT_1S;
    handle->config.shuntADC = INA219_ADC_12BIT_1S;
    handle->config.mode = INA219_MODE_SHUNT_BUS_CONT;

    handle->initialized = true;
    /* Apply default configuration */
    error = INA219_Configure(handle, &handle->config);
    if (error != INA219_OK) {
        return error;
    }
    
    
    return INA219_OK;
}

/**
 * @brief Deinitialize INA219 device
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_DeInit(INA219_Handle_t *handle)
{
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Put device in power-down mode */
    INA219_Sleep(handle);
    
#ifdef INA219_USE_FREERTOS
    /* Delete mutex */
    if (handle->mutex != NULL) {
        osMutexDelete(handle->mutex);
    }
#endif
    
    /* Clear handle */
    memset(handle, 0, sizeof(INA219_Handle_t));
    
    return INA219_OK;
}

/**
 * @brief Reset INA219 device
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Reset(INA219_Handle_t *handle)
{
    INA219_Error_t error;
    uint16_t config = INA219_CONFIG_RESET_MASK;
    
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Write reset bit */
    error = INA219_WriteRegister(handle, INA219_REG_CONFIG, config);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Wait for reset to complete */
    HAL_Delay(INA219_RESET_DELAY_MS);
    
    /* Clear calibration data */
    handle->calibration.calibrationValue = 0;
    handle->calibration.currentLSB = 0;
    handle->calibration.powerLSB = 0;
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    return INA219_OK;
}

/**
 * @brief Configure INA219 device
 * @param handle: Pointer to INA219 handle structure
 * @param config: Pointer to configuration structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Configure(INA219_Handle_t *handle, const INA219_Config_t *config)
{
    INA219_Error_t error;
    uint16_t configReg = 0;
    
    if (handle == NULL || config == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Build configuration register value */
    configReg |= (config->busRange & 0x01) << INA219_CONFIG_BRNG_POS;
    configReg |= (config->pgaGain & 0x03) << INA219_CONFIG_PG_POS;
    configReg |= (config->busADC & 0x0F) << INA219_CONFIG_BADC_POS;
    configReg |= (config->shuntADC & 0x0F) << INA219_CONFIG_SADC_POS;
    configReg |= (config->mode & 0x07) << INA219_CONFIG_MODE_POS;
    
    /* Write configuration register */
    error = INA219_WriteRegister(handle, INA219_REG_CONFIG, configReg);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Store configuration */
    memcpy(&handle->config, config, sizeof(INA219_Config_t));
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    return INA219_OK;
}

/**
 * @brief Calibrate INA219 for specific shunt resistor and current range
 * @param handle: Pointer to INA219 handle structure
 * @param shuntResistor: Shunt resistor value in ohms
 * @param maxExpectedCurrent: Maximum expected current in amperes
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Calibrate(INA219_Handle_t *handle, float shuntResistor, 
                               float maxExpectedCurrent)
{
    INA219_Error_t error;
    INA219_Calibration_t calibration;
    
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Validate parameters */
    if (shuntResistor <= 0 || maxExpectedCurrent <= 0) {
        return INA219_ERROR_INVALID_PARAM;
    }
    
    /* Calculate calibration values */
    error = INA219_CalculateCalibration(shuntResistor, maxExpectedCurrent, &calibration);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Write calibration register */
    error = INA219_WriteRegister(handle, INA219_REG_CALIBRATION, calibration.calibrationValue);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Store calibration data */
    memcpy(&handle->calibration, &calibration, sizeof(INA219_Calibration_t));
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    return INA219_OK;
}

/**
 * @brief Calculate calibration values
 * @param shuntResistor: Shunt resistor value in ohms
 * @param maxExpectedCurrent: Maximum expected current in amperes
 * @param calibration: Pointer to calibration structure to fill
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_CalculateCalibration(float shuntResistor, float maxExpectedCurrent,
                                          INA219_Calibration_t *calibration)
{
    float minCurrentLSB;
    float maxCurrentLSB;
    float currentLSB;
    uint32_t calibrationValue;
    
    if (calibration == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    /* Validate parameters */
    if (shuntResistor <= 0 || maxExpectedCurrent <= 0) {
        return INA219_ERROR_INVALID_PARAM;
    }
    
    /* Calculate minimum and maximum current LSB
     * Min = Max Expected Current / 32767
     * Max = Max Expected Current / 4096
     */
    minCurrentLSB = maxExpectedCurrent / 32767.0f;
    maxCurrentLSB = maxExpectedCurrent / 4096.0f;
    
    /* Choose current LSB - round up to nice number for easier calculations */
    currentLSB = minCurrentLSB;
    
    /* Round to nearest 1mA if current > 1A */
    if (maxExpectedCurrent > 1.0f) {
        currentLSB = ceilf(currentLSB * 1000.0f) / 1000.0f;
    }
    /* Round to nearest 0.1mA if current > 0.1A */
    else if (maxExpectedCurrent > 0.1f) {
        currentLSB = ceilf(currentLSB * 10000.0f) / 10000.0f;
    }
    /* Round to nearest 0.01mA for smaller currents */
    else {
        currentLSB = ceilf(currentLSB * 100000.0f) / 100000.0f;
    }
    
    /* Ensure current LSB is within valid range */
    if (currentLSB > maxCurrentLSB) {
        currentLSB = maxCurrentLSB;
    }
    
    /* Calculate calibration value
     * Cal = trunc(0.04096 / (Current_LSB * RSHUNT))
     */
    calibrationValue = (uint32_t)(INA219_CALIBRATION_FACTOR / (currentLSB * shuntResistor));
    
    /* Ensure calibration value fits in 16 bits */
    if (calibrationValue > 0xFFFF) {
        calibrationValue = 0xFFFF;
    }
    
    /* Fill calibration structure */
    calibration->shuntResistor = shuntResistor;
    calibration->maxExpectedCurrent = maxExpectedCurrent;
    calibration->currentLSB = currentLSB;
    calibration->powerLSB = currentLSB * INA219_POWER_MULTIPLIER;
    calibration->calibrationValue = (uint16_t)calibrationValue;
    
    return INA219_OK;
}

/**
 * @brief Read shunt voltage
 * @param handle: Pointer to INA219 handle structure
 * @param voltage: Pointer to store voltage in volts
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadShuntVoltage(INA219_Handle_t *handle, float *voltage)
{
    INA219_Error_t error;
    uint16_t rawValue;
    int16_t signedValue;
    
    if (handle == NULL || voltage == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read shunt voltage register */
    error = INA219_ReadRegister(handle, INA219_REG_SHUNT_VOLT, &rawValue);
    printf("Shunt: %d\r\n", rawValue);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    /* Convert to signed value based on PGA setting */
    switch (handle->config.pgaGain) {
        case INA219_PGA_GAIN_1:
            signedValue = INA219_ConvertToSigned(rawValue, 13);
            break;
        case INA219_PGA_GAIN_2:
            signedValue = INA219_ConvertToSigned(rawValue, 14);
            break;
        case INA219_PGA_GAIN_4:
            signedValue = INA219_ConvertToSigned(rawValue, 15);
            break;
        case INA219_PGA_GAIN_8:
        default:
            signedValue = (int16_t)rawValue;
            break;
    }
    
    /* Convert to voltage */
    *voltage = (float)signedValue * INA219_SHUNT_VOLTAGE_LSB;
    
    return INA219_OK;
}

/**
 * @brief Read bus voltage
 * @param handle: Pointer to INA219 handle structure
 * @param voltage: Pointer to store voltage in volts
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadBusVoltage(INA219_Handle_t *handle, float *voltage)
{
    INA219_Error_t error;
    uint16_t rawValue;
    
    if (handle == NULL || voltage == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read bus voltage register */
    error = INA219_ReadRegister(handle, INA219_REG_BUS_VOLT, &rawValue);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    /* Check overflow flag */
    if (rawValue & INA219_BUS_OVF_MASK) {
        return INA219_ERROR_OVERFLOW;
    }
    
    /* Extract voltage bits and convert to voltage */
    *voltage = (float)((rawValue & INA219_BUS_VOLTAGE_MASK) >> INA219_BUS_VOLTAGE_SHIFT) * 
               INA219_BUS_VOLTAGE_LSB;
    
    return INA219_OK;
}

/**
 * @brief Read current
 * @param handle: Pointer to INA219 handle structure
 * @param current: Pointer to store current in amperes
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadCurrent(INA219_Handle_t *handle, float *current)
{
    INA219_Error_t error;
    uint16_t rawValue;
    int16_t signedValue;
    
    if (handle == NULL || current == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Check if calibrated */
    if (handle->calibration.calibrationValue == 0) {
        return INA219_ERROR_CALIBRATION;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read current register */
    error = INA219_ReadRegister(handle, INA219_REG_CURRENT, &rawValue);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    /* Convert to signed value */
    signedValue = (int16_t)rawValue;
    
    /* Convert to amperes */
    *current = (float)signedValue * handle->calibration.currentLSB;
    
    return INA219_OK;
}

/**
 * @brief Read power
 * @param handle: Pointer to INA219 handle structure
 * @param power: Pointer to store power in watts
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadPower(INA219_Handle_t *handle, float *power)
{
    INA219_Error_t error;
    uint16_t rawValue;
    
    if (handle == NULL || power == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Check if calibrated */
    if (handle->calibration.calibrationValue == 0) {
        return INA219_ERROR_CALIBRATION;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read power register */
    error = INA219_ReadRegister(handle, INA219_REG_POWER, &rawValue);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    /* Convert to watts */
    *power = (float)rawValue * handle->calibration.powerLSB;
    
    return INA219_OK;
}

/**
 * @brief Read all measurements at once
 * @param handle: Pointer to INA219 handle structure
 * @param measurement: Pointer to measurement structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadAll(INA219_Handle_t *handle, INA219_Measurement_t *measurement)
{
    INA219_Error_t error;
    uint16_t busVoltReg;
    
    if (handle == NULL || measurement == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Clear measurement structure */
    memset(measurement, 0, sizeof(INA219_Measurement_t));
    
    /* Read shunt voltage */
    error = INA219_ReadShuntVoltage(handle, &measurement->shuntVoltage);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read bus voltage and status flags */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    error = INA219_ReadRegister(handle, INA219_REG_BUS_VOLT, &busVoltReg);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    printf("Bus Volt: %d\r\n",busVoltReg);
    
    INA219_UnlockDevice(handle);
    
    /* Extract bus voltage */
    measurement->busVoltage = (float)((busVoltReg & INA219_BUS_VOLTAGE_MASK) >> 
                                     INA219_BUS_VOLTAGE_SHIFT) * INA219_BUS_VOLTAGE_LSB;
    
    /* Extract status flags */
    measurement->overflow = (busVoltReg & INA219_BUS_OVF_MASK) ? true : false;
    measurement->ready = (busVoltReg & INA219_BUS_CNVR_MASK) ? true : false;
    
    /* Read current if calibrated */
    if (handle->calibration.calibrationValue != 0) {
        error = INA219_ReadCurrent(handle, &measurement->current);
        if (error != INA219_OK && error != INA219_ERROR_OVERFLOW) {
            return error;
        }
        
        /* Read power */
        error = INA219_ReadPower(handle, &measurement->power);
        if (error != INA219_OK && error != INA219_ERROR_OVERFLOW) {
            return error;
        }
    }
    
    /* Add timestamp if available */
    measurement->timestamp = HAL_GetTick();
    
    return INA219_OK;
}

/**
 * @brief Put device in sleep mode
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Sleep(INA219_Handle_t *handle)
{
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    return INA219_SetMode(handle, INA219_MODE_POWER_DOWN);
}

/**
 * @brief Wake device from sleep mode
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_Wake(INA219_Handle_t *handle)
{
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    return INA219_SetMode(handle, INA219_MODE_SHUNT_BUS_CONT);
}

/**
 * @brief Set operating mode
 * @param handle: Pointer to INA219 handle structure
 * @param mode: Operating mode
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_SetMode(INA219_Handle_t *handle, INA219_Mode_t mode)
{
    INA219_Error_t error;
    
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Modify mode bits in configuration register */
    error = INA219_ModifyRegister(handle, INA219_REG_CONFIG, 
                                 INA219_CONFIG_MODE_MASK, 
                                 mode << INA219_CONFIG_MODE_POS);
    
    if (error == INA219_OK) {
        handle->config.mode = mode;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    return error;
}

/**
 * @brief Check if conversion is ready
 * @param handle: Pointer to INA219 handle structure
 * @param ready: Pointer to store ready status
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_IsConversionReady(INA219_Handle_t *handle, bool *ready)
{
    INA219_Error_t error;
    uint16_t busVoltReg;
    
    if (handle == NULL || ready == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Lock device */
    error = INA219_LockDevice(handle);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Read bus voltage register */
    error = INA219_ReadRegister(handle, INA219_REG_BUS_VOLT, &busVoltReg);
    if (error != INA219_OK) {
        INA219_UnlockDevice(handle);
        return error;
    }
    
    /* Unlock device */
    INA219_UnlockDevice(handle);
    
    /* Check CNVR bit */
    *ready = (busVoltReg & INA219_BUS_CNVR_MASK) ? true : false;
    
    return INA219_OK;
}

/**
 * @brief Trigger single conversion
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_TriggerConversion(INA219_Handle_t *handle)
{
    INA219_Error_t error;
    INA219_Mode_t currentMode;
    
    if (handle == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    if (!handle->initialized) {
        return INA219_ERROR_NOT_INIT;
    }
    
    /* Store current mode */
    currentMode = handle->config.mode;
    
    /* Check if in triggered mode */
    if (currentMode != INA219_MODE_SHUNT_TRIG && 
        currentMode != INA219_MODE_BUS_TRIG && 
        currentMode != INA219_MODE_SHUNT_BUS_TRIG) {
        /* Switch to triggered mode */
        error = INA219_SetMode(handle, INA219_MODE_SHUNT_BUS_TRIG);
        if (error != INA219_OK) {
            return error;
        }
    }
    
    /* Rewrite mode to trigger conversion */
    error = INA219_SetMode(handle, handle->config.mode);
    
    return error;
}

/**
 * @brief Scan I2C bus for INA219 devices
 * @param hi2c: Pointer to I2C handle
 * @param addresses: Array to store found addresses
 * @param count: Pointer to store count of found devices
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ScanBus(I2C_HandleTypeDef *hi2c, INA219_Address_t *addresses, 
                             uint8_t *count)
{
    uint8_t deviceCount = 0;
    uint8_t i;
    
    if (hi2c == NULL || addresses == NULL || count == NULL) {
        return INA219_ERROR_NULL_PTR;
    }
    
    /* Scan all possible INA219 addresses */
    for (i = INA219_ADDR_40; i <= INA219_ADDR_4F; i++) {
        if (HAL_I2C_IsDeviceReady(hi2c, i << 1, 1, 10) == HAL_OK) {
            addresses[deviceCount++] = (INA219_Address_t)i;
            if (deviceCount >= INA219_MAX_DEVICES) {
                break;
            }
        }
    }
    
    *count = deviceCount;
    return INA219_OK;
}

/**
 * @brief Get error string
 * @param error: Error code
 * @return const char*: Error string
 */
const char* INA219_GetErrorString(INA219_Error_t error)
{
    switch (error) {
        case INA219_OK:
            return "No error";
        case INA219_ERROR_I2C:
            return "I2C communication error";
        case INA219_ERROR_TIMEOUT:
            return "Operation timeout";
        case INA219_ERROR_INVALID_PARAM:
            return "Invalid parameter";
        case INA219_ERROR_NOT_READY:
            return "Device not ready";
        case INA219_ERROR_OVERFLOW:
            return "Math overflow";
        case INA219_ERROR_CALIBRATION:
            return "Calibration error";
        case INA219_ERROR_NULL_PTR:
            return "Null pointer";
        case INA219_ERROR_NOT_INIT:
            return "Device not initialized";
        default:
            return "Unknown error";
    }
}

/* Private Function Implementations ------------------------------------------*/

/**
 * @brief Write register
 * @param handle: Pointer to INA219 handle structure
 * @param reg: Register address
 * @param value: Value to write
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_WriteRegister(INA219_Handle_t *handle, 
                                          INA219_Register_t reg, uint16_t value)
{
    uint8_t data[3];
    HAL_StatusTypeDef status;
    
    /* Prepare data: register address + MSB + LSB */
    data[0] = reg;
    data[1] = (value >> 8) & 0xFF;
    data[2] = value & 0xFF;
    
    /* Write data */
    status = HAL_I2C_Master_Transmit(handle->hi2c, handle->address << 1, 
                                    data, 3, handle->timeout);
    
    if (status != HAL_OK) {
        return INA219_ERROR_I2C;
    }
    
    /* Wait for register update */
    if (reg != INA219_REG_CONFIG) {
        HAL_Delay(1);  /* Small delay for register update */
    }
    
    return INA219_OK;
}

/**
 * @brief Read register
 * @param handle: Pointer to INA219 handle structure
 * @param reg: Register address
 * @param value: Pointer to store read value
 * @return INA219_Error_t: Error code
 */
INA219_Error_t INA219_ReadRegister(INA219_Handle_t *handle, 
                                         INA219_Register_t reg, uint16_t *value)
{
    uint8_t data[2];
    HAL_StatusTypeDef status;
    
    /* Write register address */
    status = HAL_I2C_Master_Transmit(handle->hi2c, handle->address << 1, 
                                    &reg, 1, handle->timeout);
    if (status != HAL_OK) {
        return INA219_ERROR_I2C;
    }
    
    /* Read register data */
    status = HAL_I2C_Master_Receive(handle->hi2c, handle->address << 1, 
                                   data, 2, handle->timeout);
    if (status != HAL_OK) {
        return INA219_ERROR_I2C;
    }
    
    /* Combine MSB and LSB */
    *value = (data[0] << 8) | data[1];
    
    return INA219_OK;
}

/**
 * @brief Modify register bits
 * @param handle: Pointer to INA219 handle structure
 * @param reg: Register address
 * @param mask: Bit mask
 * @param value: New value for masked bits
 * @return INA219_Error_t: Error code
 */
static INA219_Error_t INA219_ModifyRegister(INA219_Handle_t *handle, 
                                           INA219_Register_t reg, 
                                           uint16_t mask, uint16_t value)
{
    INA219_Error_t error;
    uint16_t regValue;
    
    /* Read current register value */
    error = INA219_ReadRegister(handle, reg, &regValue);
    if (error != INA219_OK) {
        return error;
    }
    
    /* Modify bits */
    regValue = (regValue & ~mask) | (value & mask);
    
    /* Write back */
    return INA219_WriteRegister(handle, reg, regValue);
}

/**
 * @brief Lock device for thread safety
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
static INA219_Error_t INA219_LockDevice(INA219_Handle_t *handle)
{
#ifdef INA219_USE_FREERTOS
    if (handle->mutex != NULL) {
        if (osMutexWait(handle->mutex, handle->timeout) != osOK) {
            return INA219_ERROR_TIMEOUT;
        }
    }
#endif
    return INA219_OK;
}

/**
 * @brief Unlock device
 * @param handle: Pointer to INA219 handle structure
 * @return INA219_Error_t: Error code
 */
static INA219_Error_t INA219_UnlockDevice(INA219_Handle_t *handle)
{
#ifdef INA219_USE_FREERTOS
    if (handle->mutex != NULL) {
        osMutexRelease(handle->mutex);
    }
#endif
    return INA219_OK;
}

/**
 * @brief Convert unsigned value to signed based on bit width
 * @param value: Unsigned value
 * @param bits: Number of bits
 * @return int16_t: Signed value
 */
static int16_t INA219_ConvertToSigned(uint16_t value, uint8_t bits)
{
    uint16_t signBit = 1 << (bits - 1);
    uint16_t mask = (1 << bits) - 1;
    
    value &= mask;
    
    if (value & signBit) {
        /* Negative value - extend sign */
        return (int16_t)(value | ~mask);
    } else {
        /* Positive value */
        return (int16_t)value;
    }
}

#ifdef INA219_DEBUG
/**
 * @brief Dump all registers for debugging
 * @param handle: Pointer to INA219 handle structure
 */
void INA219_DumpRegisters(INA219_Handle_t *handle)
{
    uint16_t value;
    INA219_Error_t error;
    
    if (handle == NULL || !handle->initialized) {
        return;
    }
    
    printf("INA219 Register Dump (Address 0x%02X):\n", handle->address);
    
    for (int i = 0; i <= 5; i++) {
        error = INA219_ReadRegister(handle, (INA219_Register_t)i, &value);
        if (error == INA219_OK) {
            printf("  Reg 0x%02X: 0x%04X\n", i, value);
        }
    }
}

/**
 * @brief Print measurement data
 * @param measurement: Pointer to measurement structure
 */
void INA219_PrintMeasurement(const INA219_Measurement_t *measurement)
{
    if (measurement == NULL) {
        return;
    }
    
    printf("INA219 Measurement:\n");
    printf("  Shunt Voltage: %.3f mV\n", measurement->shuntVoltage * 1000);
    printf("  Bus Voltage:   %.3f V\n", measurement->busVoltage);
    printf("  Current:       %.3f A\n", measurement->current);
    printf("  Power:         %.3f W\n", measurement->power);
    printf("  Status:        %s %s\n", 
           measurement->ready ? "Ready" : "Not Ready",
           measurement->overflow ? "Overflow" : "OK");
}
#endif /* INA219_DEBUG */