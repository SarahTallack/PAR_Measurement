/**
 * @file as7343.h
 * @brief AS7343 14-Channel Multi-Spectral Sensor Driver Header
 * @author STM32 Embedded Systems Engineer
 * @version 1.0
 * @date 2024
 * 
 * @details Production-ready driver for AS7343 multi-spectral sensor
 *          interfacing with STM32 microcontrollers via I2C2 peripheral.
 *          Supports all 14 spectral channels, FIFO operations, flicker
 *          detection, and advanced features.
 */

#ifndef AS7343_H
#define AS7343_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* External I2C2 Handle Reference --------------------------------------------*/
extern I2C_HandleTypeDef hi2c2;  // Assumes I2C2 is configured externally

/* AS7343 Constants ----------------------------------------------------------*/
#define AS7343_I2C_ADDR         0x39    // 7-bit I2C slave address
#define AS7343_DEVICE_ID        0x81    // Expected device ID
#define AS7343_I2C_TIMEOUT      100     // I2C timeout in milliseconds
#define AS7343_FIFO_SIZE        256     // FIFO buffer size in bytes
#define AS7343_NUM_CHANNELS     14      // Number of spectral channels

/* Register Addresses --------------------------------------------------------*/
// Device ID and configuration registers (REG_BANK = 1)
#define AS7343_REG_AUXID        0x58
#define AS7343_REG_REVID        0x59
#define AS7343_REG_ID           0x5A
#define AS7343_REG_CFG12        0x66
#define AS7343_REG_CFG10        0x65

// Main control registers (REG_BANK = 0)
#define AS7343_REG_ENABLE       0x80
#define AS7343_REG_ATIME        0x81
#define AS7343_REG_WTIME        0x83
#define AS7343_REG_SP_TH_L_LSB  0x84
#define AS7343_REG_SP_TH_L_MSB  0x85
#define AS7343_REG_SP_TH_H_LSB  0x86
#define AS7343_REG_SP_TH_H_MSB  0x87
#define AS7343_REG_STATUS       0x93
#define AS7343_REG_ASTATUS      0x94

// Spectral data registers (36 bytes total)
#define AS7343_REG_DATA_START   0x95
#define AS7343_REG_DATA_END     0xB8

// Additional status registers
#define AS7343_REG_STATUS2      0x90
#define AS7343_REG_STATUS3      0x91
#define AS7343_REG_STATUS4      0xBC
#define AS7343_REG_STATUS5      0xBB

// Configuration registers
#define AS7343_REG_CFG0         0xBF
#define AS7343_REG_CFG1         0xC6
#define AS7343_REG_CFG3         0xC7
#define AS7343_REG_CFG6         0xF5
#define AS7343_REG_CFG8         0xC9
#define AS7343_REG_CFG9         0xCA
#define AS7343_REG_CFG20        0xD6

// Integration time and gain
#define AS7343_REG_ASTEP_L      0xD4
#define AS7343_REG_ASTEP_H      0xD5
#define AS7343_REG_AGC_GAIN_MAX 0xD7
#define AS7343_REG_AZ_CONFIG    0xDE

// Interrupt and persistence
#define AS7343_REG_PERS         0xCF
#define AS7343_REG_GPIO         0x6B
#define AS7343_REG_LED          0xCD

// Flicker detection
#define AS7343_REG_FD_TIME_1    0xE0
#define AS7343_REG_FD_TIME_2    0xE2
#define AS7343_REG_FD_CFG0      0xDF
#define AS7343_REG_FD_STATUS    0xE3

// FIFO registers
#define AS7343_REG_FIFO_MAP     0xFC
#define AS7343_REG_FIFO_LVL     0xFD
#define AS7343_REG_FDATA_L      0xFE
#define AS7343_REG_FDATA_H      0xFF

// Control registers
#define AS7343_REG_INTENAB      0xF9
#define AS7343_REG_CONTROL      0xFA

/* ENABLE Register Bits ------------------------------------------------------*/
#define AS7343_ENABLE_PON       (1 << 0)  // Power ON
#define AS7343_ENABLE_SP_EN     (1 << 1)  // Spectral measurement enable
#define AS7343_ENABLE_WEN       (1 << 3)  // Wait enable
#define AS7343_ENABLE_SMUXEN    (1 << 4)  // SMUX enable
#define AS7343_ENABLE_FDEN      (1 << 6)  // Flicker detection enable

/* STATUS Register Bits ------------------------------------------------------*/
#define AS7343_STATUS_SINT      (1 << 0)  // System interrupt
#define AS7343_STATUS_FINT      (1 << 2)  // FIFO interrupt
#define AS7343_STATUS_AINT      (1 << 3)  // Spectral interrupt
#define AS7343_STATUS_ASAT      (1 << 7)  // Saturation detected

