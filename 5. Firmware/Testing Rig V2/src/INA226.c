/*
 * ina226.c - Source file for INA226 Current/Power Monitor Driver
 * Compatible with STM32L4xx HAL libraries
 */

#include "ina226.h"
#include <math.h>
#include <stdio.h>
#define INA226_DEBUG(fmt, ...) printf("[INA226] " fmt "\n", ##__VA_ARGS__)


/* Private constants */
#define INA226_MANUFACTURER_ID     0x5449  // "TI"
#define INA226_DIE_ID             0x2260  // INA226
#define INA226_TIMEOUT_MS         100
#define INA226_SHUNT_VOLTAGE_LSB  2.5e-6f  // 2.5µV per bit
#define INA226_BUS_VOLTAGE_LSB    1.25e-3f // 1.25mV per bit
#define INA226_MAX_CALIBRATION    0x7FFF

/* Private function prototypes */
static INA226_Status_t INA226_WriteRegister(INA226_Handle_t *hina226, uint8_t reg, uint16_t value);
static INA226_Status_t INA226_ReadRegister(INA226_Handle_t *hina226, uint8_t reg, uint16_t *value);

/**
 * @brief Initialize INA226 sensor
 * @param hina226: Pointer to INA226 handle
 * @param hi2c: Pointer to I2C handle
 * @param i2c_addr: I2C 7-bit address
 * @param shunt_ohms: Shunt resistor value in ohms
 * @return INA226_Status_t
 */
INA226_Status_t INA226_Init(INA226_Handle_t *hina226, I2C_HandleTypeDef *hi2c, 
                           uint8_t i2c_addr, float shunt_ohms) {
    if (hina226 == NULL || hi2c == NULL || shunt_ohms <= 0) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    // Initialize handle
    hina226->hi2c = hi2c;
    hina226->i2c_addr = i2c_addr << 1; // Convert to 8-bit address for HAL
    hina226->shunt_ohms = shunt_ohms;
    
    // Verify device presence by reading manufacturer ID
    uint16_t mfg_id;
    if (INA226_ReadManufacturerID(hina226, &mfg_id) != INA226_OK) {
        return INA226_ERROR_I2C;
    }
    
    if (mfg_id != INA226_MANUFACTURER_ID) {
        return INA226_ERROR;
    }
    
    // Reset device
    if (INA226_Reset(hina226) != INA226_OK) {
        return INA226_ERROR;
    }
    
    // Set default configuration
    INA226_Config_t default_config = {
        .avg = INA226_AVG_1,
        .vbus_ct = INA226_CT_1100us,
        .vsh_ct = INA226_CT_1100us,
        .mode = INA226_MODE_SHUNT_BUS_CONTINUOUS
    };
    
    return INA226_Configure(hina226, &default_config);
}

/**
 * @brief Reset INA226 device
 * @param hina226: Pointer to INA226 handle
 * @return INA226_Status_t
 */
