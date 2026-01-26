/*
 * Main_User.cpp
 *
 *  Created on: 17 July 2020
 *  Modified on : 13 August 2020
 *      Author: HWanyusof
 */

#include "VEML3328.h"
#include "VEML3328_Prototypes.h"

//Global Variables
Word value;
char mode;

//The Parameters have to be set here 
Byte Sense = VEML3328_High_Sense;
Byte IT = VEML3328_IT_50ms;
Byte Gain = VEML3328_Gainx1;
Byte DG = VEML3328_DgGainx1;

//Switch the I2C Bus number here
int I2C_Bus = 2;
    
  
void setup()
{
	/* Place your initialization/startup code here (e.g. MyInst_Start()) */
	Serial.begin(9600);

	/* Comment/Uncomment this section if Reset is needed/not needed */
	Reset_Sensor();

	/* Choose a Desired Mode and comment the other one */
	ALS_Mode();
	Auto_Mode(); //Also known as Self-Timed Mode
	//AF_Mode();
}

void AF_Mode()
{
	//1.)Initialization
	//Disable the Colour Sensor
	VEML3328_Set_SD(VEML3328_SD_OFF0);
	//Setting up AF Mode
	VEML3328_Set_AF(VEML3328_AF_Force);
	//Switch the colour sensor on
	VEML3328_Set_SD(VEML3328_SD_ON0);

	//2.) Setting up the Sensor
	//0x00
	//Set Digital Gain 
	VEML3328_Set_DgGain(DG);
	//Set Analog Gain
	VEML3328_Set_Gain(Gain);
	//Set Sensitivity of the sensor high or 1/3
	VEML3328_Set_Sense(Sense);
	//Set integration time of the sensor. This is time sensor will take for one measurement
	VEML3328_Set_IT(IT);

	//Tag mode to be AF Mode
	mode = 'A';
}

void Auto_Mode()
{
	//1.)Initialization
	//Disable the Colour Sensor
	VEML3328_Set_SD(VEML3328_SD_OFF0);
	//Setting up AF Mode
	VEML3328_Set_AF(VEML3328_Auto);
	//Switch the colour sensor on
	VEML3328_Set_SD(VEML3328_SD_ON0);

	//2.) Setting up the Sensor
	//0x00
	//Set Digital Gain 
	VEML3328_Set_DgGain(DG);
	//Set Analog Gain
	VEML3328_Set_Gain(Gain);
	//Set Sensitivity of the sensor high or 1/3
	VEML3328_Set_Sense(Sense);
	//Set integration time of the sensor. This is time sensor will take for one measurement
	VEML3328_Set_IT(IT);

	//Tag mode to be Auto (Self-Timed) Mode
	mode = 'S';
}

void ALS_Mode()
{
	//Switch on/off ALS Channels or Switch on/off all Channels
	VEML3328_Set_SD_ALS_Only(VEML3328_SD_ALS_OFF);
}

/* Loop to run Application */
void loop() 
{  
	//Read all of the Register, Proximity Sensor Data and then print it via COM port
	Print_Sensor(mode,DG,Gain,IT,Sense);

	/* Place your application code here. */
}