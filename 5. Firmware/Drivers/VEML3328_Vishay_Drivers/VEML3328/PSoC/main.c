/*
 * Main_User.c
 *
 *  Created on: 29 April 2020
 *  Modified on : 23 July 2020
 *      Author: HWanyusof
 */

#include "VEML3328.h"
#include "VEML3328_Prototypes.h"
#include "project.h"

//Global Variable
char mode;

//Set the parameters here
int Sense = VEML3328_High_Sense;
int IT = VEML3328_IT_50ms;
int Gain = VEML3328_Gainx1;
int DG = VEML3328_DgGainx1;

//Switch the I2C Bus number here
int I2C_Bus = 2;

/* Function Prototypes */
void AF_Mode();
void Auto_Mode();
void ALS_Mode();

int main(void)
{
    /* Enable global interrupts. */
    CyGlobalIntEnable;
    
    /* Place your initialization/startup code here (e.g. MyInst_Start()) */
    I2C_1_Start();
    CDC_Start(0,CDC_5V_OPERATION);
    CDC_CDC_Init();
    
    /* Comment/Uncomment this section if Reset is needed/not needed */
    Reset_Sensor();
    CyDelay(200);

    /* Choose a Desired Mode and comment the other one */
    ALS_Mode();
    Auto_Mode(); //Also known as Self-Timed Mode
    //AF_Mode();
    
    /* Loop to run Application */
    for(;;)
    {
		//Read all of the Register, Proximity Sensor Data and then print it via COM port
        Print_Sensor(mode,DG,Gain,IT,Sense);
        
        /* Place your application code here. */
    }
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
    
    while (I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER){}
	CyDelay(1000);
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
    
    while (I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER){}
	CyDelay(1000);
}

void ALS_Mode()
{
    //Switch on/off ALS Channels or Switch on/off all Channels
    VEML3328_Set_SD_ALS_Only(VEML3328_SD_ALS_OFF);
}