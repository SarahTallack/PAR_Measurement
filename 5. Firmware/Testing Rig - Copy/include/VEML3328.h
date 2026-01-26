/**
 * @file veml3328.h
 * @brief VEML3328 RGBCIR Color Sensor Driver Header File
 * @author STM32 Embedded Systems Engineer
 * @version 1.0
 * @date 2024
 * 
 * @details This driver provides a complete interface for the VEML3328 RGBCIR
 * color sensor, supporting all features including multiple integration times,
 * gain settings, sensitivity modes, and power management.
 */

 #ifndef VEML3328_H
 #define VEML3328_H
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 /* Includes ------------------------------------------------------------------*/
 #include "stm32l4xx_hal.h"
 #include <stdint.h>
 #include <stdbool.h>
 
 /* Exported constants --------------------------------------------------------*/
 
 /** VEML3328 I2C Address (7-bit) */
 #define VEML3328_I2C_ADDR           0x10
 
 /** VEML3328 Device ID */
 #define VEML3328_DEVICE_ID          0x28
 
 /** I2C Timeout in milliseconds */
 #define VEML3328_I2C_TIMEOUT        100
 
 /** Sensor settling time after power on (ms) */
 #define VEML3328_POWER_ON_DELAY     10
 
 /** Register Addresses */
 #define VEML3328_REG_CONF           0x00  /**< Configuration register */
 #define VEML3328_REG_C_DATA         0x04  /**< Clear channel data */
 #define VEML3328_REG_R_DATA         0x05  /**< Red channel data */
 #define VEML3328_REG_G_DATA         0x06  /**< Green channel data */
 #define VEML3328_REG_B_DATA         0x07  /**< Blue channel data */
 #define VEML3328_REG_IR_DATA        0x08  /**< IR channel data */
 #define VEML3328_REG_ID             0x0C  /**< Device ID register */
 
 /** Configuration Register Bit Masks */
 #define VEML3328_CONF_SD1           (1 << 15)  /**< Shutdown bit 1 */
 #define VEML3328_CONF_SD_ALS        (1 << 14)  /**< SD_ALS only mode */
 #define VEML3328_CONF_DG_MASK       (3 << 12)  /**< Digital gain mask */
 #define VEML3328_CONF_DG_POS        12          /**< Digital gain position */
 #define VEML3328_CONF_GAIN_MASK     (3 << 10)  /**< Gain mask */
 #define VEML3328_CONF_GAIN_POS      10          /**< Gain position */
 #define VEML3328_CONF_SENS          (1 << 6)   /**< Sensitivity bit */
 #define VEML3328_CONF_IT_MASK       (3 << 4)   /**< Integration time mask */
 #define VEML3328_CONF_IT_POS        4           /**< Integration time position */
 #define VEML3328_CONF_AF            (1 << 3)   /**< Auto/Active force mode */
 #define VEML3328_CONF_TRIG          (1 << 2)   /**< Trigger measurement */
 #define VEML3328_CONF_SD0           (1 << 0)   /**< Shutdown bit 0 */
 
 /* Exported types ------------------------------------------------------------*/
 
 /**
  * @brief Integration time settings
  */
 typedef enum {
     VEML3328_IT_50MS  = 0x00,  /**< 50ms integration time */
     VEML3328_IT_100MS = 0x01,  /**< 100ms integration time */
     VEML3328_IT_200MS = 0x02,  /**< 200ms integration time */
     VEML3328_IT_400MS = 0x03   /**< 400ms integration time */
 } VEML3328_IntegrationTime_t;
 
 /**
  * @brief Digital gain settings
  */
 typedef enum {
     VEML3328_DG_1X  = 0x00,  /**< Digital gain x1 */
     VEML3328_DG_2X  = 0x01,  /**< Digital gain x2 */
     VEML3328_DG_4X  = 0x02   /**< Digital gain x4 */
 } VEML3328_DigitalGain_t;
 
 /**
  * @brief Gain settings
  */
 typedef enum {
     VEML3328_GAIN_0_5X = 0x03,  /**< Gain x1/2 */
     VEML3328_GAIN_1X   = 0x00,  /**< Gain x1 */
     VEML3328_GAIN_2X   = 0x01,  /**< Gain x2 */
     VEML3328_GAIN_4X   = 0x02   /**< Gain x4 */
 } VEML3328_Gain_t;
 
 /**
  * @brief Sensitivity modes
  */
 typedef enum {
     VEML3328_SENS_HIGH = 0x00,  /**< High sensitivity mode */
     VEML3328_SENS_LOW  = 0x01   /**< Low sensitivity mode (1/3) */
 } VEML3328_Sensitivity_t;
 
 /**
  * @brief Measurement modes
  */
 typedef enum {
     VEML3328_MODE_AUTO   = 0x00,  /**< Auto measurement mode */
     VEML3328_MODE_ACTIVE = 0x01   /**< Active force mode */
 } VEML3328_Mode_t;
 
 /**
  * @brief Power modes
  */
 typedef enum {
     VEML3328_POWER_ON       = 0x00,  /**< Power on all channels */
     VEML3328_POWER_SHUTDOWN = 0x01,  /**< Full shutdown */
     VEML3328_POWER_ALS_ONLY = 0x02   /**< Power on G, C, IR only */
 } VEML3328_PowerMode_t;
 
 /**
  * @brief Color channels
  */
 typedef enum {
     VEML3328_CHANNEL_CLEAR = 0x04,  /**< Clear channel */
     VEML3328_CHANNEL_RED   = 0x05,  /**< Red channel */
     VEML3328_CHANNEL_GREEN = 0x06,  /**< Green channel */
     VEML3328_CHANNEL_BLUE  = 0x07,  /**< Blue channel */
     VEML3328_CHANNEL_IR    = 0x08   /**< IR channel */
 } VEML3328_Channel_t;
 
 /**
  * @brief Configuration structure
  */
 typedef struct {
     VEML3328_IntegrationTime_t integration_time;  /**< Integration time setting */
     VEML3328_DigitalGain_t digital_gain;          /**< Digital gain setting */
     VEML3328_Gain_t gain;                         /**< Gain setting */
     VEML3328_Sensitivity_t sensitivity;           /**< Sensitivity mode */
     VEML3328_Mode_t mode;                         /**< Measurement mode */
     VEML3328_PowerMode_t power_mode;              /**< Power mode */
 } VEML3328_Config_t;
 
 /**
  * @brief Measurement data structure
  */
 typedef struct {
     uint16_t clear;   /**< Clear channel data */
     uint16_t red;     /**< Red channel data */
     uint16_t green;   /**< Green channel data */
     uint16_t blue;    /**< Blue channel data */
     uint16_t ir;      /**< IR channel data */
 } VEML3328_Data_t;
 
 /**
  * @brief Device handle structure
  */
 typedef struct {
     I2C_HandleTypeDef *hi2c;        /**< I2C handle pointer */
     VEML3328_Config_t config;       /**< Current configuration */
     uint16_t conf_register;         /**< Configuration register cache */
     bool initialized;               /**< Initialization status */
     HAL_StatusTypeDef last_error;   /**< Last error code */
 } VEML3328_Handle_t;
 
 /* Exported functions --------------------------------------------------------*/
 
 /* Initialization and Configuration */
 HAL_StatusTypeDef VEML3328_Init(VEML3328_Handle_t *handle, I2C_HandleTypeDef *hi2c);
 HAL_StatusTypeDef VEML3328_DeInit(VEML3328_Handle_t *handle);
 HAL_StatusTypeDef VEML3328_Configure(VEML3328_Handle_t *handle, VEML3328_Config_t *config);
 HAL_StatusTypeDef VEML3328_GetConfiguration(VEML3328_Handle_t *handle, VEML3328_Config_t *config);
 HAL_StatusTypeDef VEML3328_SetDefaults(VEML3328_Handle_t *handle);
 
 /* Power Management */
 HAL_StatusTypeDef VEML3328_SetPowerMode(VEML3328_Handle_t *handle, VEML3328_PowerMode_t mode);
 HAL_StatusTypeDef VEML3328_PowerOn(VEML3328_Handle_t *handle);
 HAL_StatusTypeDef VEML3328_PowerOff(VEML3328_Handle_t *handle);
 
 /* Measurement Functions */
 HAL_StatusTypeDef VEML3328_ReadAllChannels(VEML3328_Handle_t *handle, VEML3328_Data_t *data);
 HAL_StatusTypeDef VEML3328_ReadSingleChannel(VEML3328_Handle_t *handle, VEML3328_Channel_t channel, uint16_t *value);
 HAL_StatusTypeDef VEML3328_TriggerMeasurement(VEML3328_Handle_t *handle);
 bool VEML3328_IsMeasurementReady(VEML3328_Handle_t *handle);
 
 /* Individual Configuration Functions */
 HAL_StatusTypeDef VEML3328_SetIntegrationTime(VEML3328_Handle_t *handle, VEML3328_IntegrationTime_t time);
 HAL_StatusTypeDef VEML3328_SetDigitalGain(VEML3328_Handle_t *handle, VEML3328_DigitalGain_t gain);
 HAL_StatusTypeDef VEML3328_SetGain(VEML3328_Handle_t *handle, VEML3328_Gain_t gain);
 HAL_StatusTypeDef VEML3328_SetSensitivity(VEML3328_Handle_t *handle, VEML3328_Sensitivity_t sensitivity);
 HAL_StatusTypeDef VEML3328_SetMode(VEML3328_Handle_t *handle, VEML3328_Mode_t mode);
 
 /* Utility Functions */
 HAL_StatusTypeDef VEML3328_VerifyDevice(VEML3328_Handle_t *handle);
 HAL_StatusTypeDef VEML3328_SoftReset(VEML3328_Handle_t *handle);
 uint32_t VEML3328_GetMeasurementTime(VEML3328_Handle_t *handle);
 HAL_StatusTypeDef VEML3328_GetLastError(VEML3328_Handle_t *handle);
 
 /* Calibration and Conversion Functions */
 float VEML3328_ConvertToLux(VEML3328_Handle_t *handle, uint16_t green_counts);
 void VEML3328_CalculateColorTemperature(VEML3328_Data_t *data, float *temperature, float *tint);
 
 /* Low-level Register Access (for advanced users) */
 HAL_StatusTypeDef VEML3328_WriteRegister(VEML3328_Handle_t *handle, uint8_t reg, uint16_t value);
 HAL_StatusTypeDef VEML3328_ReadRegister(VEML3328_Handle_t *handle, uint8_t reg, uint16_t *value);
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif /* VEML3328_H */