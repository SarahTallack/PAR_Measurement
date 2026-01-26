#ifndef _AS7341_H_
#define _AS7341_H_

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h" 
#include <stdint.h>
#include <stdbool.h>
#include "i2c.h"

// #define true 1
// #define false 0
// #define INPUT 0
// #define OUTPUT 1

/* AS7341 I2C Address and Registers */
#define AS7341_ADDRESS       (0X39)

#define AS7341_ASTATUS     (0X60) //ASTATUS Register (Address 0x60 or 0x94)

#define AS7341_CONFIG      (0X70)
#define AS7341_STAT        (0X71)
#define AS7341_EDGE        (0X72)
#define AS7341_CPIO        (0X73)
#define AS7341_LED         (0X74)

#define AS7341_ENABLE      (0X80)
#define AS7341_ATIME       (0X81)
#define AS7341_WTIME       (0X83)

#define AS7341_SP_TH_L_LSB (0X84)
#define AS7341_SP_TH_L_MSB (0X85)
#define AS7341_SP_TH_H_LSB (0X86)
#define AS7341_SP_TH_H_MSB (0X87)
#define AS7341_AUXID       (0X90)
#define AS7341_REVID       (0X91)

#define AS7341_ID          (0X92)
#define AS7341_STATUS_1    (0X93)

//#define AS7341_ASTATUS     (0X94)

#define AS7341_CH0_DATA_L  (0X95)
#define AS7341_CH0_DATA_H  (0X96)
#define AS7341_CH1_DATA_L  (0X97)
#define AS7341_CH1_DATA_H  (0X98)
#define AS7341_CH2_DATA_L  (0X99)
#define AS7341_CH2_DATA_H  (0X9A)
#define AS7341_CH3_DATA_L  (0X9B)
#define AS7341_CH3_DATA_H  (0X9C)
#define AS7341_CH4_DATA_L  (0X9D)
#define AS7341_CH4_DATA_H  (0X9E)
#define AS7341_CH5_DATA_L  (0X9F)
#define AS7341_CH5_DATA_H  (0XA0)

#define AS7341_STATUS_2    (0XA3)
#define AS7341_STATUS_3    (0XA4)
#define AS7341_STATUS_5    (0XA6)
#define AS7341_STATUS_6    (0XA7)
#define AS7341_CFG_0       (0XA9)
#define AS7341_CFG_1       (0XAA)
#define AS7341_CFG_3       (0XAC)
#define AS7341_CFG_6       (0XAF)
#define AS7341_CFG_8       (0XB1)
#define AS7341_CFG_9       (0XB2)
#define AS7341_CFG_10      (0XB3)
#define AS7341_CFG_12      (0XB5)


#define AS7341_PERS          (0XBD)
#define AS7341_GPIO_2        (0XBE)
#define AS7341_ASTEP_L       (0XCA)
#define AS7341_ASTEP_H       (0XCB)
#define AS7341_AGC_GAIN_MAX  (0XCF)
#define AS7341_AZ_CONFIG     (0XD6)
#define AS7341_FD_TIME_1     (0XD8)
#define AS7341_TIME_2        (0XDA)
#define AS7341_CFG0          (0XD7)
#define AS7341_STATUS        (0XDB)
#define AS7341_INTENAB       (0XF9)
#define AS7341_CONTROL       (0XFA)
#define AS7341_FIFO_MAP      (0XFC)
#define AS7341_FIFO_LVL      (0XFD)
#define AS7341_FDATA_L       (0XFE)
#define AS7341_FDATA_H       (0XFF)

// CFG1 Register Bits
#define AS7341_CFG1_AGAIN_0_5X          0x00    ///< 0.5x gain
#define AS7341_CFG1_AGAIN_1X            0x01    ///< 1x gain
#define AS7341_CFG1_AGAIN_2X            0x02    ///< 2x gain
#define AS7341_CFG1_AGAIN_4X            0x03    ///< 4x gain
#define AS7341_CFG1_AGAIN_8X            0x04    ///< 8x gain
#define AS7341_CFG1_AGAIN_16X           0x05    ///< 16x gain
#define AS7341_CFG1_AGAIN_32X           0x06    ///< 32x gain
#define AS7341_CFG1_AGAIN_64X           0x07    ///< 64x gain
#define AS7341_CFG1_AGAIN_128X          0x08    ///< 128x gain
#define AS7341_CFG1_AGAIN_256X          0x09    ///< 256x gain
#define AS7341_CFG1_AGAIN_512X          0x0A    ///< 512x gain


// #define AS7341_GPIO               4


//   /**
//     The measurement mode of spectrum sensor
//   */
//   typedef enum {
//     eSpm = 0,/**<SPM>*/
//     eSyns = 1,/**<SYNS*/
//     eSynd = 3,/**<SYND>*/
    
//   }eMode_t;
  
//    /**
//     The modes of channel mapping 
//   */
//   typedef enum{
//     eF1F4ClearNIR,/**<Map the values of the registers of 6 channels to F1,F2,F3,F4,clear,NIR>*/
//     eF5F8ClearNIR,/**<Map the values of the registers of 6 channels to F5,F6,F7,F8,clear,NIR>*/
//   }eChChoose_t;
  
