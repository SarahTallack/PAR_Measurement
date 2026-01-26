/**
 * @file tca9548a.h
 * @brief TCA9548A 8-Channel I2C Switch Driver for STM32
 * @author Sarah Tallack
 * @version 1
 * @date 2025
 * 
 * @details This driver provides a comprehensive interface for the TCA9548A
 *          8-channel I2C switch, supporting all device features including
 *          channel selection, hardware reset, and voltage translation.
 */

#ifndef TCA9548A_H
#define TCA9548A_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "stm32l4xx_hal.h"  /* Change to match your STM32 family */

/* Configuration Options -----------------------------------------------------*/

/* Feature Enable/Disable */
#define TCA9548A_USE_RESET_PIN          1      /* Enable hardware reset pin support */
#define TCA9548A_USE_DEBUG              0      /* Enable debug printf output */

/* Timing Configuration */
#define TCA9548A_DEFAULT_TIMEOUT_MS     100U   /* Default I2C timeout */
#define TCA9548A_RESET_PULSE_MS         1U     /* Reset pulse duration */
#define TCA9548A_RESET_RECOVERY_MS      10U    /* Recovery time after reset */

/* Exported Types ------------------------------------------------------------*/

/**
 * @brief TCA9548A Error codes
 */
typedef enum {
    TCA9548A_OK           = 0x00,  /*!< No error */
    TCA9548A_ERROR        = 0x01,  /*!< Generic error */
    TCA9548A_BUSY         = 0x02,  /*!< Device busy */
    TCA9548A_TIMEOUT      = 0x03,  /*!< Communication timeout */
    TCA9548A_INVALID_PARAM = 0x04, /*!< Invalid parameter */
    TCA9548A_I2C_ERROR    = 0x05,  /*!< I2C communication error */
    TCA9548A_NOT_INIT     = 0x06   /*!< Device not initialized */
} TCA9548A_Status_t;

/**
 * @brief TCA9548A Channel enumeration
 */
typedef enum {
    TCA9548A_CHANNEL_0 = 0x01,  /*!< Channel 0 */
    TCA9548A_CHANNEL_1 = 0x02,  /*!< Channel 1 */
    TCA9548A_CHANNEL_2 = 0x04,  /*!< Channel 2 */
    TCA9548A_CHANNEL_3 = 0x08,  /*!< Channel 3 */
    TCA9548A_CHANNEL_4 = 0x10,  /*!< Channel 4 */
    TCA9548A_CHANNEL_5 = 0x20,  /*!< Channel 5 */
    TCA9548A_CHANNEL_6 = 0x40,  /*!< Channel 6 */
    TCA9548A_CHANNEL_7 = 0x80,  /*!< Channel 7 */
    TCA9548A_CHANNEL_NONE = 0x00, /*!< No channel selected */
    TCA9548A_CHANNEL_ALL = 0xFF   /*!< All channels selected */
} TCA9548A_Channel_t;

/**
 * @brief TCA9548A I2C Address based on A0, A1, A2 pins
 */
typedef enum {
    TCA9548A_ADDR_A2A1A0_000 = 0x70,  /*!< A2=0, A1=0, A0=0 */
    TCA9548A_ADDR_A2A1A0_001 = 0x71,  /*!< A2=0, A1=0, A0=1 */
    TCA9548A_ADDR_A2A1A0_010 = 0x72,  /*!< A2=0, A1=1, A0=0 */
    TCA9548A_ADDR_A2A1A0_011 = 0x73,  /*!< A2=0, A1=1, A0=1 */
    TCA9548A_ADDR_A2A1A0_100 = 0x74,  /*!< A2=1, A1=0, A0=0 */
    TCA9548A_ADDR_A2A1A0_101 = 0x75,  /*!< A2=1, A1=0, A0=1 */
    TCA9548A_ADDR_A2A1A0_110 = 0x76,  /*!< A2=1, A1=1, A0=0 */
    TCA9548A_ADDR_A2A1A0_111 = 0x77   /*!< A2=1, A1=1, A0=1 */
} TCA9548A_Address_t;

/**
 * @brief TCA9548A Handle Structure
 */
