/**
 * @file ina219.h
 * @brief INA219 Bidirectional Current/Power Monitor Driver for STM32
 * @author STM32 Driver Team
 * @version 1.0.0
 * @date 2024
 *
 * @details High-precision driver for Texas Instruments INA219 current/power monitor
 *          optimized for STM32 microcontrollers using HAL I2C2 peripheral.
 *
 * Features:
 * - Voltage measurement: 0-26V bus voltage
 * - Current measurement: Bidirectional with programmable shunt resistor
 * - Power calculation: Automatic power computation
 * - Configurable PGA gain: ±40mV, ±80mV, ±160mV, ±320mV
 * - 12-bit ADC with averaging options
 * - Multiple device support on single I2C bus
 * - Thread-safe operation with mutex support
 * - Comprehensive error handling
 */

#ifndef INA219_H
#define INA219_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h"  /* Adjust based on your STM32 family */
#include <stdint.h>
#include <stdbool.h>

/* Configuration Options -----------------------------------------------------*/
#ifdef INA219_USE_FREERTOS
#include "cmsis_os.h"
#endif

/* I2C Configuration ---------------------------------------------------------*/
#define INA219_I2C_TIMEOUT_MS       100     /* Default I2C timeout */
#define INA219_MAX_DEVICES          16      /* Maximum INA219 devices on bus */

/* INA219 I2C Addresses ------------------------------------------------------*/
typedef enum {
    INA219_ADDR_40 = 0x40,  /* A0=GND, A1=GND */
    INA219_ADDR_41 = 0x41,  /* A0=VS+, A1=GND */
    INA219_ADDR_42 = 0x42,  /* A0=SDA, A1=GND */
    INA219_ADDR_43 = 0x43,  /* A0=SCL, A1=GND */
    INA219_ADDR_44 = 0x44,  /* A0=GND, A1=VS+ */
    INA219_ADDR_45 = 0x45,  /* A0=VS+, A1=VS+ */
    INA219_ADDR_46 = 0x46,  /* A0=SDA, A1=VS+ */
    INA219_ADDR_47 = 0x47,  /* A0=SCL, A1=VS+ */
    INA219_ADDR_48 = 0x48,  /* A0=GND, A1=SDA */
    INA219_ADDR_49 = 0x49,  /* A0=VS+, A1=SDA */
    INA219_ADDR_4A = 0x4A,  /* A0=SDA, A1=SDA */
    INA219_ADDR_4B = 0x4B,  /* A0=SCL, A1=SDA */
    INA219_ADDR_4C = 0x4C,  /* A0=GND, A1=SCL */
    INA219_ADDR_4D = 0x4D,  /* A0=VS+, A1=SCL */
    INA219_ADDR_4E = 0x4E,  /* A0=SDA, A1=SCL */
    INA219_ADDR_4F = 0x4F   /* A0=SCL, A1=SCL */
} INA219_Address_t;

/* Register Addresses --------------------------------------------------------*/
typedef enum {
    INA219_REG_CONFIG       = 0x00,    /* Configuration Register */
    INA219_REG_SHUNT_VOLT   = 0x01,    /* Shunt Voltage Register */
    INA219_REG_BUS_VOLT     = 0x02,    /* Bus Voltage Register */
    INA219_REG_POWER        = 0x03,    /* Power Register */
    INA219_REG_CURRENT      = 0x04,    /* Current Register */
    INA219_REG_CALIBRATION  = 0x05     /* Calibration Register */
} INA219_Register_t;

/* Configuration Register Bit Definitions ------------------------------------*/
/* Bus Voltage Range */
typedef enum {
    INA219_BUS_RANGE_16V = 0,    /* 0-16V range */
    INA219_BUS_RANGE_32V = 1     /* 0-32V range (default) */
} INA219_BusRange_t;

/* PGA Gain and Range Settings */
typedef enum {
    INA219_PGA_GAIN_1   = 0x00,    /* Gain 1, ±40mV range */
    INA219_PGA_GAIN_2   = 0x01,    /* Gain /2, ±80mV range */
    INA219_PGA_GAIN_4   = 0x02,    /* Gain /4, ±160mV range */
    INA219_PGA_GAIN_8   = 0x03     /* Gain /8, ±320mV range (default) */
} INA219_PGAGain_t;

