/*
 * VEML3328_Prototypes.h
 *
 * Created: 17 July 2020
 * Modified: 13 August 2020
 * Author: HWanyusof
 */ 

#include "typedefinition.h"

#ifdef Cypress
	#include "project.h"
#endif

#ifdef Atmel
	#include "asf.h"
#endif

#ifdef STM
	#include "stm32f4xx_hal.h"
#endif

#ifdef Teensy35
	#include <i2c_t3.h>
#endif

//****************************************************************************************************
//****************************************Sensor API FP***********************************************

//Set Sensitivity of the sensor high or 1/3
void VEML3328_Set_Sense(Byte Sense_Bit);

//Set integration time of the sensor. This is time sensor will take for one measurement
void VEML3328_Set_IT(Byte IT_Time);

//Set to active force mode each measurement has to be triggered by calling function Set_Trig()
void VEML3328_Set_AF(Byte AF_Bit);

//Set trigger to start a measurement
void VEML3328_Set_Trig();

//switch on the sensor
void VEML3328_Set_SD(Byte SD_Bit);

// only the green channel is active
void VEML3328_Set_SD_ALS_Only(Byte ALS_Only);

//Set digital Gain 
void VEML3328_Set_DgGain(Byte DgGain_Bit);

//Set analog Gain
void VEML3328_Set_Gain(Byte Gain_Bit);

//Universal function to write data to the sensor
void VEML3328_Write_Reg(Byte RegAdress, Byte LowByte, Byte HighByte);

//Universal function to read data from the sensor
Word  VEML3328_Read_Reg(Byte Cmd);

//Read raw data from the clear channel
Word  VEML3328_Get_Clear_Data();

//Read raw data from the red channel
Word  VEML3328_Get_Red_Data();

//Read raw data from green channel
Word  VEML3328_Get_Green_Data();

//Read raw data from blue channel
Word  VEML3328_Get_Blue_Data();

//Read raw data from IR channel
Word  VEML3328_Get_IR_Data();
 
//****************************************************************************************************
//**************************************Application API FP********************************************
 
// Calculate the sensitivity (in lux/count) of the sensor from the setup
float VEML3328_Cal_Sensitivity(Byte Sens, Byte IT, Byte Gain, Byte DG);

// Calculate the Als (Lux)
float VEML3328_Cal_Lux(float Sensitivity, float Count);

// Calculate the CCT using the emprical approach
float VEML3328_Cal_CCT(float Red_Count, float Green_Count, float Blue_Count);
 
//Print the Register Value (Only supported for PSoc Cypress and Teensy35)
void Print_Sensor(char mode, Byte DG, Byte Gain, Byte IT, Byte Sense);

//Reset the Sensor to the default value
void Reset_Sensor();

// Reverses a string 'str' of length 'len' 
void reverse(char* str, int len);

//Convert int to string
int intToStr(int x, char str[], int d);

// Converts a floating-point/double number to a string. 
void ftoa(float n, char* res, int afterpoint);
