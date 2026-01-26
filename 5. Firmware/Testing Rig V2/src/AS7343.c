/**
 * @file as7343.c
 * @brief AS7343 14-Channel Multi-Spectral Sensor Driver Implementation
 * @author STM32 Embedded Systems Engineer
 * @version 1.0
 * @date 2024
 * 
 * @details Complete implementation of AS7343 driver functions
 */

#include "as7343.h"
#include <string.h>
#include <stdio.h>

/* Private defines -----------------------------------------------------------*/
#define AS7343_INIT_DELAY_MS    5       // Delay after power-on
#define AS7343_RESET_DELAY_MS   10      // Delay after software reset
#define AS7343_SMUX_DELAY_MS    15      // Delay for SMUX operations
#define AS7343_AZ_DELAY_MS      15      // Delay for auto-zero operations

/* Private function prototypes -----------------------------------------------*/
static HAL_StatusTypeDef AS7343_WriteRegister(uint8_t reg, uint8_t value);
static HAL_StatusTypeDef AS7343_ReadRegister(uint8_t reg, uint8_t *value);
static HAL_StatusTypeDef AS7343_WriteRegister16(uint8_t reg, uint16_t value);
static HAL_StatusTypeDef AS7343_ReadRegister16(uint8_t reg, uint16_t *value);
static HAL_StatusTypeDef AS7343_ReadMultipleRegisters(uint8_t reg, uint8_t *buffer, uint16_t len);
static HAL_StatusTypeDef AS7343_SetRegisterBank(uint8_t bank);
static HAL_StatusTypeDef AS7343_ModifyRegister(uint8_t reg, uint8_t mask, uint8_t value);

/* Channel name lookup table -------------------------------------------------*/
static const char* channel_names[] = {
    "F1 (405nm)",
    "F2 (425nm)",
    "FZ (450nm)",
    "F3 (475nm)",
    "F4 (515nm)",
    "FY (555nm)",
    "F5 (550nm)",
    "FXL (600nm)",
    "F6 (640nm)",
    "F7 (690nm)",
    "F8 (745nm)",
    "NIR (855nm)",
    "VIS",
    "Clear"
};

/* Private functions ---------------------------------------------------------*/

/**
 * @brief Write single byte to register
 * @param reg Register address
 * @param value Value to write
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return HAL_I2C_Master_Transmit(&hi2c2, AS7343_I2C_ADDR << 1, data, 2, AS7343_I2C_TIMEOUT);
}

/**
 * @brief Read single byte from register
 * @param reg Register address
 * @param value Pointer to store read value
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_ReadRegister(uint8_t reg, uint8_t *value)
{
    HAL_StatusTypeDef status;
    
    status = HAL_I2C_Master_Transmit(&hi2c2, AS7343_I2C_ADDR << 1, &reg, 1, AS7343_I2C_TIMEOUT);
    if (status != HAL_OK) return status;
    
    return HAL_I2C_Master_Receive(&hi2c2, AS7343_I2C_ADDR << 1, value, 1, AS7343_I2C_TIMEOUT);
}

/**
 * @brief Write 16-bit value to consecutive registers (LSB first)
 * @param reg Starting register address
 * @param value 16-bit value to write
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_WriteRegister16(uint8_t reg, uint16_t value)
{
    uint8_t data[3] = {reg, (uint8_t)(value & 0xFF), (uint8_t)(value >> 8)};
    return HAL_I2C_Master_Transmit(&hi2c2, AS7343_I2C_ADDR << 1, data, 3, AS7343_I2C_TIMEOUT);
}

/**
 * @brief Read 16-bit value from consecutive registers (LSB first)
 * @param reg Starting register address
 * @param value Pointer to store 16-bit value
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_ReadRegister16(uint8_t reg, uint16_t *value)
{
    HAL_StatusTypeDef status;
    uint8_t buffer[2];
    
    status = HAL_I2C_Master_Transmit(&hi2c2, AS7343_I2C_ADDR << 1, &reg, 1, AS7343_I2C_TIMEOUT);
    if (status != HAL_OK) return status;
    
    status = HAL_I2C_Master_Receive(&hi2c2, AS7343_I2C_ADDR << 1, buffer, 2, AS7343_I2C_TIMEOUT);
    if (status != HAL_OK) return status;
    
    *value = (uint16_t)buffer[0] | ((uint16_t)buffer[1] << 8);
    return HAL_OK;
}

/**
 * @brief Read multiple consecutive registers
 * @param reg Starting register address
 * @param buffer Buffer to store data
 * @param len Number of bytes to read
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_ReadMultipleRegisters(uint8_t reg, uint8_t *buffer, uint16_t len)
{
    HAL_StatusTypeDef status;
    
    status = HAL_I2C_Master_Transmit(&hi2c2, AS7343_I2C_ADDR << 1, &reg, 1, AS7343_I2C_TIMEOUT);
    if (status != HAL_OK) return status;
    
    return HAL_I2C_Master_Receive(&hi2c2, AS7343_I2C_ADDR << 1, buffer, len, AS7343_I2C_TIMEOUT);
}

/**
 * @brief Set register bank (0 or 1)
 * @param bank Bank number (0 or 1)
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_SetRegisterBank(uint8_t bank)
{
    uint8_t cfg0;
    HAL_StatusTypeDef status;
    
    status = AS7343_ReadRegister(AS7343_REG_CFG0, &cfg0);
    if (status != HAL_OK) return status;
    
    if (bank) {
        cfg0 |= AS7343_CFG0_REG_BANK;
    } else {
        cfg0 &= ~AS7343_CFG0_REG_BANK;
    }
    
    return AS7343_WriteRegister(AS7343_REG_CFG0, cfg0);
}

/**
 * @brief Modify register bits using mask
 * @param reg Register address
 * @param mask Bit mask
 * @param value New value for masked bits
 * @return HAL status
 */