INA226_Status_t INA226_Reset(INA226_Handle_t *hina226) {
    if (hina226 == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    INA226_Status_t status = INA226_WriteRegister(hina226, INA226_REG_CONFIG, INA226_CONFIG_RST);
    if (status != INA226_OK) {
        return status;
    }
    
    // Wait for reset to complete
    HAL_Delay(2);
    
    return INA226_OK;
}

/**
 * @brief Configure INA226 settings
 * @param hina226: Pointer to INA226 handle
 * @param config: Pointer to configuration structure
 * @return INA226_Status_t
 */
INA226_Status_t INA226_Configure(INA226_Handle_t *hina226, INA226_Config_t *config) {
    if (hina226 == NULL || config == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    uint16_t config_reg = config->avg | 
                         (config->vbus_ct << 6) | 
                         (config->vsh_ct << 3) | 
                         config->mode;
    
    INA226_Status_t status = INA226_WriteRegister(hina226, INA226_REG_CONFIG, config_reg);
    if (status == INA226_OK) {
        hina226->config = *config;
    }
    
    return status;
}

/**
 * @brief Calibrate INA226 for current and power measurements
 * @param hina226: Pointer to INA226 handle
 * @param max_current: Expected maximum current in amperes
 * @return INA226_Status_t
 */
INA226_Status_t INA226_Calibrate(INA226_Handle_t *hina226, float max_current) {
    if (hina226 == NULL || max_current <= 0) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    // Calculate current LSB: choose power of 10 near max_current/32768
    float current_lsb = max_current / 32768.0f;
    // Round to nearest power of 10
    float log_lsb = log10f(current_lsb);
    float rounded_lsb = roundf(log_lsb);
    current_lsb = powf(10.0f, rounded_lsb);
    // Calculate calibration value
    // CAL = 0.00512 / (Current_LSB × R_shunt)
    float cal_value_float = 0.00512f / (current_lsb * hina226->shunt_ohms);
    uint16_t cal_value = (uint16_t)cal_value_float;
    INA226_DEBUG("%d",cal_value);
    
    // Ensure calibration value is within valid range
    if (cal_value > INA226_MAX_CALIBRATION) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    hina226->current_lsb = current_lsb;
    hina226->cal_value = cal_value;
    
    return INA226_WriteRegister(hina226, INA226_REG_CALIBRATION, cal_value);
}

/**
 * @brief Read manufacturer ID
 * @param hina226: Pointer to INA226 handle
 * @param id: Pointer to store manufacturer ID
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadManufacturerID(INA226_Handle_t *hina226, uint16_t *id) {
    if (hina226 == NULL || id == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    return INA226_ReadRegister(hina226, INA226_REG_MANUFACTURER_ID, id);
}

/**
 * @brief Read die ID
 * @param hina226: Pointer to INA226 handle
 * @param id: Pointer to store die ID
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadDieID(INA226_Handle_t *hina226, uint16_t *id) {
    if (hina226 == NULL || id == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    return INA226_ReadRegister(hina226, INA226_REG_DIE_ID, id);
}

/**
 * @brief Read bus voltage
 * @param hina226: Pointer to INA226 handle
 * @param voltage: Pointer to store voltage in volts
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadBusVoltage(INA226_Handle_t *hina226, float *voltage) {
    if (hina226 == NULL || voltage == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    uint16_t reg_value;
    INA226_Status_t status = INA226_ReadRegister(hina226, INA226_REG_BUS_VOLTAGE, &reg_value);
    
    if (status == INA226_OK) {
        *voltage = (float)reg_value * INA226_BUS_VOLTAGE_LSB;
    }
    
    return status;
}

/**
 * @brief Read shunt voltage
 * @param hina226: Pointer to INA226 handle
 * @param voltage: Pointer to store voltage in volts
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadShuntVoltage(INA226_Handle_t *hina226, float *voltage) {
    if (hina226 == NULL || voltage == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    uint16_t reg_value;
    INA226_Status_t status = INA226_ReadRegister(hina226, INA226_REG_SHUNT_VOLTAGE, &reg_value);
    INA226_DEBUG("%d", reg_value);
    if (status == INA226_OK) {
        // Convert from unsigned to signed
        int16_t signed_value = (int16_t)reg_value;
        *voltage = (float)signed_value * INA226_SHUNT_VOLTAGE_LSB;
    }
    
    return status;
}

/**
 * @brief Read current
 * @param hina226: Pointer to INA226 handle
 * @param current: Pointer to store current in amperes
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadCurrent(INA226_Handle_t *hina226, float *current) {
    if (hina226 == NULL || current == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    if (hina226->current_lsb == 0) {
        return INA226_ERROR; // Calibration required
    }
    
    uint16_t reg_value;
    INA226_Status_t status = INA226_ReadRegister(hina226, INA226_REG_CURRENT, &reg_value);
    
    if (status == INA226_OK) {
        // Convert from unsigned to signed
        int16_t signed_value = (int16_t)reg_value;
        *current = (float)signed_value * hina226->current_lsb;
    }
    
    return status;
}

/**
 * @brief Read power
 * @param hina226: Pointer to INA226 handle
 * @param power: Pointer to store power in watts
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadPower(INA226_Handle_t *hina226, float *power) {
    if (hina226 == NULL || power == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    if (hina226->current_lsb == 0) {
        return INA226_ERROR; // Calibration required
    }
    
    uint16_t reg_value;
    INA226_Status_t status = INA226_ReadRegister(hina226, INA226_REG_POWER, &reg_value);
    
    if (status == INA226_OK) {
        // Power LSB = 25 * Current_LSB
        float power_lsb = 25.0f * hina226->current_lsb;
        *power = (float)reg_value * power_lsb;
    }
    
    return status;
}

/**
 * @brief Read all measurements in one call
 * @param hina226: Pointer to INA226 handle
 * @param bus_voltage: Pointer to store bus voltage in volts
 * @param shunt_voltage: Pointer to store shunt voltage in volts
 * @param current: Pointer to store current in amperes
 * @param power: Pointer to store power in watts
 * @return INA226_Status_t
 */
INA226_Status_t INA226_ReadAll(INA226_Handle_t *hina226, float *bus_voltage, 
                              float *shunt_voltage, float *current, float *power) {
    INA226_Status_t status;
    
    if ((status = INA226_ReadBusVoltage(hina226, bus_voltage)) != INA226_OK) {
        return status;
    }
    
    if ((status = INA226_ReadShuntVoltage(hina226, shunt_voltage)) != INA226_OK) {
        return status;
    }
    
    if ((status = INA226_ReadCurrent(hina226, current)) != INA226_OK) {
        return status;
    }
    
    if ((status = INA226_ReadPower(hina226, power)) != INA226_OK) {
        return status;
    }
    
    return INA226_OK;
}

/* Private Functions */

/**
 * @brief Write to INA226 register
 * @param hina226: Pointer to INA226 handle
 * @param reg: Register address
 * @param value: 16-bit value to write
 * @return INA226_Status_t
 */
static INA226_Status_t INA226_WriteRegister(INA226_Handle_t *hina226, uint8_t reg, uint16_t value) {
    uint8_t data[3];
    data[0] = reg;
    data[1] = (uint8_t)(value >> 8);   // MSB first
    data[2] = (uint8_t)(value & 0xFF); // LSB
    
    HAL_StatusTypeDef hal_status = HAL_I2C_Master_Transmit(hina226->hi2c, hina226->i2c_addr, 
                                                          data, 3, INA226_TIMEOUT_MS);
    
    switch (hal_status) {
        case HAL_OK:
            return INA226_OK;
        case HAL_TIMEOUT:
            return INA226_ERROR_TIMEOUT;
        default:
            return INA226_ERROR_I2C;
    }
}

/**
 * @brief Read from INA226 register
 * @param hina226: Pointer to INA226 handle
 * @param reg: Register address
 * @param value: Pointer to store 16-bit value
 * @return INA226_Status_t
 */
static INA226_Status_t INA226_ReadRegister(INA226_Handle_t *hina226, uint8_t reg, uint16_t *value) {
    uint8_t data[2];
    
    // Send register address
    HAL_StatusTypeDef hal_status = HAL_I2C_Master_Transmit(hina226->hi2c, hina226->i2c_addr, 
                                                          &reg, 1, INA226_TIMEOUT_MS);
    if (hal_status != HAL_OK) {
        return (hal_status == HAL_TIMEOUT) ? INA226_ERROR_TIMEOUT : INA226_ERROR_I2C;
    }
    
    // Read register value
    hal_status = HAL_I2C_Master_Receive(hina226->hi2c, hina226->i2c_addr, 
                                       data, 2, INA226_TIMEOUT_MS);
    if (hal_status != HAL_OK) {
        return (hal_status == HAL_TIMEOUT) ? INA226_ERROR_TIMEOUT : INA226_ERROR_I2C;
    }
    
    *value = ((uint16_t)data[0] << 8) | data[1]; // MSB first
    
    return INA226_OK;
}

/**
 * @brief Debug function to read and print all register values
 * @param hina226: Pointer to INA226 handle
 * @return INA226_Status_t
 */
INA226_Status_t INA226_DebugRegisters(INA226_Handle_t *hina226) {
    if (hina226 == NULL) {
        return INA226_ERROR_INVALID_PARAM;
    }
    
    uint16_t reg_value;
    
    printf("=== INA226 Register Debug ===\n");
    
    // Read all registers
    if (INA226_ReadRegister(hina226, INA226_REG_CONFIG, &reg_value) == INA226_OK) {
        printf("Config:        0x%04X\n", reg_value);
    } else {
        printf("Config:        READ ERROR\n");
        return INA226_ERROR_I2C;
    }
    
    if (INA226_ReadRegister(hina226, INA226_REG_SHUNT_VOLTAGE, &reg_value) == INA226_OK) {
        int16_t signed_val = (int16_t)reg_value;
        float shunt_v = (float)signed_val * INA226_SHUNT_VOLTAGE_LSB * 1000.0f; // Convert to mV
        printf("Shunt Voltage: 0x%04X (%+.3fmV)\n", reg_value, shunt_v);
    } else {
        printf("Shunt Voltage: READ ERROR\n");
    }
    
    if (INA226_ReadRegister(hina226, INA226_REG_BUS_VOLTAGE, &reg_value) == INA226_OK) {
        float bus_v = (float)reg_value * INA226_BUS_VOLTAGE_LSB;
        printf("Bus Voltage:   0x%04X (%.3fV)\n", reg_value, bus_v);
    } else {
        printf("Bus Voltage:   READ ERROR\n");
    }
    
    if (INA226_ReadRegister(hina226, INA226_REG_CALIBRATION, &reg_value) == INA226_OK) {
        printf("Calibration:   0x%04X\n", reg_value);
    } else {
        printf("Calibration:   READ ERROR\n");
    }
    
    if (INA226_ReadRegister(hina226, INA226_REG_CURRENT, &reg_value) == INA226_OK) {
        int16_t signed_val = (int16_t)reg_value;
        float current_ma = (float)signed_val * hina226->current_lsb * 1000.0f; // Convert to mA
        printf("Current:       0x%04X (%.3fmA)\n", reg_value, current_ma);
    } else {
        printf("Current:       READ ERROR\n");
    }
    
    if (INA226_ReadRegister(hina226, INA226_REG_POWER, &reg_value) == INA226_OK) {
        float power_lsb = 25.0f * hina226->current_lsb;
        float power_mw = (float)reg_value * power_lsb * 1000.0f; // Convert to mW
        printf("Power:         0x%04X (%.3fmW)\n", reg_value, power_mw);
    } else {
        printf("Power:         READ ERROR\n");
    }
    
    printf("Current LSB:   %.2e A\n", hina226->current_lsb);
    printf("Cal Value:     %d\n", hina226->cal_value);
    printf("=============================\n");
    
    return INA226_OK;
}