/* ADC Resolution/Averaging Settings */
typedef enum {
    INA219_ADC_9BIT_1S      = 0x00,    /* 9-bit, 1 sample, 84μs */
    INA219_ADC_10BIT_1S     = 0x01,    /* 10-bit, 1 sample, 148μs */
    INA219_ADC_11BIT_1S     = 0x02,    /* 11-bit, 1 sample, 276μs */
    INA219_ADC_12BIT_1S     = 0x03,    /* 12-bit, 1 sample, 532μs (default) */
    INA219_ADC_12BIT_2S     = 0x09,    /* 12-bit, 2 samples, 1.06ms */
    INA219_ADC_12BIT_4S     = 0x0A,    /* 12-bit, 4 samples, 2.13ms */
    INA219_ADC_12BIT_8S     = 0x0B,    /* 12-bit, 8 samples, 4.26ms */
    INA219_ADC_12BIT_16S    = 0x0C,    /* 12-bit, 16 samples, 8.51ms */
    INA219_ADC_12BIT_32S    = 0x0D,    /* 12-bit, 32 samples, 17.02ms */
    INA219_ADC_12BIT_64S    = 0x0E,    /* 12-bit, 64 samples, 34.05ms */
    INA219_ADC_12BIT_128S   = 0x0F     /* 12-bit, 128 samples, 68.10ms */
} INA219_ADCConfig_t;

/* Operating Modes */
typedef enum {
    INA219_MODE_POWER_DOWN          = 0x00,    /* Power-down */
    INA219_MODE_SHUNT_TRIG          = 0x01,    /* Shunt voltage, triggered */
    INA219_MODE_BUS_TRIG            = 0x02,    /* Bus voltage, triggered */
    INA219_MODE_SHUNT_BUS_TRIG      = 0x03,    /* Shunt and bus, triggered */
    INA219_MODE_ADC_OFF             = 0x04,    /* ADC off (disabled) */
    INA219_MODE_SHUNT_CONT          = 0x05,    /* Shunt voltage, continuous */
    INA219_MODE_BUS_CONT            = 0x06,    /* Bus voltage, continuous */
    INA219_MODE_SHUNT_BUS_CONT      = 0x07,    /* Shunt and bus, continuous (default) */
    INA219_MODE_RESET               = 0x8000     /* Reset device */
} INA219_Mode_t;

/* Error Codes ---------------------------------------------------------------*/
typedef enum {
    INA219_OK                   = 0,        /* No error */
    INA219_ERROR_I2C           = -1,        /* I2C communication error */
    INA219_ERROR_TIMEOUT       = -2,        /* Operation timeout */
    INA219_ERROR_INVALID_PARAM = -3,        /* Invalid parameter */
    INA219_ERROR_NOT_READY     = -4,        /* Device not ready */
    INA219_ERROR_OVERFLOW      = -5,        /* Math overflow in device */
    INA219_ERROR_CALIBRATION   = -6,        /* Calibration error */
    INA219_ERROR_NULL_PTR      = -7,        /* Null pointer passed */
    INA219_ERROR_NOT_INIT      = -8         /* Device not initialized */
} INA219_Error_t;

/* Data Structures -----------------------------------------------------------*/

/**
 * @brief INA219 Configuration Structure
 */
typedef struct {
    INA219_BusRange_t   busRange;          /* Bus voltage range */
    INA219_PGAGain_t    pgaGain;           /* PGA gain setting */
    INA219_ADCConfig_t  busADC;            /* Bus ADC resolution/averaging */
    INA219_ADCConfig_t  shuntADC;          /* Shunt ADC resolution/averaging */
    INA219_Mode_t       mode;              /* Operating mode */
} INA219_Config_t;

/**
 * @brief Calibration Parameters
 */
typedef struct {
    float   shuntResistor;      /* Shunt resistor value in ohms */
    float   maxExpectedCurrent; /* Maximum expected current in amperes */
    float   currentLSB;         /* Current LSB in amperes */
    float   powerLSB;           /* Power LSB in watts */
    uint16_t calibrationValue;  /* Calculated calibration register value */
} INA219_Calibration_t;

/**
 * @brief Measurement Data Structure
 */
typedef struct {
    float   shuntVoltage;       /* Shunt voltage in volts */
    float   busVoltage;         /* Bus voltage in volts */
    float   current;            /* Current in amperes */
    float   power;              /* Power in watts */
    bool    overflow;           /* Math overflow flag */
    bool    ready;              /* Conversion ready flag */
    uint32_t timestamp;         /* Measurement timestamp (optional) */
} INA219_Measurement_t;

/**
 * @brief Alert Configuration
 */
typedef struct {
    bool    enableOverCurrent;      /* Enable over-current alert */
    bool    enableUnderCurrent;     /* Enable under-current alert */
    bool    enableOverVoltage;      /* Enable over-voltage alert */
    bool    enableUnderVoltage;     /* Enable under-voltage alert */
    bool    enableOverPower;        /* Enable over-power alert */
    float   overCurrentThreshold;   /* Over-current threshold in amperes */
    float   underCurrentThreshold;  /* Under-current threshold in amperes */
    float   overVoltageThreshold;   /* Over-voltage threshold in volts */
    float   underVoltageThreshold;  /* Under-voltage threshold in volts */
    float   overPowerThreshold;     /* Over-power threshold in watts */
} INA219_AlertConfig_t;

