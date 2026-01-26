/*
 * TCA9548APWR.c
 *
 *  Created on: Aug 20, 2024
 *      Author: sarah
 */
#include "TCA9548APWR.h"
#include "stm32l4xx_hal.h"
#include "gpio.h"
// #include "Waveshare_AS7341.h"

// Arrays to store detected TCA9548A multiplexers
uint8_t TCA_Addresses[MAX_MULTIPLEXERS];
uint8_t tca_count;

// 3D Array to store detected I2C device addresses per multiplexer/channel
uint8_t i2c_devices[MAX_MULTIPLEXERS][MAX_I2C_CHANNELS][MAX_DEVICES_PER_CHANNEL];
uint8_t i2c_device_count[MAX_MULTIPLEXERS][MAX_I2C_CHANNELS]; 

void Detect_TCA_Multiplexers(I2C_HandleTypeDef *hi2c)
{
  tca_count = 0;
  for (uint8_t addr = TCA_ADDRESS_1; addr <= TCA_ADDRESS_8; addr++) 
  {
    if (HAL_I2C_IsDeviceReady(hi2c, (addr << 1), 1, HAL_MAX_DELAY) == HAL_OK) 
    {
      TCA_Addresses[tca_count++] = addr;
      printf(" - Found TCA9548A at 0x%02X\r\n", addr);
    }
  }

  if (tca_count == 0) {
    printf("No TCA9548A multiplexers detected!\r\n");
  } 
  else {
    printf("Detected %d TCA9548A multiplexers.\r\n", tca_count);
  }
}

void TCA9548A_Initialise()
{
	HAL_GPIO_WritePin(I2C_RESET_GPIO_Port, I2C_RESET_Pin, GPIO_PIN_SET);
}

void TCA9548A_Reset()
{
	HAL_GPIO_WritePin(I2C_RESET_GPIO_Port, I2C_RESET_Pin, GPIO_PIN_RESET);
	HAL_Delay(50);
	HAL_GPIO_WritePin(I2C_RESET_GPIO_Port, I2C_RESET_Pin, GPIO_PIN_SET);
}

// Function to switch the active channel on the I2C multiplexer
HAL_StatusTypeDef TCA9548A_Select_Channel(I2C_HandleTypeDef *hi2c, uint8_t TCA_ADDRESS, uint8_t channel) 
{
    if (channel >= MAX_I2C_CHANNELS) return HAL_ERROR;  // Invalid channel
    uint8_t channel_select = (1 << channel);  // Enable only one channel
    return HAL_I2C_Master_Transmit(hi2c, (TCA_ADDRESS << 1), &channel_select, 1, HAL_MAX_DELAY);
}

// Function to scan a specific I2C channel and print found devices
// void TCA9548A_Scan_Channel(I2C_HandleTypeDef *hi2c, uint8_t TCA_ADDRESS, uint8_t channel) 
// {
//     if (TCA9548A_Select_Channel(hi2c, TCA_ADDRESS, channel) != HAL_OK) {
//         printf("Failed to select I2C channel %d\r\n", channel);
//         return;
//     }

//     for (uint8_t addr = 0x03; addr <= 0x69; addr++) 
//     {
//         if (HAL_I2C_IsDeviceReady(hi2c, (addr << 1), 1, HAL_MAX_DELAY) == HAL_OK) 
//         {
//             // if (addr == AS7341_ADDRESS)
//             // {
//             //   // printf("initialising sensor");
//             //   // AS7341_Start();
//             // }
//             uint8_t multiplexer_index = TCA_ADDRESS - TCA_ADDRESS_1;
//             if (i2c_device_count[multiplexer_index][channel] < MAX_DEVICES_PER_CHANNEL) 
//             {
//                 i2c_devices[multiplexer_index][channel][i2c_device_count[multiplexer_index][channel]++] = addr;
//                 printf(" - Found device at 0x%02X on Channel %d\r\n", addr, channel);
//             }
//         }
//     }
// }

// Function to scan all I2C multiplexer channels
void scan_i2c_multiplexer(I2C_HandleTypeDef *hi2c, uint8_t TCA_ADDRESS) 
{
    printf("Scanning multiplexer at 0x%02X...\r\n", TCA_ADDRESS);

    for (uint8_t channel = 0; channel < MAX_I2C_CHANNELS; channel++) 
    {
        if (TCA9548A_Select_Channel(hi2c, TCA_ADDRESS, channel) != HAL_OK) 
        {
            printf("Failed to select channel %d on 0x%02X\r\n", channel, TCA_ADDRESS);
            continue;
        }
        printf("Scanning Channel %d on TCA 0x%02X:\r\n", channel, TCA_ADDRESS);
        TCA9548A_Scan_Channel(hi2c, TCA_ADDRESS, channel);
    }

    printf("I2C multiplexer scan complete.\r\n");
}