//     /**
//     Represent 10 different photodiode measurement channels 
//   */
//   typedef enum{
//     eCH_F1,
//     eCH_F2,
//     eCH_F3,
//     eCH_F4,
//     eCH_F5,
//     eCH_F6,
//     eCH_F7,
//     eCH_F8,
//     eCH_CLEAR,
//     eCH_NIR,
//   }eChannel_t;
  
//    /**
//     The values of the registers of 6 channels under eF1F4ClearNIR
//   */
//   typedef struct{
//     uint16_t channel1;/**<channel1 diode data>*/
//     uint16_t channel2;/**<channel2 diode data>*/
//     uint16_t channel3;/**<channel3 diode data>*/
//     uint16_t channel4;/**<channel4 diode data>*/
//     uint16_t CLEAR;/**<clear diode data>*/
//     uint16_t NIR;/**<NIR diode data>*/
//   }sModeOneData_t;

//     /**
//     The values of the registers of 6 channels under eF5F8ClearNIR
//   */
//   typedef struct{
//     uint16_t channel5;/**<channel5 diode data>*/
//     uint16_t channel6;/**<channel6 diode data>*/
//     uint16_t channel7;/**<channel7 diode data>*/
//     uint16_t channel8;/**<channel8 diode data>*/
//     uint16_t CLEAR;/**<clear diode data>*/
//     uint16_t NIR;/**<NIR diode data>*/
//   }sModeTwoData_t;

/* Type Definitions ----------------------------------------------------------*/

/**
 * @brief Measurement mode for the sensor
 */
typedef enum {
    eSpm = 0, // SPM (Sequential Processing Mode)
    eSyns = 1, // SYNS (Synchronous Start)
    eSynd = 2, // SYND (Synchronous Start with Wait)
} eMode_t;

/**
 * @brief SMUX channel configuration for measurement
 */
typedef enum {
    eF1F4ClearNIR = 0,
    eF5F8ClearNIR = 1,
} eChChoose_t;

/**
 * @brief AS7341 Configuration Structure
 */
typedef struct {
    eMode_t mode;                   // Measurement mode for sensor
    uint8_t gain;                   // Analog gain setting (0-10)
    uint8_t integration_time;       // ATIME register value (0-255)
    uint16_t integration_steps;     // ASTEP register value (0-65534)
    uint8_t smux_config;            // Channel configuration
    uint8_t interrupt_enable;       // Interrupt configuration
} AS7341_Config_t;

/**
 * @brief Unified data structure for all AS7341 spectral channels.
 */
typedef struct {
    uint16_t f1;         // 415nm (Violet)
    uint16_t f2;         // 445nm (Indigo)
    uint16_t f3;         // 480nm (Blue)
    uint16_t f4;         // 515nm (Cyan)
    uint16_t f5;         // 555nm (Green)
    uint16_t f6;         // 590nm (Yellow)
    uint16_t f7;         // 630nm (Orange)
    uint16_t f8;         // 680nm (Red)
    uint16_t clear;      // Clear channel
    uint16_t nir;        // Near-Infrared
    uint8_t  astatus;    // ADC status at time of reading
} AS7341_SpectralData_t;

/* Function Prototypes -------------------------------------------------------*/
uint8_t AS7341_Init(eMode_t mode);
HAL_StatusTypeDef AS7341_ConfigureDevice(AS7341_Config_t *config);
void AS7341_Enable(int flag);
void AS7341_EnableSpectralMeasure(int flag);
void AS7341_EnableSMUX(int flag);
void AS7341_EnableFlickerDetection(int flag);
void F1F4_Clear_NIR(void);
void F5F8_Clear_NIR(void);
void FDConfig(void);
void AS7341_startMeasure(eChChoose_t mode);
uint8_t AS7341_ReadFlickerData(void);
uint16_t AS7341_GetChannelData(uint8_t channel);
// sModeOneData_t AS7341_ReadSpectralDataOne(void);
// sModeTwoData_t AS7341_ReadSpectralDataTwo(void);

void AS7341_ReadAllChannels(AS7341_SpectralData_t *data);

void AS7341_Config(eMode_t mode);
int AS7341_MeasureComplete(void);
void AS7341_SetGpioMode(uint8_t mode);
void AS7341_SetBank(uint8_t addr);
void AS7341_EnableLED(int flag);
void AS7341_ControlLed(uint8_t LED,uint8_t current);
void AS7341_INTerrupt(void);
void AS7341_ClearInterrupt(void);
void AS7341_EnableSpectralInterrupt(int flag);
void AS7341_SetThreshold(uint16_t lowThre,uint16_t highThre);
uint16_t AS7341_GetLowThreshold(void);
uint16_t AS7341_GetHighThreshold(void);
void AS7341_ATIME_config(uint8_t value);
void AS7341_ASTEP_config(uint16_t value);
void AS7341_AGAIN_config(uint8_t value);
void AS7341_SetInterruptPersistence(uint8_t value);
void AS7341_SetSpectralThresholdChannel(uint8_t value);
void AS7341_SynsINT_sel(void);
void AS7341_disableALL(void);

void DEV_I2C_Init(uint8_t Add);
void I2C_Write_Byte(uint8_t Cmd, uint8_t value);
int I2C_Read_Byte(uint8_t Cmd);
int I2C_Read_Word(uint8_t Cmd);

#endif