/**
 * @brief INA219 Device Handle
 */
typedef struct {
    I2C_HandleTypeDef   *hi2c;              /* I2C handle (should be hi2c2) */
    INA219_Address_t    address;            /* Device I2C address */
    INA219_Config_t     config;             /* Device configuration */
    INA219_Calibration_t calibration;       /* Calibration parameters */
    INA219_AlertConfig_t alertConfig;       /* Alert configuration */
    bool                initialized;         /* Initialization flag */
    uint32_t            timeout;             /* I2C timeout in ms */
    
#ifdef INA219_USE_FREERTOS
    osMutexId           mutex;              /* Mutex for thread safety */
#endif
    
    /* Alert callback function pointer */
    void (*alertCallback)(struct INA219_Handle *handle, uint32_t alerts);
    
    /* User data pointer */
    void *userData;
    
} INA219_Handle_t;

/* Public Function Prototypes ------------------------------------------------*/
INA219_Error_t INA219_WriteRegister(INA219_Handle_t *handle, 
                                    INA219_Register_t reg, uint16_t value);
INA219_Error_t INA219_ReadRegister(INA219_Handle_t *handle, 
                                    INA219_Register_t reg, uint16_t *value);
/* Initialization and Configuration */
INA219_Error_t INA219_Init(INA219_Handle_t *handle, I2C_HandleTypeDef *hi2c, 
                          INA219_Address_t address);
INA219_Error_t INA219_DeInit(INA219_Handle_t *handle);
INA219_Error_t INA219_Reset(INA219_Handle_t *handle);
INA219_Error_t INA219_Configure(INA219_Handle_t *handle, const INA219_Config_t *config);
INA219_Error_t INA219_GetConfiguration(INA219_Handle_t *handle, INA219_Config_t *config);

/* Calibration Functions */
INA219_Error_t INA219_Calibrate(INA219_Handle_t *handle, float shuntResistor, 
                               float maxExpectedCurrent);
INA219_Error_t INA219_SetCalibration(INA219_Handle_t *handle, uint16_t calibrationValue);
INA219_Error_t INA219_GetCalibration(INA219_Handle_t *handle, uint16_t *calibrationValue);
INA219_Error_t INA219_CalculateCalibration(float shuntResistor, float maxExpectedCurrent,
                                          INA219_Calibration_t *calibration);

/* Measurement Functions */
INA219_Error_t INA219_ReadShuntVoltage(INA219_Handle_t *handle, float *voltage);
INA219_Error_t INA219_ReadBusVoltage(INA219_Handle_t *handle, float *voltage);
INA219_Error_t INA219_ReadCurrent(INA219_Handle_t *handle, float *current);
INA219_Error_t INA219_ReadPower(INA219_Handle_t *handle, float *power);
INA219_Error_t INA219_ReadAll(INA219_Handle_t *handle, INA219_Measurement_t *measurement);

/* Power Management */
INA219_Error_t INA219_Sleep(INA219_Handle_t *handle);
INA219_Error_t INA219_Wake(INA219_Handle_t *handle);
INA219_Error_t INA219_SetMode(INA219_Handle_t *handle, INA219_Mode_t mode);

/* Alert Functions */
INA219_Error_t INA219_ConfigureAlerts(INA219_Handle_t *handle, 
                                     const INA219_AlertConfig_t *alertConfig);
INA219_Error_t INA219_CheckAlerts(INA219_Handle_t *handle, uint32_t *alerts);
INA219_Error_t INA219_ClearAlerts(INA219_Handle_t *handle);
INA219_Error_t INA219_SetAlertCallback(INA219_Handle_t *handle, 
                                       void (*callback)(INA219_Handle_t*, uint32_t));

/* Utility Functions */
INA219_Error_t INA219_GetDeviceID(INA219_Handle_t *handle, uint16_t *deviceID);
INA219_Error_t INA219_IsConversionReady(INA219_Handle_t *handle, bool *ready);
INA219_Error_t INA219_TriggerConversion(INA219_Handle_t *handle);
const char* INA219_GetErrorString(INA219_Error_t error);

/* Multi-Device Support */
INA219_Error_t INA219_ScanBus(I2C_HandleTypeDef *hi2c, INA219_Address_t *addresses, 
                             uint8_t *count);
INA219_Error_t INA219_ReadMultiple(INA219_Handle_t *handles, uint8_t count, 
                                  INA219_Measurement_t *measurements);

/* Debug Functions */
#ifdef INA219_DEBUG
void INA219_DumpRegisters(INA219_Handle_t *handle);
void INA219_PrintMeasurement(const INA219_Measurement_t *measurement);
#endif

#ifdef __cplusplus
}
#endif

#endif /* INA219_H */