/* Configuration Constants ---------------------------------------------------*/
#define AS7343_CFG0_REG_BANK    (1 << 4)  // Register bank select
#define AS7343_CFG0_WLONG       (1 << 2)  // Wait long
#define AS7343_CFG0_LOW_POWER   (1 << 5)  // Low power mode

/* Enumerations --------------------------------------------------------------*/

/**
 * @brief Analog gain settings
 */
typedef enum {
    AS7343_GAIN_0_5X = 0,   // 0.5x gain
    AS7343_GAIN_1X,         // 1x gain
    AS7343_GAIN_2X,         // 2x gain
    AS7343_GAIN_4X,         // 4x gain
    AS7343_GAIN_8X,         // 8x gain
    AS7343_GAIN_16X,        // 16x gain
    AS7343_GAIN_32X,        // 32x gain
    AS7343_GAIN_64X,        // 64x gain
    AS7343_GAIN_128X,       // 128x gain
    AS7343_GAIN_256X,       // 256x gain
    AS7343_GAIN_512X,       // 512x gain
    AS7343_GAIN_1024X,      // 1024x gain
    AS7343_GAIN_2048X       // 2048x gain (max)
} AS7343_Gain_t;

/**
 * @brief Auto SMUX modes for channel reading
 */
typedef enum {
    AS7343_SMUX_MODE_6CH = 0,   // 6 channel mode
    AS7343_SMUX_MODE_12CH = 2,  // 12 channel mode
    AS7343_SMUX_MODE_18CH = 3   // 18 channel mode (all channels)
} AS7343_SMUX_Mode_t;

/**
 * @brief Power modes
 */
typedef enum {
    AS7343_POWER_OFF = 0,       // Device powered off
    AS7343_POWER_IDLE,          // Device powered on, idle
    AS7343_POWER_ACTIVE         // Device actively measuring
} AS7343_PowerMode_t;

/**
 * @brief Spectral channel indices
 */
typedef enum {
    AS7343_CHANNEL_F1 = 0,      // 405nm violet
    AS7343_CHANNEL_F2,          // 425nm violet
    AS7343_CHANNEL_FZ,          // 450nm blue
    AS7343_CHANNEL_F3,          // 475nm blue
    AS7343_CHANNEL_F4,          // 515nm cyan
    AS7343_CHANNEL_FY,          // 555nm green
    AS7343_CHANNEL_F5,          // 550nm green
    AS7343_CHANNEL_FXL,         // 600nm orange
    AS7343_CHANNEL_F6,          // 640nm red
    AS7343_CHANNEL_F7,          // 690nm red
    AS7343_CHANNEL_F8,          // 745nm near-IR
    AS7343_CHANNEL_NIR,         // 855nm near-IR
    AS7343_CHANNEL_VIS,         // Visible broadband
    AS7343_CHANNEL_CLEAR        // Clear (no filter)
} AS7343_Channel_t;

/* Data Structures -----------------------------------------------------------*/

/**
 * @brief Configuration structure for AS7343
 */
typedef struct {
    uint8_t integration_time_selector;  // ATIME value (0-255)
    uint16_t integration_step_size;     // ASTEP value (0-65534)
    AS7343_Gain_t analog_gain;          // Gain setting
    AS7343_SMUX_Mode_t auto_smux_mode;  // SMUX mode
    bool flicker_detection_enable;      // Enable flicker detection
    uint8_t wait_time;                  // WTIME value (0-255)
    bool interrupt_enable;              // Enable interrupts
    bool low_power_mode;                // Enable low power mode
    bool fifo_enable;                   // Enable FIFO
    uint8_t auto_zero_frequency;        // Auto-zero frequency (0-255)
} AS7343_Config_t;

/**
 * @brief Spectral data structure containing all 14 channels
 */
typedef struct {
    uint16_t f1;            // Channel F1 (405nm)
    uint16_t f2;            // Channel F2 (425nm)
    uint16_t fz;            // Channel FZ (450nm)
    uint16_t f3;            // Channel F3 (475nm)
    uint16_t f4;            // Channel F4 (515nm)
    uint16_t fy;            // Channel FY (555nm)
    uint16_t f5;            // Channel F5 (550nm)
    uint16_t fxl;           // Channel FXL (600nm)
    uint16_t f6;            // Channel F6 (640nm)
    uint16_t f7;            // Channel F7 (690nm)
    uint16_t f8;            // Channel F8 (745nm)
    uint16_t nir;           // Channel NIR (855nm)
    uint16_t vis_channel;   // VIS channel (broadband visible)
    uint16_t clear_channel; // Clear channel (no filter)
    uint8_t astatus;        // Associated status byte
    uint8_t gain_applied;   // Actual gain used for measurement
    uint8_t integration_time; // Integration time used for measurement
} AS7343_SpectralData_t;

/**
 * @brief Device status structure
 */