static HAL_StatusTypeDef AS7343_ModifyRegister(uint8_t reg, uint8_t mask, uint8_t value)
{
    uint8_t temp;
    HAL_StatusTypeDef status;
    
    status = AS7343_ReadRegister(reg, &temp);
    if (status != HAL_OK) return status;
    
    temp = (temp & ~mask) | (value & mask);
    return AS7343_WriteRegister(reg, temp);
}

/* Public functions ----------------------------------------------------------*/

/**
 * @brief Initialize AS7343 sensor
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_Init(void)
{
    HAL_StatusTypeDef status;
    
    // Small delay to ensure device is ready after power-up
    HAL_Delay(AS7343_INIT_DELAY_MS);
    
    // Verify device ID
    status = AS7343_VerifyDeviceID();
    if (status != HAL_OK) return status;
    
    // Software reset for clean initialization
    status = AS7343_SoftwareReset();
    if (status != HAL_OK) return status;
    
    // Power on the device
    status = AS7343_WriteRegister(AS7343_REG_ENABLE, AS7343_ENABLE_PON);
    if (status != HAL_OK) return status;
    
    HAL_Delay(AS7343_INIT_DELAY_MS);
    
    // Configure default settings
    AS7343_Config_t default_config = {
        .integration_time_selector = 29,        // ~50ms with ASTEP=599
        .integration_step_size = 599,
        .analog_gain = AS7343_GAIN_1X,
        .auto_smux_mode = AS7343_SMUX_MODE_18CH,
        .flicker_detection_enable = false,
        .wait_time = 0,
        .interrupt_enable = false,
        .low_power_mode = false,
        .fifo_enable = false,
        .auto_zero_frequency = 255              // Auto-zero only before first measurement
    };
    
    return AS7343_Configure(&default_config);
}

/**
 * @brief Deinitialize AS7343 sensor
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_DeInit(void)
{
    // Power off the device
    return AS7343_WriteRegister(AS7343_REG_ENABLE, 0x00);
}

/**
 * @brief Configure AS7343 with given settings
 * @param config Pointer to configuration structure
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_Configure(AS7343_Config_t *config)
{
    HAL_StatusTypeDef status;
    uint8_t enable_reg = AS7343_ENABLE_PON;
    
    if (config == NULL) return HAL_ERROR;
    
    // Set integration time
    status = AS7343_SetIntegrationTime(config->integration_time_selector, config->integration_step_size);
    if (status != HAL_OK) return status;
    
    // Set gain
    status = AS7343_SetGain(config->analog_gain);
    if (status != HAL_OK) return status;
    
    // Set SMUX mode
    status = AS7343_SetSMUXMode(config->auto_smux_mode);
    if (status != HAL_OK) return status;
    
    // Set wait time
    status = AS7343_WriteRegister(AS7343_REG_WTIME, config->wait_time);
    if (status != HAL_OK) return status;
    
    // Configure auto-zero frequency
    status = AS7343_SetAutoZeroFrequency(config->auto_zero_frequency);
    if (status != HAL_OK) return status;
    
    // Configure enable register
    if (config->wait_time > 0) {
        enable_reg |= AS7343_ENABLE_WEN;
    }
    if (config->flicker_detection_enable) {
        enable_reg |= AS7343_ENABLE_FDEN;
    }
    
    // Configure low power mode
    status = AS7343_EnableLowPowerMode(config->low_power_mode);
    if (status != HAL_OK) return status;
    
    // Update enable register (keep PON set)
    return AS7343_WriteRegister(AS7343_REG_ENABLE, enable_reg);
}

/**
 * @brief Verify device ID
 * @return HAL_OK if correct device ID, HAL_ERROR otherwise
 */