typedef struct {
    /* I2C Configuration */
    I2C_HandleTypeDef*   hi2c;         /*!< HAL I2C handle */
    uint8_t              i2c_address;  /*!< Device I2C address */
    
    /* Device State */
    uint8_t              channel_state; /*!< Current channel selection */
    bool                 initialized;   /*!< Initialization flag */
    
    /* Reset Configuration */
    GPIO_TypeDef*        reset_port;   /*!< GPIO port for reset pin */
    uint16_t             reset_pin;    /*!< GPIO pin number */
    bool                 reset_enabled; /*!< Reset pin enabled */
    
    /* Timing Configuration */
    uint32_t             timeout_ms;    /*!< I2C timeout in milliseconds */
    
    /* Device Status */
    TCA9548A_Status_t    last_error;   /*!< Last error code */
    
#if TCA9548A_USE_MUTEX
    void*                mutex;         /*!< Mutex handle for thread safety */
#endif
} TCA9548A_Handle_t;

/**
 * @brief Channel scan result structure
 */
typedef struct {
    uint8_t channel;            /*!< Channel number (0-7) */
    uint8_t device_count;       /*!< Number of devices found */
    uint8_t device_addresses[127]; /*!< Array of found device addresses */
} TCA9548A_ChannelScanResult_t;

/**
 * @brief Device information structure
 */
typedef struct {
    uint8_t num_devices;        /*!< Number of TCA9548A devices found */
    uint8_t addresses[8];       /*!< Addresses of found devices */
} TCA9548A_DeviceInfo_t;

/* Exported Functions --------------------------------------------------------*/

/* Initialization */
TCA9548A_Status_t TCA9548A_Init(TCA9548A_Handle_t* handle, 
                                I2C_HandleTypeDef* hi2c, 
                                uint8_t address);

TCA9548A_Status_t TCA9548A_DeInit(TCA9548A_Handle_t* handle);

TCA9548A_Status_t TCA9548A_ConfigureResetPin(TCA9548A_Handle_t* handle,
                                             GPIO_TypeDef* port,
                                             uint16_t pin);

/* Channel Control */
TCA9548A_Status_t TCA9548A_SelectChannel(TCA9548A_Handle_t* handle, 
                                         uint8_t channels);

TCA9548A_Status_t TCA9548A_GetChannelState(TCA9548A_Handle_t* handle, 
                                           uint8_t* channels);

TCA9548A_Status_t TCA9548A_DisableAllChannels(TCA9548A_Handle_t* handle);

TCA9548A_Status_t TCA9548A_EnableSingleChannel(TCA9548A_Handle_t* handle,
                                               uint8_t channel);

TCA9548A_Status_t TCA9548A_AddChannel(TCA9548A_Handle_t* handle,
                                      uint8_t channel);

TCA9548A_Status_t TCA9548A_RemoveChannel(TCA9548A_Handle_t* handle,
                                         uint8_t channel);

TCA9548A_Status_t TCA9548A_ToggleChannel(TCA9548A_Handle_t* handle,
                                         uint8_t channel);

/* Device Operations */
TCA9548A_Status_t TCA9548A_Reset(TCA9548A_Handle_t* handle);

TCA9548A_Status_t TCA9548A_ScanChannels(TCA9548A_Handle_t* handle, 
                                        TCA9548A_ChannelScanResult_t results[8]);

TCA9548A_Status_t TCA9548A_ScanSingleChannel(TCA9548A_Handle_t* handle,
                                             uint8_t channel,
                                             TCA9548A_ChannelScanResult_t* result);

TCA9548A_Status_t TCA9548A_DetectDevices(I2C_HandleTypeDef* hi2c,
                                         TCA9548A_DeviceInfo_t* info);

/* Utility Functions */
bool TCA9548A_IsDeviceReady(TCA9548A_Handle_t* handle);

TCA9548A_Status_t TCA9548A_GetLastError(TCA9548A_Handle_t* handle);

TCA9548A_Status_t TCA9548A_SetTimeout(TCA9548A_Handle_t* handle,
                                      uint32_t timeout_ms);

/* Helper Macros -------------------------------------------------------------*/

/**
 * @brief Check if channel is enabled
 */
#define TCA9548A_IS_CHANNEL_ENABLED(state, ch) ((state) & (1 << (ch)))

/**
 * @brief Convert channel number to channel mask
 */
#define TCA9548A_CHANNEL_TO_MASK(ch) (1 << (ch))

/**
 * @brief Get number of enabled channels
 */
#define TCA9548A_COUNT_CHANNELS(state) __builtin_popcount(state)

#ifdef __cplusplus
}
#endif

#endif /* TCA9548A_H */