typedef struct {
    bool saturation_detected;
    bool data_ready;
    bool fifo_overflow;
    bool over_temperature;
    bool flicker_100hz_detected;
    bool flicker_120hz_detected;
    uint8_t fifo_level;
} AS7343_Status_t;

/**
 * @brief Flicker detection configuration
 */
typedef struct {
    uint16_t integration_time;  // FD_TIME value
    AS7343_Gain_t gain;         // FD_GAIN value
    uint8_t persistence;        // Number of consecutive results
} AS7343_FlickerConfig_t;

/* Function Prototypes -------------------------------------------------------*/

// Core initialization and configuration
HAL_StatusTypeDef AS7343_Init(void);
HAL_StatusTypeDef AS7343_DeInit(void);
HAL_StatusTypeDef AS7343_Configure(AS7343_Config_t *config);
HAL_StatusTypeDef AS7343_VerifyDeviceID(void);
HAL_StatusTypeDef AS7343_SoftwareReset(void);

// Measurement control
HAL_StatusTypeDef AS7343_StartMeasurement(void);
HAL_StatusTypeDef AS7343_StopMeasurement(void);
HAL_StatusTypeDef AS7343_WaitForData(uint32_t timeout_ms);

// Data acquisition
HAL_StatusTypeDef AS7343_ReadSpectralData(AS7343_SpectralData_t *data);
HAL_StatusTypeDef AS7343_ReadSingleChannel(AS7343_Channel_t channel, uint16_t *value);
HAL_StatusTypeDef AS7343_ReadAllChannelsRaw(uint16_t *buffer);

// Configuration functions
HAL_StatusTypeDef AS7343_SetGain(AS7343_Gain_t gain_setting);
HAL_StatusTypeDef AS7343_GetGain(AS7343_Gain_t *gain_setting);
HAL_StatusTypeDef AS7343_SetIntegrationTime(uint8_t atime, uint16_t astep);
uint32_t AS7343_GetIntegrationTimeUs(void);
HAL_StatusTypeDef AS7343_SetSMUXMode(AS7343_SMUX_Mode_t auto_mode);
HAL_StatusTypeDef AS7343_SetAutoZeroFrequency(uint8_t frequency);

// Power management
HAL_StatusTypeDef AS7343_SetPowerMode(AS7343_PowerMode_t power_mode);
HAL_StatusTypeDef AS7343_GetPowerMode(AS7343_PowerMode_t *power_mode);
HAL_StatusTypeDef AS7343_EnableLowPowerMode(bool enable);

// Flicker detection
HAL_StatusTypeDef AS7343_EnableFlickerDetection(bool enable);
HAL_StatusTypeDef AS7343_ConfigureFlickerDetection(AS7343_FlickerConfig_t *config);
HAL_StatusTypeDef AS7343_ReadFlickerStatus(bool *flicker_100hz, bool *flicker_120hz);

// Interrupt management
HAL_StatusTypeDef AS7343_ConfigureInterrupts(uint16_t low_threshold, uint16_t high_threshold, uint8_t persistence);
HAL_StatusTypeDef AS7343_EnableInterrupt(bool spectral, bool fifo, bool system);
HAL_StatusTypeDef AS7343_ClearInterrupts(void);
HAL_StatusTypeDef AS7343_GetInterruptStatus(uint8_t *status);

// FIFO operations
HAL_StatusTypeDef AS7343_ConfigureFIFO(uint8_t channel_mask, uint8_t threshold);
HAL_StatusTypeDef AS7343_ReadFIFO(uint8_t *buffer, uint16_t *bytes_read);
HAL_StatusTypeDef AS7343_GetFIFOLevel(uint8_t *level);
HAL_StatusTypeDef AS7343_ClearFIFO(void);

// LED driver control
HAL_StatusTypeDef AS7343_SetLEDCurrent(uint8_t current_ma);
HAL_StatusTypeDef AS7343_EnableLED(bool enable);

// GPIO control
HAL_StatusTypeDef AS7343_ConfigureGPIO(bool input_enable, bool invert, bool output_state);
HAL_StatusTypeDef AS7343_ReadGPIO(bool *state);

// Device status
HAL_StatusTypeDef AS7343_GetStatus(AS7343_Status_t *status);
HAL_StatusTypeDef AS7343_CheckSaturation(bool *saturated);

// Utility functions
HAL_StatusTypeDef AS7343_ManualAutoZero(void);
uint32_t AS7343_CalculateIntegrationTimeMs(uint8_t atime, uint16_t astep);
float AS7343_ConvertToIrradiance(uint16_t raw_value, AS7343_Gain_t gain, uint32_t integration_time_us);

// Debug functions
HAL_StatusTypeDef AS7343_DumpRegisters(void);
// const char* AS7343_GetChannelName(AS7343_Channel_t channel);
// const char* AS7343_GetErrorString(HAL_StatusTypeDef status);

#ifdef __cplusplus
}
#endif

#endif /* AS7343_H */