HAL_StatusTypeDef AS7343_VerifyDeviceID(void)
{
    HAL_StatusTypeDef status;
    uint8_t id;
    
    // Need to set register bank to 1 to access ID register
    status = AS7343_SetRegisterBank(1);
    if (status != HAL_OK) return status;
    
    status = AS7343_ReadRegister(AS7343_REG_ID, &id);
    
    // Return to bank 0
    AS7343_SetRegisterBank(0);
    
    if (status != HAL_OK) return status;
    
    return (id == AS7343_DEVICE_ID) ? HAL_OK : HAL_ERROR;
}

/**
 * @brief Perform software reset
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SoftwareReset(void)
{
    HAL_StatusTypeDef status;
    
    // Set SW_RESET bit in CONTROL register
    status = AS7343_WriteRegister(AS7343_REG_CONTROL, 0x08);
    if (status != HAL_OK) return status;
    
    // Wait for reset to complete
    HAL_Delay(AS7343_RESET_DELAY_MS);
    
    return HAL_OK;
}

/**
 * @brief Start spectral measurement
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_StartMeasurement(void)
{
    uint8_t enable_reg;
    HAL_StatusTypeDef status;
    
    // Read current enable register
    status = AS7343_ReadRegister(AS7343_REG_ENABLE, &enable_reg);
    if (status != HAL_OK) return status;
    
    // Set SP_EN bit
    enable_reg |= AS7343_ENABLE_SP_EN;
    
    return AS7343_WriteRegister(AS7343_REG_ENABLE, enable_reg);
}

/**
 * @brief Stop spectral measurement
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_StopMeasurement(void)
{
    uint8_t enable_reg;
    HAL_StatusTypeDef status;
    
    // Read current enable register
    status = AS7343_ReadRegister(AS7343_REG_ENABLE, &enable_reg);
    if (status != HAL_OK) return status;
    
    // Clear SP_EN bit
    enable_reg &= ~AS7343_ENABLE_SP_EN;
    
    return AS7343_WriteRegister(AS7343_REG_ENABLE, enable_reg);
}

/**
 * @brief Wait for measurement data to be ready
 * @param timeout_ms Timeout in milliseconds
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_WaitForData(uint32_t timeout_ms)
{
    uint8_t status2;
    uint32_t start_tick = HAL_GetTick();
    HAL_StatusTypeDef status;
    
    while ((HAL_GetTick() - start_tick) < timeout_ms) {
        status = AS7343_ReadRegister(AS7343_REG_STATUS2, &status2);
        if (status != HAL_OK) return status;
        
        // Check AVALID bit (bit 6)
        if (status2 & 0x40) {
            return HAL_OK;
        }
        
        HAL_Delay(1);
    }
    
    return HAL_TIMEOUT;
}

/**
 * @brief Read all spectral data
 * @param data Pointer to spectral data structure
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ReadSpectralData(AS7343_SpectralData_t *data)
{
    HAL_StatusTypeDef status;
    uint8_t buffer[37];  // ASTATUS + 18 channels * 2 bytes
    uint8_t smux_mode;
    
    if (data == NULL) return HAL_ERROR;
    
    // Clear structure
    memset(data, 0, sizeof(AS7343_SpectralData_t));
    
    // Read ASTATUS and all spectral data in one burst
    status = AS7343_ReadMultipleRegisters(AS7343_REG_ASTATUS, buffer, sizeof(buffer));
    if (status != HAL_OK) return status;
    
    // Parse ASTATUS
    data->astatus = buffer[0];
    data->gain_applied = buffer[0] & 0x0F;
    
    // Get SMUX mode to determine which channels are valid
    status = AS7343_ReadRegister(AS7343_REG_CFG20, &smux_mode);
    if (status != HAL_OK) return status;
    
    smux_mode = (smux_mode >> 5) & 0x03;
    
    // Parse spectral data based on SMUX mode
    // In 18-channel mode, all channels are read in 3 cycles
    // The data mapping depends on the cycle and SMUX configuration
    
    // Default 6-channel mapping (always available)
    data->fz = (uint16_t)buffer[1] | ((uint16_t)buffer[2] << 8);    // DATA_0
    data->fy = (uint16_t)buffer[3] | ((uint16_t)buffer[4] << 8);    // DATA_1
    data->fxl = (uint16_t)buffer[5] | ((uint16_t)buffer[6] << 8);   // DATA_2
    data->nir = (uint16_t)buffer[7] | ((uint16_t)buffer[8] << 8);   // DATA_3
    data->vis_channel = (uint16_t)buffer[9] | ((uint16_t)buffer[10] << 8);  // DATA_4
    // DATA_5 is flicker or VIS duplicate
    
    if (smux_mode >= AS7343_SMUX_MODE_12CH) {
        // 12-channel mode adds cycle 2 data
        data->f2 = (uint16_t)buffer[13] | ((uint16_t)buffer[14] << 8);  // DATA_6
        data->f3 = (uint16_t)buffer[15] | ((uint16_t)buffer[16] << 8);  // DATA_7
        data->f4 = (uint16_t)buffer[17] | ((uint16_t)buffer[18] << 8);  // DATA_8
        data->f6 = (uint16_t)buffer[19] | ((uint16_t)buffer[20] << 8);  // DATA_9
        // DATA_10, DATA_11 are VIS duplicates
    }
    
    if (smux_mode == AS7343_SMUX_MODE_18CH) {
        // 18-channel mode adds cycle 3 data
        data->f1 = (uint16_t)buffer[25] | ((uint16_t)buffer[26] << 8);  // DATA_12
        data->f7 = (uint16_t)buffer[27] | ((uint16_t)buffer[28] << 8);  // DATA_13
        data->f8 = (uint16_t)buffer[29] | ((uint16_t)buffer[30] << 8);  // DATA_14
        data->f5 = (uint16_t)buffer[31] | ((uint16_t)buffer[32] << 8);  // DATA_15
        // DATA_16, DATA_17 are VIS duplicates
    }
    
    // Clear channel is typically read from VIS photodiode
    data->clear_channel = data->vis_channel;
    
    return HAL_OK;
}

/**
 * @brief Read single channel value
 * @param channel Channel to read
 * @param value Pointer to store channel value
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ReadSingleChannel(AS7343_Channel_t channel, uint16_t *value)
{
    AS7343_SpectralData_t data;
    HAL_StatusTypeDef status;
    
    if (value == NULL) return HAL_ERROR;
    
    // Read all spectral data
    status = AS7343_ReadSpectralData(&data);
    if (status != HAL_OK) return status;
    
    // Extract requested channel
    switch (channel) {
        case AS7343_CHANNEL_F1:  *value = data.f1; break;
        case AS7343_CHANNEL_F2:  *value = data.f2; break;
        case AS7343_CHANNEL_FZ:  *value = data.fz; break;
        case AS7343_CHANNEL_F3:  *value = data.f3; break;
        case AS7343_CHANNEL_F4:  *value = data.f4; break;
        case AS7343_CHANNEL_FY:  *value = data.fy; break;
        case AS7343_CHANNEL_F5:  *value = data.f5; break;
        case AS7343_CHANNEL_FXL: *value = data.fxl; break;
        case AS7343_CHANNEL_F6:  *value = data.f6; break;
        case AS7343_CHANNEL_F7:  *value = data.f7; break;
        case AS7343_CHANNEL_F8:  *value = data.f8; break;
        case AS7343_CHANNEL_NIR: *value = data.nir; break;
        case AS7343_CHANNEL_VIS: *value = data.vis_channel; break;
        case AS7343_CHANNEL_CLEAR: *value = data.clear_channel; break;
        default: return HAL_ERROR;
    }
    
    return HAL_OK;
}

/**
 * @brief Set analog gain
 * @param gain_setting Gain value from enum
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetGain(AS7343_Gain_t gain_setting)
{
    if (gain_setting > AS7343_GAIN_2048X) return HAL_ERROR;
    
    return AS7343_ModifyRegister(AS7343_REG_CFG1, 0x1F, (uint8_t)gain_setting);
}

/**
 * @brief Get current analog gain setting
 * @param gain_setting Pointer to store gain value
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_GetGain(AS7343_Gain_t *gain_setting)
{
    uint8_t cfg1;
    HAL_StatusTypeDef status;
    
    if (gain_setting == NULL) return HAL_ERROR;
    
    status = AS7343_ReadRegister(AS7343_REG_CFG1, &cfg1);
    if (status != HAL_OK) return status;
    
    *gain_setting = (AS7343_Gain_t)(cfg1 & 0x1F);
    return HAL_OK;
}

/**
 * @brief Set integration time
 * @param atime ATIME register value (0-255)
 * @param astep ASTEP register value (0-65534)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetIntegrationTime(uint8_t atime, uint16_t astep)
{
    HAL_StatusTypeDef status;
    
    // ASTEP value 65535 is reserved
    if (astep >= 65535) return HAL_ERROR;
    
    // Write ATIME
    status = AS7343_WriteRegister(AS7343_REG_ATIME, atime);
    if (status != HAL_OK) return status;
    
    // Write ASTEP (16-bit value)
    return AS7343_WriteRegister16(AS7343_REG_ASTEP_L, astep);
}

/**
 * @brief Get current integration time in microseconds
 * @return Integration time in microseconds, or 0 on error
 */
