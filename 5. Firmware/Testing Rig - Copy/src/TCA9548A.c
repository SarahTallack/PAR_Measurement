// /**
//  * @file tca9548a.c
//  * @brief TCA9548A 8-Channel I2C Switch Driver Implementation for STM32
//  * @author STM32 Driver Team
//  * @version 1.0.0
//  * @date 2024
//  */

// /* Includes ------------------------------------------------------------------*/
// #include "tca9548a.h"
// #include <string.h>

// /* Private defines -----------------------------------------------------------*/
// #define TCA9548A_I2C_TIMEOUT_DEFAULT    100U
// #define TCA9548A_RESET_PULSE_US         10U
// #define TCA9548A_RESET_RECOVERY_US      1000U

// /* Private macros ------------------------------------------------------------*/
// #if TCA9548A_USE_DEBUG
// #include <stdio.h>
// #define TCA9548A_DEBUG(fmt, ...) printf("[TCA9548A] " fmt "\n", ##__VA_ARGS__)
// #else
// #define TCA9548A_DEBUG(fmt, ...)
// #endif

// /* Private function prototypes -----------------------------------------------*/
// static TCA9548A_Status_t TCA9548A_WriteControlRegister(TCA9548A_Handle_t* handle, 
//                                                        uint8_t value);
// static TCA9548A_Status_t TCA9548A_ReadControlRegister(TCA9548A_Handle_t* handle, 
//                                                       uint8_t* value);
// static bool TCA9548A_ValidateHandle(TCA9548A_Handle_t* handle);
// static bool TCA9548A_IsValidAddress(uint8_t address);
// static void TCA9548A_DelayUs(uint32_t delay);
// static TCA9548A_Status_t TCA9548A_CheckDevice(TCA9548A_Handle_t* handle);

// /* Private functions ---------------------------------------------------------*/

// /**
//  * @brief Validate handle
//  */
// static bool TCA9548A_ValidateHandle(TCA9548A_Handle_t* handle)
// {
//     if (handle == NULL) {
//         return false;
//     }
    
// #ifdef TCA9548A_USE_HAL
//     if (handle->hi2c == NULL) {
//         return false;
//     }
// #endif
    
//     return true;
// }

// /**
//  * @brief Check if address is valid for TCA9548A
//  */
// static bool TCA9548A_IsValidAddress(uint8_t address)
// {
//     return (address >= 0x70 && address <= 0x77);
// }

// /**
//  * @brief Microsecond delay
//  */
// static void TCA9548A_DelayUs(uint32_t delay)
// {
//     uint32_t tickstart = HAL_GetTick();
//     uint32_t wait = delay / 1000;
    
//     /* Add a period to ensure minimum wait */
//     if (wait < 1) {
//         wait = 1;
//     }
    
//     while ((HAL_GetTick() - tickstart) < wait) {
//         /* Busy wait */
//     }
// }

// /**
//  * @brief Check if device is present
//  */
// static TCA9548A_Status_t TCA9548A_CheckDevice(TCA9548A_Handle_t* handle)
// {
//     HAL_StatusTypeDef hal_status;
    
// #ifdef TCA9548A_USE_HAL
//     hal_status = HAL_I2C_IsDeviceReady(handle->hi2c, 
//                                        handle->i2c_address << 1, 
//                                        3, 
//                                        handle->timeout_ms);
    
