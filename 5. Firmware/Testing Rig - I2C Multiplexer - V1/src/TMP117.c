/*
 * TMP117.c
 *
 *  Created on: Aug 20, 2024
 *      Author: sarah
 */
#include "tmp117.h"

// Function to initialize TMP117 (Checks connection)
HAL_StatusTypeDef TMP117_Init(I2C_HandleTypeDef *hi2c) {
    return TMP117_CheckConnection(hi2c);
}

// Function to check if TMP117 is connected by reading the Device ID
HAL_StatusTypeDef TMP117_CheckConnection(I2C_HandleTypeDef *hi2c) {
    uint8_t reg = TMP117_REG_DEVICE_ID;
    uint8_t data[2];

    if (HAL_I2C_Master_Transmit(hi2c, TMP117_I2C_ADDRESS, &reg, 1, HAL_MAX_DELAY) != HAL_OK) {
        return HAL_ERROR;  // Transmission failed
    }

    if (HAL_I2C_Master_Receive(hi2c, TMP117_I2C_ADDRESS, data, 2, HAL_MAX_DELAY) != HAL_OK) {
        return HAL_ERROR;  // Reception failed
    }

    uint16_t device_id = (data[0] << 8) | data[1];  // Combine bytes

    if (device_id != TMP117_DEVICE_ID) {
        return HAL_ERROR;  // Device ID mismatch
    }

    return HAL_OK;  // Device is connected
}

// Function to get raw temperature value from TMP117
HAL_StatusTypeDef TMP117_GetRawTemperature(I2C_HandleTypeDef *hi2c, uint16_t *raw_value) {
    uint8_t reg = TMP117_REG_TEMP;
    uint8_t data[2];

    if (HAL_I2C_Master_Transmit(hi2c, TMP117_I2C_ADDRESS, &reg, 1, HAL_MAX_DELAY) != HAL_OK) {
        return HAL_ERROR;  // Failed to send register address
    }

    if (HAL_I2C_Master_Receive(hi2c, TMP117_I2C_ADDRESS, data, 2, HAL_MAX_DELAY) != HAL_OK) {
        return HAL_ERROR;  // Failed to receive data
    }

    *raw_value = (data[0] << 8) | data[1];  // Convert to uint16_t

    return HAL_OK;
}

// Function to convert raw temperature data to Celsius
float TMP117_ConvertToCelsius(uint16_t raw_value) {
    return (float)((int16_t)raw_value) * 0.0078125;  // Convert 16-bit signed integer to Celsius
}