uint32_t AS7343_GetIntegrationTimeUs(void)
{
    HAL_StatusTypeDef status;
    uint8_t atime;
    uint16_t astep;

    status = AS7343_ReadRegister(AS7343_REG_ATIME, &atime);
    if (status != HAL_OK) return 0;

    status = AS7343_ReadRegister16(AS7343_REG_ASTEP_L, &astep);
    if (status != HAL_OK) return 0;

    // Integration time = (ATIME + 1) * (ASTEP + 1) * 2.78 µs
    // To avoid floating point, calculate as (ATIME + 1) * (ASTEP + 1) * 278 / 100
    return ((uint32_t)(atime + 1)) * ((uint32_t)(astep + 1)) * 278 / 100;
}

/**
 * @brief Set SMUX mode for automatic channel reading
 * @param auto_mode SMUX mode (6, 12, or 18 channels)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetSMUXMode(AS7343_SMUX_Mode_t auto_mode)
{
    return AS7343_ModifyRegister(AS7343_REG_CFG20, 0x60, (uint8_t)(auto_mode << 5));
}

/**
 * @brief Set auto-zero frequency
 * @param frequency Auto-zero frequency (0=never, 255=only before first)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetAutoZeroFrequency(uint8_t frequency)
{
    return AS7343_WriteRegister(AS7343_REG_AZ_CONFIG, frequency);
}

/**
 * @brief Set power mode
 * @param power_mode Power mode to set
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetPowerMode(AS7343_PowerMode_t power_mode)
{
    uint8_t enable_reg;
    HAL_StatusTypeDef status;
    
    status = AS7343_ReadRegister(AS7343_REG_ENABLE, &enable_reg);
    if (status != HAL_OK) return status;
    
    switch (power_mode) {
        case AS7343_POWER_OFF:
            enable_reg &= ~(AS7343_ENABLE_PON | AS7343_ENABLE_SP_EN);
            break;
            
        case AS7343_POWER_IDLE:
            enable_reg |= AS7343_ENABLE_PON;
            enable_reg &= ~AS7343_ENABLE_SP_EN;
            break;
            
        case AS7343_POWER_ACTIVE:
            enable_reg |= (AS7343_ENABLE_PON | AS7343_ENABLE_SP_EN);
            break;
            
        default:
            return HAL_ERROR;
    }
    
    return AS7343_WriteRegister(AS7343_REG_ENABLE, enable_reg);
}

/**
 * @brief Enable or disable low power mode
 * @param enable True to enable low power mode
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_EnableLowPowerMode(bool enable)
{
    return AS7343_ModifyRegister(AS7343_REG_CFG0, AS7343_CFG0_LOW_POWER, 
                                 enable ? AS7343_CFG0_LOW_POWER : 0);
}

/**
 * @brief Enable or disable flicker detection
 * @param enable True to enable flicker detection
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_EnableFlickerDetection(bool enable)
{
    return AS7343_ModifyRegister(AS7343_REG_ENABLE, AS7343_ENABLE_FDEN,
                                 enable ? AS7343_ENABLE_FDEN : 0);
}

/**
 * @brief Configure flicker detection parameters
 * @param config Pointer to flicker configuration
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ConfigureFlickerDetection(AS7343_FlickerConfig_t *config)
{
    HAL_StatusTypeDef status;
    uint8_t fd_time_2;
    
    if (config == NULL) return HAL_ERROR;
    
    // Set FD_TIME_1 (low byte)
    status = AS7343_WriteRegister(AS7343_REG_FD_TIME_1, (uint8_t)(config->integration_time & 0xFF));
    if (status != HAL_OK) return status;
    
    // Set FD_TIME_2 (high bits + gain)
    fd_time_2 = ((config->integration_time >> 8) & 0x07) | ((config->gain & 0x0F) << 3);
    status = AS7343_WriteRegister(AS7343_REG_FD_TIME_2, fd_time_2);
    if (status != HAL_OK) return status;
    
    // Set persistence (register bank 1)
    status = AS7343_SetRegisterBank(1);
    if (status != HAL_OK) return status;
    
    status = AS7343_ModifyRegister(AS7343_REG_CFG10, 0x07, config->persistence & 0x07);
    
    // Return to bank 0
    AS7343_SetRegisterBank(0);
    
    return status;
}

/**
 * @brief Read flicker detection status
 * @param flicker_100hz Pointer to store 100Hz detection status
 * @param flicker_120hz Pointer to store 120Hz detection status
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ReadFlickerStatus(bool *flicker_100hz, bool *flicker_120hz)
{
    uint8_t fd_status;
    HAL_StatusTypeDef status;
    
    status = AS7343_ReadRegister(AS7343_REG_FD_STATUS, &fd_status);
    if (status != HAL_OK) return status;
    
    if (flicker_100hz) {
        *flicker_100hz = (fd_status & 0x01) ? true : false;
    }
    
    if (flicker_120hz) {
        *flicker_120hz = (fd_status & 0x02) ? true : false;
    }
    
    return HAL_OK;
}

/**
 * @brief Configure interrupt thresholds and persistence
 * @param low_threshold Low threshold value
 * @param high_threshold High threshold value
 * @param persistence Persistence value (0-15)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ConfigureInterrupts(uint16_t low_threshold, uint16_t high_threshold, uint8_t persistence)
{
    HAL_StatusTypeDef status;
    
    // Set low threshold
    status = AS7343_WriteRegister16(AS7343_REG_SP_TH_L_LSB, low_threshold);
    if (status != HAL_OK) return status;
    
    // Set high threshold
    status = AS7343_WriteRegister16(AS7343_REG_SP_TH_H_LSB, high_threshold);
    if (status != HAL_OK) return status;
    
    // Set persistence
    return AS7343_ModifyRegister(AS7343_REG_PERS, 0x0F, persistence & 0x0F);
}

/**
 * @brief Clear all interrupts
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ClearInterrupts(void)
{
    uint8_t status_reg;
    HAL_StatusTypeDef status;
    
    // Read STATUS register
    status = AS7343_ReadRegister(AS7343_REG_STATUS, &status_reg);
    if (status != HAL_OK) return status;
    
    // Write back to clear (self-clearing bits)
    return AS7343_WriteRegister(AS7343_REG_STATUS, status_reg);
}

/**
 * @brief Configure FIFO
 * @param channel_mask Bit mask of channels to write to FIFO
 * @param threshold FIFO threshold (0-3)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ConfigureFIFO(uint8_t channel_mask, uint8_t threshold)
{
    HAL_StatusTypeDef status;
    
    // Set FIFO map
    status = AS7343_WriteRegister(AS7343_REG_FIFO_MAP, channel_mask & 0x7F);
    if (status != HAL_OK) return status;
    
    // Set FIFO threshold
    return AS7343_ModifyRegister(AS7343_REG_CFG8, 0xC0, (threshold & 0x03) << 6);
}

/**
 * @brief Read data from FIFO
 * @param buffer Buffer to store FIFO data
 * @param bytes_read Pointer to store number of bytes read
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ReadFIFO(uint8_t *buffer, uint16_t *bytes_read)
{
    uint8_t fifo_level;
    HAL_StatusTypeDef status;
    uint16_t to_read;
    
    if (buffer == NULL || bytes_read == NULL) return HAL_ERROR;
    
    // Get FIFO level
    status = AS7343_GetFIFOLevel(&fifo_level);
    if (status != HAL_OK) return status;
    
    // Calculate bytes to read (each entry is 2 bytes)
    to_read = fifo_level * 2;
    *bytes_read = 0;
    
    if (to_read == 0) return HAL_OK;
    
    // Read FIFO data
    for (uint16_t i = 0; i < to_read; i += 2) {
        status = AS7343_ReadRegister16(AS7343_REG_FDATA_L, (uint16_t*)&buffer[i]);
        if (status != HAL_OK) return status;
    }
    
    *bytes_read = to_read;
    return HAL_OK;
}

/**
 * @brief Get FIFO level
 * @param level Pointer to store FIFO level
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_GetFIFOLevel(uint8_t *level)
{
    if (level == NULL) return HAL_ERROR;
    return AS7343_ReadRegister(AS7343_REG_FIFO_LVL, level);
}

/**
 * @brief Clear FIFO buffer
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ClearFIFO(void)
{
    return AS7343_WriteRegister(AS7343_REG_CONTROL, 0x02);  // FIFO_CLR bit
}

/**
 * @brief Set LED current
 * @param current_ma LED current in mA (4-258mA in 2mA steps)
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_SetLEDCurrent(uint8_t current_ma)
{
    uint8_t led_drive;
    
    // Clamp to valid range
    if (current_ma < 4) current_ma = 4;
    if (current_ma > 258) current_ma = 258;
    
    // Convert mA to register value
    led_drive = (current_ma - 4) / 2;
    
    return AS7343_ModifyRegister(AS7343_REG_LED, 0x7F, led_drive);
}

/**
 * @brief Enable or disable LED
 * @param enable True to enable LED
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_EnableLED(bool enable)
{
    return AS7343_ModifyRegister(AS7343_REG_LED, 0x80, enable ? 0x80 : 0x00);
}

/**
 * @brief Get device status
 * @param status Pointer to status structure
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_GetStatus(AS7343_Status_t *status)
{
    HAL_StatusTypeDef hal_status;
    uint8_t status_regs[5];
    
    if (status == NULL) return HAL_ERROR;
    
    // Clear structure
    memset(status, 0, sizeof(AS7343_Status_t));
    
    // Read main status registers
    hal_status = AS7343_ReadRegister(AS7343_REG_STATUS, &status_regs[0]);
    if (hal_status != HAL_OK) return hal_status;
    
    hal_status = AS7343_ReadRegister(AS7343_REG_STATUS2, &status_regs[1]);
    if (hal_status != HAL_OK) return hal_status;
    
    hal_status = AS7343_ReadRegister(AS7343_REG_STATUS4, &status_regs[4]);
    if (hal_status != HAL_OK) return hal_status;
    
    // Parse status
    status->saturation_detected = (status_regs[0] & AS7343_STATUS_ASAT) ? true : false;
    status->data_ready = (status_regs[1] & 0x40) ? true : false;  // AVALID bit
    status->fifo_overflow = (status_regs[4] & 0x80) ? true : false;
    status->over_temperature = (status_regs[4] & 0x20) ? true : false;
    
    // Get FIFO level
    hal_status = AS7343_GetFIFOLevel(&status->fifo_level);
    if (hal_status != HAL_OK) return hal_status;
    
    // Get flicker status
    hal_status = AS7343_ReadFlickerStatus(&status->flicker_100hz_detected, 
                                          &status->flicker_120hz_detected);
    
    return hal_status;
}

/**
 * @brief Perform manual auto-zero
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_ManualAutoZero(void)
{
    HAL_StatusTypeDef status;
    
    // SP_EN must be 0 for manual auto-zero
    status = AS7343_StopMeasurement();
    if (status != HAL_OK) return status;
    
    // Set SP_MAN_AZ bit
    status = AS7343_WriteRegister(AS7343_REG_CONTROL, 0x04);
    if (status != HAL_OK) return status;
    
    // Wait for auto-zero to complete
    HAL_Delay(AS7343_AZ_DELAY_MS);
    
    return HAL_OK;
}

/**
 * @brief Calculate integration time in milliseconds
 * @param atime ATIME value
 * @param astep ASTEP value
 * @return Integration time in milliseconds
 */
