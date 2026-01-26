/*
 * TMP117.h
 *
 *  Created on: Feb 3, 2025
 *      Author: sarah
 */

#ifndef TMP117_H
#define TMP117_H

#include "stm32l4xx_hal.h"
#include "i2c.h"

// TMP117 I2C Address (default ADD0 = GND)
#define TMP117_I2C_ADDRESS  0x48 << 1  // Left shift for STM32 HAL

// TMP117 Register Addresses
#define TMP117_REG_TEMP     0x00  // Temperature Register
#define TMP117_REG_CONFIG   0x01  // Configuration Register
#define TMP117_REG_DEVICE_ID 0x0F // Device ID Register

// TMP117 Expected Device ID
#define TMP117_DEVICE_ID    0x0117

// Function Prototypes
HAL_StatusTypeDef TMP117_Init(I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef TMP117_GetRawTemperature(I2C_HandleTypeDef *hi2c, uint16_t *raw_value);
float TMP117_ConvertToCelsius(uint16_t raw_value);
HAL_StatusTypeDef TMP117_CheckConnection(I2C_HandleTypeDef *hi2c);

#endif // TMP117_H