//     if (hal_status != HAL_OK) {
//         handle->last_error = TCA9548A_I2C_ERROR;
//         return TCA9548A_I2C_ERROR;
//     }
// #endif
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Write control register
//  */
// static TCA9548A_Status_t TCA9548A_WriteControlRegister(TCA9548A_Handle_t* handle, 
//                                                        uint8_t value)
// {
//     HAL_StatusTypeDef hal_status;
    
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     if (!handle->initialized) {
//         handle->last_error = TCA9548A_NOT_INIT;
//         return TCA9548A_NOT_INIT;
//     }
    
// #if TCA9548A_USE_MUTEX
//     if (handle->mutex != NULL) {
//         /* Take mutex here if using RTOS */
//     }
// #endif
    
// #ifdef TCA9548A_USE_HAL
//     hal_status = HAL_I2C_Master_Transmit(handle->hi2c, 
//                                          handle->i2c_address << 1,
//                                          &value, 
//                                          1, 
//                                          handle->timeout_ms);
    
//     if (hal_status == HAL_OK) {
//         handle->channel_state = value;
//         handle->last_error = TCA9548A_OK;
//     } else if (hal_status == HAL_TIMEOUT) {
//         handle->last_error = TCA9548A_TIMEOUT;
//     } else if (hal_status == HAL_BUSY) {
//         handle->last_error = TCA9548A_BUSY;
//     } else {
//         handle->last_error = TCA9548A_I2C_ERROR;
//     }
// #endif
    
// #if TCA9548A_USE_MUTEX
//     if (handle->mutex != NULL) {
//         /* Release mutex here if using RTOS */
//     }
// #endif
    
//     TCA9548A_DEBUG("Write control register: 0x%02X, status: %d", 
//                    value, handle->last_error);
    
//     return handle->last_error;
// }

// /**
//  * @brief Read control register
//  */
// static TCA9548A_Status_t TCA9548A_ReadControlRegister(TCA9548A_Handle_t* handle, 
//                                                       uint8_t* value)
// {
//     HAL_StatusTypeDef hal_status;
    
//     if (!TCA9548A_ValidateHandle(handle) || value == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     if (!handle->initialized) {
//         handle->last_error = TCA9548A_NOT_INIT;
//         return TCA9548A_NOT_INIT;
//     }
    
// #if TCA9548A_USE_MUTEX
//     if (handle->mutex != NULL) {
//         /* Take mutex here if using RTOS */
//     }
// #endif
    
// #ifdef TCA9548A_USE_HAL
//     hal_status = HAL_I2C_Master_Receive(handle->hi2c, 
//                                         handle->i2c_address << 1,
//                                         value, 
//                                         1, 
//                                         handle->timeout_ms);
    
//     if (hal_status == HAL_OK) {
//         handle->channel_state = *value;
//         handle->last_error = TCA9548A_OK;
//     } else if (hal_status == HAL_TIMEOUT) {
//         handle->last_error = TCA9548A_TIMEOUT;
//     } else if (hal_status == HAL_BUSY) {
//         handle->last_error = TCA9548A_BUSY;
//     } else {
//         handle->last_error = TCA9548A_I2C_ERROR;
//     }
// #endif
    
// #if TCA9548A_USE_MUTEX
//     if (handle->mutex != NULL) {
//         /* Release mutex here if using RTOS */
//     }
// #endif
    
//     TCA9548A_DEBUG("Read control register: 0x%02X, status: %d", 
//                    *value, handle->last_error);
    
//     return handle->last_error;
// }

// /* Exported functions --------------------------------------------------------*/

// /**
//  * @brief Initialize TCA9548A device
//  */
// TCA9548A_Status_t TCA9548A_Init(TCA9548A_Handle_t* handle, 
//                                 I2C_HandleTypeDef* hi2c, 
//                                 uint8_t address)
// {
//     TCA9548A_Status_t status;
    
//     /* Validate parameters */
//     if (handle == NULL || hi2c == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     if (!TCA9548A_IsValidAddress(address)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     /* Initialize handle */
//     memset(handle, 0, sizeof(TCA9548A_Handle_t));
    
// #ifdef TCA9548A_USE_HAL
//     handle->hi2c = hi2c;
// #endif
//     handle->i2c_address = address;
//     handle->timeout_ms = TCA9548A_DEFAULT_TIMEOUT_MS;
//     handle->channel_state = TCA9548A_CHANNEL_NONE;
//     handle->initialized = true;
    
//     /* Check if device is present */
//     status = TCA9548A_CheckDevice(handle);
//     if (status != TCA9548A_OK) {
//         handle->initialized = false;
//         return status;
//     }
    
//     /* Reset device to known state */
//     status = TCA9548A_DisableAllChannels(handle);
//     if (status != TCA9548A_OK) {
//         handle->initialized = false;
//         return status;
//     }
    
//     TCA9548A_DEBUG("Initialized device at address 0x%02X", address);
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Deinitialize TCA9548A device
//  */
// TCA9548A_Status_t TCA9548A_DeInit(TCA9548A_Handle_t* handle)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     /* Disable all channels before deinit */
//     if (handle->initialized) {
//         TCA9548A_DisableAllChannels(handle);
//     }
    
//     /* Clear handle */
//     memset(handle, 0, sizeof(TCA9548A_Handle_t));
    
//     TCA9548A_DEBUG("Device deinitialized");
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Configure reset pin
//  */
// TCA9548A_Status_t TCA9548A_ConfigureResetPin(TCA9548A_Handle_t* handle,
//                                              GPIO_TypeDef* port,
//                                              uint16_t pin)
// {
//     if (!TCA9548A_ValidateHandle(handle) || port == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
// #if TCA9548A_USE_RESET_PIN
//     handle->reset_pin.port = port;
//     handle->reset_pin.pin = pin;
//     handle->reset_pin.enabled = true;
    
//     /* Set pin high (inactive) */
//     HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    
//     TCA9548A_DEBUG("Reset pin configured: port=%p, pin=%d", port, pin);
// #else
//     TCA9548A_DEBUG("Reset pin support disabled");
//     return TCA9548A_ERROR;
// #endif
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Select channels
//  */
// TCA9548A_Status_t TCA9548A_SelectChannel(TCA9548A_Handle_t* handle, 
//                                          uint8_t channels)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     TCA9548A_DEBUG("Selecting channels: 0x%02X", channels);
    
//     return TCA9548A_WriteControlRegister(handle, channels);
// }

// /**
//  * @brief Get channel state
//  */
// TCA9548A_Status_t TCA9548A_GetChannelState(TCA9548A_Handle_t* handle, 
//                                            uint8_t* channels)
// {
//     if (!TCA9548A_ValidateHandle(handle) || channels == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     return TCA9548A_ReadControlRegister(handle, channels);
// }

// /**
//  * @brief Perform hardware reset
//  */
// TCA9548A_Status_t TCA9548A_Reset(TCA9548A_Handle_t* handle)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
// #if TCA9548A_USE_RESET_PIN
//     if (handle->reset_pin.enabled && handle->reset_pin.port != NULL) {
//         /* Pull reset low */
//         HAL_GPIO_WritePin(handle->reset_pin.port, 
//                          handle->reset_pin.pin, 
//                          GPIO_PIN_RESET);
        
//         /* Hold for minimum reset pulse width */
//         HAL_Delay(TCA9548A_RESET_PULSE_MS);
        
//         /* Release reset */
//         HAL_GPIO_WritePin(handle->reset_pin.port, 
//                          handle->reset_pin.pin, 
//                          GPIO_PIN_SET);
        
//         /* Wait for device recovery */
//         HAL_Delay(TCA9548A_RESET_RECOVERY_MS);
        
//         /* Update channel state */
//         handle->channel_state = TCA9548A_CHANNEL_NONE;
        
//         TCA9548A_DEBUG("Hardware reset performed");
        
//         return TCA9548A_OK;
//     }
// #endif
    
//     /* No hardware reset available, perform software reset */
//     TCA9548A_DEBUG("Performing software reset");
//     return TCA9548A_DisableAllChannels(handle);
// }

// /**
//  * @brief Scan all channels for devices
//  */
// TCA9548A_Status_t TCA9548A_ScanChannels(TCA9548A_Handle_t* handle, 
//                                         TCA9548A_ChannelScanResult_t results[8])
// {
//     TCA9548A_Status_t status;
//     uint8_t original_state;
    
//     if (!TCA9548A_ValidateHandle(handle) || results == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     /* Save current channel state */
//     status = TCA9548A_GetChannelState(handle, &original_state);
//     if (status != TCA9548A_OK) {
//         return status;
//     }
    
//     TCA9548A_DEBUG("Scanning all channels...");
    
//     /* Scan each channel */
//     for (uint8_t ch = 0; ch < 8; ch++) {
//         status = TCA9548A_ScanSingleChannel(handle, ch, &results[ch]);
//         if (status != TCA9548A_OK) {
//             /* Restore original state and return */
//             TCA9548A_SelectChannel(handle, original_state);
//             return status;
//         }
//     }
    
//     /* Restore original channel state */
//     status = TCA9548A_SelectChannel(handle, original_state);
    
//     return status;
// }

// /**
//  * @brief Scan single channel for devices
//  */
// TCA9548A_Status_t TCA9548A_ScanSingleChannel(TCA9548A_Handle_t* handle,
//                                              uint8_t channel,
//                                              TCA9548A_ChannelScanResult_t* result)
// {
//     TCA9548A_Status_t status;
//     HAL_StatusTypeDef hal_status;
    
//     if (!TCA9548A_ValidateHandle(handle) || result == NULL || channel > 7) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     /* Initialize result */
//     memset(result, 0, sizeof(TCA9548A_ChannelScanResult_t));
//     result->channel = channel;
    
//     /* Select channel */
//     status = TCA9548A_EnableSingleChannel(handle, channel);
//     if (status != TCA9548A_OK) {
//         return status;
//     }
    
//     TCA9548A_DEBUG("Scanning channel %d...", channel);
    
//     /* Scan I2C addresses (0x08 to 0x77, skip reserved addresses) */
//     for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
//         /* Skip TCA9548A addresses */
//         if (addr >= 0x70 && addr <= 0x77) {
//             continue;
//         }
        
// #ifdef TCA9548A_USE_HAL
//         hal_status = HAL_I2C_IsDeviceReady(handle->hi2c, 
//                                            addr << 1, 
//                                            1, 
//                                            10);
        
//         if (hal_status == HAL_OK) {
//             result->device_addresses[result->device_count++] = addr;
//             TCA9548A_DEBUG("  Found device at 0x%02X", addr);
//         }
// #endif
//     }
    
//     TCA9548A_DEBUG("Channel %d: Found %d devices", channel, result->device_count);
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Detect all TCA9548A devices on bus
//  */
// TCA9548A_Status_t TCA9548A_DetectDevices(I2C_HandleTypeDef* hi2c,
//                                          TCA9548A_DeviceInfo_t* info)
// {
//     HAL_StatusTypeDef hal_status;
    
//     if (hi2c == NULL || info == NULL) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     /* Initialize info */
//     memset(info, 0, sizeof(TCA9548A_DeviceInfo_t));
    
//     TCA9548A_DEBUG("Detecting TCA9548A devices...");
    
//     /* Check all possible TCA9548A addresses */
//     for (uint8_t addr = 0x70; addr <= 0x77; addr++) {
// #ifdef TCA9548A_USE_HAL
//         hal_status = HAL_I2C_IsDeviceReady(hi2c, addr << 1, 3, 100);
        
//         if (hal_status == HAL_OK) {
//             info->addresses[info->num_devices++] = addr;
//             TCA9548A_DEBUG("  Found TCA9548A at 0x%02X", addr);
//         }
// #endif
//     }
    
//     TCA9548A_DEBUG("Found %d TCA9548A devices", info->num_devices);
    
//     return TCA9548A_OK;
// }

// /**
//  * @brief Disable all channels
//  */
// TCA9548A_Status_t TCA9548A_DisableAllChannels(TCA9548A_Handle_t* handle)
// {
//     return TCA9548A_SelectChannel(handle, TCA9548A_CHANNEL_NONE);
// }

// /**
//  * @brief Enable single channel (disable others)
//  */
// TCA9548A_Status_t TCA9548A_EnableSingleChannel(TCA9548A_Handle_t* handle,
//                                                uint8_t channel)
// {
//     if (channel > 7) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     return TCA9548A_SelectChannel(handle, TCA9548A_CHANNEL_TO_MASK(channel));
// }

// /**
//  * @brief Add channel to selection
//  */
// TCA9548A_Status_t TCA9548A_AddChannel(TCA9548A_Handle_t* handle,
//                                       uint8_t channel)
// {
//     uint8_t new_state;
    
//     if (!TCA9548A_ValidateHandle(handle) || channel > 7) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     new_state = handle->channel_state | TCA9548A_CHANNEL_TO_MASK(channel);
    
//     return TCA9548A_SelectChannel(handle, new_state);
// }

// /**
//  * @brief Remove channel from selection
//  */
// TCA9548A_Status_t TCA9548A_RemoveChannel(TCA9548A_Handle_t* handle,
//                                          uint8_t channel)
// {
//     uint8_t new_state;
    
//     if (!TCA9548A_ValidateHandle(handle) || channel > 7) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     new_state = handle->channel_state & ~TCA9548A_CHANNEL_TO_MASK(channel);
    
//     return TCA9548A_SelectChannel(handle, new_state);
// }

// /**
//  * @brief Toggle channel state
//  */
// TCA9548A_Status_t TCA9548A_ToggleChannel(TCA9548A_Handle_t* handle,
//                                          uint8_t channel)
// {
//     uint8_t new_state;
    
//     if (!TCA9548A_ValidateHandle(handle) || channel > 7) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     new_state = handle->channel_state ^ TCA9548A_CHANNEL_TO_MASK(channel);
    
//     return TCA9548A_SelectChannel(handle, new_state);
// }

// /**
//  * @brief Check if device is ready
//  */
// bool TCA9548A_IsDeviceReady(TCA9548A_Handle_t* handle)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return false;
//     }
    
//     return (TCA9548A_CheckDevice(handle) == TCA9548A_OK);
// }

// /**
//  * @brief Get last error
//  */
// TCA9548A_Status_t TCA9548A_GetLastError(TCA9548A_Handle_t* handle)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     return handle->last_error;
// }

// /**
//  * @brief Set timeout
//  */
// TCA9548A_Status_t TCA9548A_SetTimeout(TCA9548A_Handle_t* handle,
//                                       uint32_t timeout_ms)
// {
//     if (!TCA9548A_ValidateHandle(handle)) {
//         return TCA9548A_INVALID_PARAM;
//     }
    
//     handle->timeout_ms = timeout_ms;
    
//     return TCA9548A_OK;
// }