uint32_t AS7343_CalculateIntegrationTimeMs(uint8_t atime, uint16_t astep)
{
    uint32_t integration_time_us;
    
    // Integration time = (ATIME + 1) × (ASTEP + 1) × 2.78 µs
    integration_time_us = ((uint32_t)(atime + 1)) * ((uint32_t)(astep + 1)) * 278 / 100;
    
    return integration_time_us / 1000;  // Convert to ms
}

/**
 * @brief Get channel name string
 * @param channel Channel index
 * @return Channel name string
 */
const char* AS7343_GetChannelName(AS7343_Channel_t channel)
{
    if (channel >= sizeof(channel_names) / sizeof(channel_names[0])) {
        return "Unknown";
    }
    return channel_names[channel];
}

/**
 * @brief Dump all registers for debugging
 * @return HAL status
 */
HAL_StatusTypeDef AS7343_DumpRegisters(void)
{
    uint8_t value;
    HAL_StatusTypeDef status;
    
    printf("\n=== AS7343 Register Dump ===\n");
    
    // Bank 0 registers
    printf("\nBank 0 Registers:\n");
    status = AS7343_SetRegisterBank(0);
    if (status != HAL_OK) return status;
    
    uint8_t bank0_regs[] = {
        AS7343_REG_ENABLE, AS7343_REG_ATIME, AS7343_REG_WTIME,
        AS7343_REG_STATUS, AS7343_REG_ASTATUS, AS7343_REG_CFG0,
        AS7343_REG_CFG1, AS7343_REG_CFG3, AS7343_REG_CFG8,
        AS7343_REG_CFG9, AS7343_REG_CFG20, AS7343_REG_LED
    };
    
    for (int i = 0; i < sizeof(bank0_regs); i++) {
        status = AS7343_ReadRegister(bank0_regs[i], &value);
        if (status == HAL_OK) {
            printf("  0x%02X: 0x%02X\n", bank0_regs[i], value);
        }
    }
    
    // Bank 1 registers
    printf("\nBank 1 Registers:\n");
    status = AS7343_SetRegisterBank(1);
    if (status != HAL_OK) return status;
    
    uint8_t bank1_regs[] = {
        AS7343_REG_AUXID, AS7343_REG_REVID, AS7343_REG_ID,
        AS7343_REG_CFG10, AS7343_REG_CFG12, AS7343_REG_GPIO
    };
    
    for (int i = 0; i < sizeof(bank1_regs); i++) {
        status = AS7343_ReadRegister(bank1_regs[i], &value);
        if (status == HAL_OK) {
            printf("  0x%02X: 0x%02X\n", bank1_regs[i], value);
        }
    }
    
    // Return to bank 0
    AS7343_SetRegisterBank(0);
    
    printf("\n===========================\n");
    
    return HAL_OK;
}