/*
 * ina226.h - Header file for INA226 Current/Power Monitor Driver
 * Compatible with STM32L4xx HAL libraries
 */

#ifndef INA226_H
#define INA226_H

#include "stm32l4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* INA226 I2C Address (7-bit) - depends on A1, A0 pins */
#define INA226_I2C_ADDR_DEFAULT    0x40  // A1=GND, A0=GND
#define INA226_I2C_ADDR_A0_VS      0x41  // A1=GND, A0=VS
#define INA226_I2C_ADDR_A0_SDA     0x42  // A1=GND, A0=SDA
#define INA226_I2C_ADDR_A0_SCL     0x43  // A1=GND, A0=SCL
#define INA226_I2C_ADDR_A1_VS      0x44  // A1=VS, A0=GND

/* INA226 Register Addresses */
#define INA226_REG_CONFIG          0x00
#define INA226_REG_SHUNT_VOLTAGE   0x01
#define INA226_REG_BUS_VOLTAGE     0x02
#define INA226_REG_POWER           0x03
#define INA226_REG_CURRENT         0x04
#define INA226_REG_CALIBRATION     0x05
#define INA226_REG_MASK_ENABLE     0x06
#define INA226_REG_ALERT_LIMIT     0x07
#define INA226_REG_MANUFACTURER_ID 0xFE
#define INA226_REG_DIE_ID          0xFF

/* Configuration Register Bits */
#define INA226_CONFIG_RST          0x8000  // Reset bit
#define INA226_CONFIG_AVG_MASK     0x0E00  // Averaging mode mask
#define INA226_CONFIG_VBUSCT_MASK  0x01C0  // Bus voltage conversion time mask
#define INA226_CONFIG_VSHCT_MASK   0x0038  // Shunt voltage conversion time mask
#define INA226_CONFIG_MODE_MASK    0x0007  // Operating mode mask

/* Averaging Options */
typedef enum {
    INA226_AVG_1     = 0x0000,
    INA226_AVG_4     = 0x0200,
    INA226_AVG_16    = 0x0400,
    INA226_AVG_64    = 0x0600,
    INA226_AVG_128   = 0x0800,
    INA226_AVG_256   = 0x0A00,
    INA226_AVG_512   = 0x0C00,
    INA226_AVG_1024  = 0x0E00
} INA226_Averaging_t;

/* Conversion Time Options */
typedef enum {
    INA226_CT_140us   = 0x0000,
    INA226_CT_204us   = 0x0001,
    INA226_CT_332us   = 0x0002,
    INA226_CT_588us   = 0x0003,
    INA226_CT_1100us  = 0x0004,
    INA226_CT_2116us  = 0x0005,
    INA226_CT_4156us  = 0x0006,
    INA226_CT_8244us  = 0x0007
} INA226_ConvTime_t;

/* Operating Mode Options */
typedef enum {
    INA226_MODE_POWER_DOWN          = 0x0000,
    INA226_MODE_SHUNT_TRIGGERED     = 0x0001,
    INA226_MODE_BUS_TRIGGERED       = 0x0002,
    INA226_MODE_SHUNT_BUS_TRIGGERED = 0x0003,
    INA226_MODE_POWER_DOWN2         = 0x0004,
    INA226_MODE_SHUNT_CONTINUOUS    = 0x0005,
    INA226_MODE_BUS_CONTINUOUS      = 0x0006,
    INA226_MODE_SHUNT_BUS_CONTINUOUS = 0x0007
} INA226_Mode_t;

/* INA226 Configuration Structure */
typedef struct {
    INA226_Averaging_t avg;
    INA226_ConvTime_t vbus_ct;
    INA226_ConvTime_t vsh_ct;
    INA226_Mode_t mode;
} INA226_Config_t;

/* INA226 Handle Structure */
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t i2c_addr;
    float shunt_ohms;
    float current_lsb;
    uint16_t cal_value;
    INA226_Config_t config;
} INA226_Handle_t;

/* Function Return Status */
typedef enum {
    INA226_OK = 0,
    INA226_ERROR,
    INA226_ERROR_I2C,
    INA226_ERROR_TIMEOUT,
    INA226_ERROR_INVALID_PARAM
} INA226_Status_t;

/* Function Prototypes */
INA226_Status_t INA226_Init(INA226_Handle_t *hina226, I2C_HandleTypeDef *hi2c, 
                           uint8_t i2c_addr, float shunt_ohms);
INA226_Status_t INA226_Reset(INA226_Handle_t *hina226);
INA226_Status_t INA226_Configure(INA226_Handle_t *hina226, INA226_Config_t *config);
INA226_Status_t INA226_Calibrate(INA226_Handle_t *hina226, float max_current);
INA226_Status_t INA226_ReadManufacturerID(INA226_Handle_t *hina226, uint16_t *id);
INA226_Status_t INA226_ReadDieID(INA226_Handle_t *hina226, uint16_t *id);
INA226_Status_t INA226_ReadBusVoltage(INA226_Handle_t *hina226, float *voltage);
INA226_Status_t INA226_ReadShuntVoltage(INA226_Handle_t *hina226, float *voltage);
INA226_Status_t INA226_ReadCurrent(INA226_Handle_t *hina226, float *current);
INA226_Status_t INA226_ReadPower(INA226_Handle_t *hina226, float *power);
INA226_Status_t INA226_ReadAll(INA226_Handle_t *hina226, float *bus_voltage, 
                              float *shunt_voltage, float *current, float *power);
INA226_Status_t INA226_DebugRegisters(INA226_Handle_t *hina226);
#endif /* INA226_H */