/**
 * @file veml3328.c
 * @brief VEML3328 RGBCIR Color Sensor Driver Source File
 * @author STM32 Embedded Systems Engineer
 * @version 1.0
 * @date 2024
 * 
 * @details Implementation of the VEML3328 driver functions for STM32 HAL
 */

#include "veml3328.h"
#include "usart.h"
#include "stdio.h"
#include <string.h>
#include <math.h>

/* Private constants ---------------------------------------------------------*/
#define VEML3328_WRITE_ADDR (VEML3328_I2C_ADDR << 1)
#define VEML3328_READ_ADDR  ((VEML3328_I2C_ADDR << 1) | 0x01)

/* Private function prototypes -----------------------------------------------*/
static HAL_StatusTypeDef VEML3328_UpdateConfigRegister(VEML3328_Handle_t *handle);
static uint16_t VEML3328_BuildConfigRegister(VEML3328_Config_t *config);

/* Initialization and Configuration Functions --------------------------------*/
 /**
  * @brief Initialize the VEML3328 sensor
  * @param handle Pointer to VEML3328 handle structure
  * @param hi2c Pointer to I2C handle
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_Init(VEML3328_Handle_t *handle, I2C_HandleTypeDef *hi2c)
 {
     HAL_StatusTypeDef status;
     
     if (handle == NULL || hi2c == NULL) {
         return HAL_ERROR;
     }
     
     /* Initialize handle */
     memset(handle, 0, sizeof(VEML3328_Handle_t));
     handle->hi2c = hi2c;
     handle->initialized = false;
     
     /* Check if device is present */
     status = HAL_I2C_IsDeviceReady(hi2c, VEML3328_WRITE_ADDR, 3, VEML3328_I2C_TIMEOUT);
     if (status != HAL_OK) {
         handle->last_error = status;
         return status;
     }
     
     /* Verify device ID */
     status = VEML3328_VerifyDevice(handle);
     if (status != HAL_OK) {
         return status;
     }
     
     /* Set default configuration */
     status = VEML3328_SetDefaults(handle);
     if (status != HAL_OK) {
         return status;
     }

     handle->initialized = true;

     /* Power on the device */
     status = VEML3328_PowerOn(handle);
     if (status != HAL_OK) {
        handle->initialized = false;
        handle->last_error = status;
         return status;
     }
     
     /* Wait for sensor to stabilize */
     HAL_Delay(VEML3328_GetMeasurementTime(handle) + 50);
     
     return HAL_OK;
 }
 
 /**
  * @brief Deinitialize the VEML3328 sensor
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_DeInit(VEML3328_Handle_t *handle)
 {
     HAL_StatusTypeDef status;
     
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Power off the device */
     status = VEML3328_PowerOff(handle);
     if (status != HAL_OK) {
         handle->last_error = status;
         return status;
     }
     
     handle->initialized = false;
     return HAL_OK;
 }
 
 /**
  * @brief Configure the VEML3328 sensor
  * @param handle Pointer to VEML3328 handle structure
  * @param config Pointer to configuration structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_Configure(VEML3328_Handle_t *handle, VEML3328_Config_t *config)
 {
     if (handle == NULL || config == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Copy configuration */
     memcpy(&handle->config, config, sizeof(VEML3328_Config_t));
     
     /* Build and write configuration register */
     handle->conf_register = VEML3328_BuildConfigRegister(config);
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Get current configuration
  * @param handle Pointer to VEML3328 handle structure
  * @param config Pointer to configuration structure to fill
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_GetConfiguration(VEML3328_Handle_t *handle, VEML3328_Config_t *config)
 {
     if (handle == NULL || config == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Copy current configuration */
     memcpy(config, &handle->config, sizeof(VEML3328_Config_t));
     
     return HAL_OK;
 }
 
 /**
  * @brief Set default configuration
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef 
 VEML3328_SetDefaults(VEML3328_Handle_t *handle)
 {
     if (handle == NULL) {
         return HAL_ERROR;
     }
     
     /* Set default configuration */
     handle->config.integration_time = VEML3328_IT_50MS;
     handle->config.digital_gain = VEML3328_DG_1X;
     handle->config.gain = VEML3328_GAIN_1X;
     handle->config.sensitivity = VEML3328_SENS_HIGH;
     handle->config.mode = VEML3328_MODE_AUTO;
     handle->config.power_mode = VEML3328_POWER_ON;
     
     /* Build configuration register */
     handle->conf_register = VEML3328_BuildConfigRegister(&handle->config);
     
     return HAL_OK;
 }
 
 /* Power Management Functions ------------------------------------------------*/
 
 /**
  * @brief Set power mode
  * @param handle Pointer to VEML3328 handle structure
  * @param mode Power mode
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetPowerMode(VEML3328_Handle_t *handle, VEML3328_PowerMode_t mode)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }

     handle->config.power_mode = mode;
     
     /* Clear all power bits first */
     handle->conf_register &= ~(VEML3328_CONF_SD0 | VEML3328_CONF_SD1 | VEML3328_CONF_SD_ALS);
     
     switch (mode) {
         case VEML3328_POWER_ON:
             /* SD0 = 0, SD1 = 0 */
             break;
             
         case VEML3328_POWER_SHUTDOWN:
             /* SD0 = 1, SD1 = 1 */
             handle->conf_register |= (VEML3328_CONF_SD0 | VEML3328_CONF_SD1);
             break;
             
         case VEML3328_POWER_ALS_ONLY:
             /* SD_ALS = 1 */
             handle->conf_register |= VEML3328_CONF_SD_ALS;
             break;
             
         default:
             return HAL_ERROR;
     }
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Power on the sensor
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_PowerOn(VEML3328_Handle_t *handle)
 {
    return VEML3328_SetPowerMode(handle, VEML3328_POWER_ON);
 }
 
 /**
  * @brief Power off the sensor
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_PowerOff(VEML3328_Handle_t *handle)
 {
     return VEML3328_SetPowerMode(handle, VEML3328_POWER_SHUTDOWN);
 }
 
 /* Measurement Functions -----------------------------------------------------*/
 
 /**
  * @brief Read all color channels
  * @param handle Pointer to VEML3328 handle structure
  * @param data Pointer to data structure to fill
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_ReadAllChannels(VEML3328_Handle_t *handle, VEML3328_Data_t *data)
 {
     HAL_StatusTypeDef status;
     
     if (handle == NULL || data == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Read all channels */
     status = VEML3328_ReadSingleChannel(handle, VEML3328_CHANNEL_CLEAR, &data->clear);
     if (status != HAL_OK) return status;
     
     status = VEML3328_ReadSingleChannel(handle, VEML3328_CHANNEL_RED, &data->red);
     if (status != HAL_OK) return status;
     
     status = VEML3328_ReadSingleChannel(handle, VEML3328_CHANNEL_GREEN, &data->green);
     if (status != HAL_OK) return status;
     
     status = VEML3328_ReadSingleChannel(handle, VEML3328_CHANNEL_BLUE, &data->blue);
     if (status != HAL_OK) return status;
     
     status = VEML3328_ReadSingleChannel(handle, VEML3328_CHANNEL_IR, &data->ir);
     
     return status;
 }
 
 /**
  * @brief Read single color channel
  * @param handle Pointer to VEML3328 handle structure
  * @param channel Channel to read
  * @param value Pointer to store the value
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_ReadSingleChannel(VEML3328_Handle_t *handle, VEML3328_Channel_t channel, uint16_t *value)
 {
     if (handle == NULL || value == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     return VEML3328_ReadRegister(handle, (uint8_t)channel, value);
 }
 
 /**
  * @brief Trigger a single measurement (active force mode only)
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_TriggerMeasurement(VEML3328_Handle_t *handle)
 {
     HAL_StatusTypeDef status;
     
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Check if in active force mode */
     if (handle->config.mode != VEML3328_MODE_ACTIVE) {
         return HAL_ERROR;
     }
     
     /* Set trigger bit */
     handle->conf_register |= VEML3328_CONF_TRIG;
     status = VEML3328_UpdateConfigRegister(handle);
     
     /* Trigger bit automatically resets */
     if (status == HAL_OK) {
         handle->conf_register &= ~VEML3328_CONF_TRIG;
     }
     
     return status;
 }
 
 /**
  * @brief Check if measurement is ready (for active force mode)
  * @param handle Pointer to VEML3328 handle structure
  * @return true if ready, false otherwise
  */
 bool VEML3328_IsMeasurementReady(VEML3328_Handle_t *handle)
 {
     uint16_t conf_reg;
     HAL_StatusTypeDef status;
     
     if (handle == NULL || !handle->initialized) {
         return false;
     }
     
     /* In auto mode, always ready */
     if (handle->config.mode == VEML3328_MODE_AUTO) {
         return true;
     }
     
     /* Read configuration register */
     status = VEML3328_ReadRegister(handle, VEML3328_REG_CONF, &conf_reg);
     if (status != HAL_OK) {
         return false;
     }
     
     /* Check if trigger bit is cleared */
     return !(conf_reg & VEML3328_CONF_TRIG);
 }
 
 /* Individual Configuration Functions ----------------------------------------*/
 
 /**
  * @brief Set integration time
  * @param handle Pointer to VEML3328 handle structure
  * @param time Integration time setting
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetIntegrationTime(VEML3328_Handle_t *handle, VEML3328_IntegrationTime_t time)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     handle->config.integration_time = time;
     
     /* Update register */
     handle->conf_register &= ~VEML3328_CONF_IT_MASK;
     handle->conf_register |= ((uint16_t)time << VEML3328_CONF_IT_POS);
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Set digital gain
  * @param handle Pointer to VEML3328 handle structure
  * @param gain Digital gain setting
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetDigitalGain(VEML3328_Handle_t *handle, VEML3328_DigitalGain_t gain)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     handle->config.digital_gain = gain;
     
     /* Update register */
     handle->conf_register &= ~VEML3328_CONF_DG_MASK;
     handle->conf_register |= ((uint16_t)gain << VEML3328_CONF_DG_POS);
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Set gain
  * @param handle Pointer to VEML3328 handle structure
  * @param gain Gain setting
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetGain(VEML3328_Handle_t *handle, VEML3328_Gain_t gain)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     handle->config.gain = gain;
     
     /* Update register */
     handle->conf_register &= ~VEML3328_CONF_GAIN_MASK;
     handle->conf_register |= ((uint16_t)gain << VEML3328_CONF_GAIN_POS);
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Set sensitivity mode
  * @param handle Pointer to VEML3328 handle structure
  * @param sensitivity Sensitivity setting
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetSensitivity(VEML3328_Handle_t *handle, VEML3328_Sensitivity_t sensitivity)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     handle->config.sensitivity = sensitivity;
     
     /* Update register */
     if (sensitivity == VEML3328_SENS_LOW) {
         handle->conf_register |= VEML3328_CONF_SENS;
     } else {
         handle->conf_register &= ~VEML3328_CONF_SENS;
     }
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /**
  * @brief Set measurement mode
  * @param handle Pointer to VEML3328 handle structure
  * @param mode Measurement mode
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SetMode(VEML3328_Handle_t *handle, VEML3328_Mode_t mode)
 {
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     handle->config.mode = mode;
     
     /* Update register */
     if (mode == VEML3328_MODE_ACTIVE) {
         handle->conf_register |= VEML3328_CONF_AF;
     } else {
         handle->conf_register &= ~VEML3328_CONF_AF;
     }
     
     return VEML3328_UpdateConfigRegister(handle);
 }
 
 /* Utility Functions ---------------------------------------------------------*/
 
 /**
  * @brief Verify device ID
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_VerifyDevice(VEML3328_Handle_t *handle)
 {
     uint16_t device_id;
     HAL_StatusTypeDef status;
     
     if (handle == NULL) {
         return HAL_ERROR;
     }
     
     /* Read device ID */
     status = VEML3328_ReadRegister(handle, VEML3328_REG_ID, &device_id);
     if (status != HAL_OK) {
         handle->last_error = status;
         return status;
     }
    //  printf("%04X\r\n", device_id);
     
     /* Check device ID (only lower byte is valid) */
     if ((device_id & 0xFF) != VEML3328_DEVICE_ID) {
         handle->last_error = HAL_ERROR;
         return HAL_ERROR;
     }
     
     return HAL_OK;
 }
 
 /**
  * @brief Perform soft reset
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_SoftReset(VEML3328_Handle_t *handle)
 {
     HAL_StatusTypeDef status;
     
     if (handle == NULL || !handle->initialized) {
         return HAL_ERROR;
     }
     
     /* Power off */
     status = VEML3328_PowerOff(handle);
     if (status != HAL_OK) {
         return status;
     }
     
     /* Wait a bit */
     HAL_Delay(10);
     
     /* Restore defaults and power on */
     status = VEML3328_SetDefaults(handle);
     if (status != HAL_OK) {
         return status;
     }
     
     return VEML3328_PowerOn(handle);
 }
 
 /**
  * @brief Get measurement time based on current integration time
  * @param handle Pointer to VEML3328 handle structure
  * @return Measurement time in milliseconds
  */
 uint32_t VEML3328_GetMeasurementTime(VEML3328_Handle_t *handle)
 {
     if (handle == NULL) {
         return 0;
     }
     
     switch (handle->config.integration_time) {
         case VEML3328_IT_50MS:
             return 50;
         case VEML3328_IT_100MS:
             return 100;
         case VEML3328_IT_200MS:
             return 200;
         case VEML3328_IT_400MS:
             return 400;
         default:
             return 100;
     }
 }
 
 /**
  * @brief Get last error code
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status of last error
  */
 HAL_StatusTypeDef VEML3328_GetLastError(VEML3328_Handle_t *handle)
 {
     if (handle == NULL) {
         return HAL_ERROR;
     }
     
     return handle->last_error;
 }
 
 /* Calibration and Conversion Functions --------------------------------------*/
 
 /**
  * @brief Convert green channel counts to lux
  * @param handle Pointer to VEML3328 handle structure
  * @param green_counts Green channel raw counts
  * @return Lux value
  */
 float VEML3328_ConvertToLux(VEML3328_Handle_t *handle, uint16_t green_counts)
 {
     float lux;
     float gain_factor = 1.0f;
     float dg_factor = 1.0f;
     float sens_factor = 1.0f;
     float it_factor = 1.0f;
     
     if (handle == NULL) {
         return 0.0f;
     }
     
     /* Calculate gain factor */
     switch (handle->config.gain) {
         case VEML3328_GAIN_0_5X:
             gain_factor = 2.0f;
             break;
         case VEML3328_GAIN_1X:
             gain_factor = 1.0f;
             break;
         case VEML3328_GAIN_2X:
             gain_factor = 0.5f;
             break;
         case VEML3328_GAIN_4X:
             gain_factor = 0.25f;
             break;
     }
     
     /* Calculate digital gain factor */
     switch (handle->config.digital_gain) {
         case VEML3328_DG_1X:
             dg_factor = 1.0f;
             break;
         case VEML3328_DG_2X:
             dg_factor = 0.5f;
             break;
         case VEML3328_DG_4X:
             dg_factor = 0.25f;
             break;
     }
     
     /* Calculate sensitivity factor */
     if (handle->config.sensitivity == VEML3328_SENS_LOW) {
         sens_factor = 3.0f;
     }
     
     /* Calculate integration time factor */
     switch (handle->config.integration_time) {
         case VEML3328_IT_50MS:
             it_factor = 2.0f;
             break;
         case VEML3328_IT_100MS:
             it_factor = 1.0f;
             break;
         case VEML3328_IT_200MS:
             it_factor = 0.5f;
             break;
         case VEML3328_IT_400MS:
             it_factor = 0.25f;
             break;
     }
     
     /* Calculate lux (based on datasheet typical values) */
     lux = (float)green_counts * gain_factor * dg_factor * sens_factor * it_factor * 0.003f;
     
     return lux;
 }
 
 /**
  * @brief Calculate color temperature and tint from RGBC data
  * @param data Pointer to measurement data
  * @param temperature Pointer to store color temperature (K)
  * @param tint Pointer to store tint value
  */
 void VEML3328_CalculateColorTemperature(VEML3328_Data_t *data, float *temperature, float *tint)
 {
     float r, g, b;
     float x, y;
     float n;
     float cct;
     
     if (data == NULL || temperature == NULL || tint == NULL) {
         return;
     }
     
     /* Normalize RGB values */
     r = (float)data->red;
     g = (float)data->green;
     b = (float)data->blue;
     
     /* Prevent division by zero */
     if ((r + g + b) == 0) {
         *temperature = 0;
         *tint = 0;
         return;
     }
     
     /* Calculate chromaticity coordinates */
     x = (0.649926f * r - 0.234631f * g - 0.415295f * b) / (r + g + b);
     y = (-0.146909f * r + 0.915577f * g + 0.231332f * b) / (r + g + b);
     
     /* Calculate CCT using McCamy's formula */
     if (y != 0) {
         n = (x - 0.3320f) / (y - 0.1858f);
         cct = -449.0f * n * n * n + 3525.0f * n * n - 6823.3f * n + 5520.33f;
         *temperature = cct;
         
         /* Calculate tint (green-magenta deviation) */
         *tint = 1000.0f * (y - (-0.00193f * x + 0.38424f));
     } else {
         *temperature = 0;
         *tint = 0;
     }
 }
 
 /* Low-level Register Access Functions ---------------------------------------*/
 
 /**
  * @brief Write to register
  * @param handle Pointer to VEML3328 handle structure
  * @param reg Register address
  * @param value Value to write
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_WriteRegister(VEML3328_Handle_t *handle, uint8_t reg, uint16_t value)
 {
     uint8_t data[3];
     HAL_StatusTypeDef status;
     
     if (handle == NULL) {
         return HAL_ERROR;
     }
     
     /* Prepare data: command code + data low + data high */
     data[0] = reg;
     data[1] = value & 0xFF;        /* LSB */
     data[2] = (value >> 8) & 0xFF; /* MSB */
    //  printf("about to config\r\n");
     /* Send data */
     status = HAL_I2C_Master_Transmit(handle->hi2c, VEML3328_WRITE_ADDR, data, 3, VEML3328_I2C_TIMEOUT);
     
     if (status != HAL_OK) {
         handle->last_error = status;
     }
     
     return status;
 }
 
 /**
  * @brief Read from register
  * @param handle Pointer to VEML3328 handle structure
  * @param reg Register address
  * @param value Pointer to store the value
  * @return HAL status
  */
 HAL_StatusTypeDef VEML3328_ReadRegister(VEML3328_Handle_t *handle, uint8_t reg, uint16_t *value)
 {
     uint8_t data[2];
     HAL_StatusTypeDef status;
     
     if (handle == NULL || value == NULL) {
         return HAL_ERROR;
     }
     
    //  /* Send register address */
    //  status = HAL_I2C_Master_Transmit(handle->hi2c, VEML3328_WRITE_ADDR, &reg, 1, VEML3328_I2C_TIMEOUT);
    //  if (status != HAL_OK) {
    //      handle->last_error = status;
    //      return status;
    //  }
     
     /* Read data */
    //  status = HAL_I2C_Master_Receive(handle->hi2c, VEML3328_READ_ADDR, data, 2, VEML3328_I2C_TIMEOUT);

    status = HAL_I2C_Mem_Read(handle->hi2c, VEML3328_READ_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data, 2, VEML3328_I2C_TIMEOUT);
     if (status != HAL_OK) {
         handle->last_error = status;
         return status;
     }
     
     /* Combine bytes (LSB first) */
     *value = ((uint16_t)data[1] << 8) | data[0];
     
     return HAL_OK;
 }
 
 /* Private Functions ---------------------------------------------------------*/
 
 /**
  * @brief Update configuration register
  * @param handle Pointer to VEML3328 handle structure
  * @return HAL status
  */
 static HAL_StatusTypeDef VEML3328_UpdateConfigRegister(VEML3328_Handle_t *handle)
 {
     return VEML3328_WriteRegister(handle, VEML3328_REG_CONF, handle->conf_register);
 }
 
 /**
  * @brief Build configuration register value from config structure
  * @param config Pointer to configuration structure
  * @return Configuration register value
  */
 static uint16_t VEML3328_BuildConfigRegister(VEML3328_Config_t *config)
 {
     uint16_t reg = 0;
     
     /* Integration time */
     reg |= ((uint16_t)config->integration_time << VEML3328_CONF_IT_POS);
     
     /* Digital gain */
     reg |= ((uint16_t)config->digital_gain << VEML3328_CONF_DG_POS);
     
     /* Gain */
     reg |= ((uint16_t)config->gain << VEML3328_CONF_GAIN_POS);
     
     /* Sensitivity */
     if (config->sensitivity == VEML3328_SENS_LOW) {
         reg |= VEML3328_CONF_SENS;
     }
     
     /* Mode */
     if (config->mode == VEML3328_MODE_ACTIVE) {
         reg |= VEML3328_CONF_AF;
     }
     
     /* Power mode */
     switch (config->power_mode) {
         case VEML3328_POWER_SHUTDOWN:
             reg |= (VEML3328_CONF_SD0 | VEML3328_CONF_SD1);
             break;
         case VEML3328_POWER_ALS_ONLY:
             reg |= VEML3328_CONF_SD_ALS;
             break;
         default:
             /* POWER_ON: all bits stay 0 */
             break;
     }
     
     return reg;
 }