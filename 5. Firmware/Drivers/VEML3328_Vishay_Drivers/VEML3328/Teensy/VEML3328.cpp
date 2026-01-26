/*
 * VEML3328.cpp
 *
 * Created: 17 July 2020
 * Modified: 13 August 2020
 * Author: HWanyusof
 */ 


#include "VEML3328_Prototypes.h"
#include "VEML3328.h"
#include "I2C_Functions.h"

extern int I2C_Bus;

//****************************************************************************************************
//*****************************************Sensor API*************************************************

//Switch on the colour sensor (Bit 0 and Bit 15 Reg 0x00)
void VEML3328_Set_SD(Byte SD_Bit)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]&~(VEML3328_SD_OFF0|VEML3328_SD_ON0))|SD_Bit;
	VEML3328_Data.WData[1] = ((VEML3328_Data.RData[1]&~(VEML3328_SD_OFF1|VEML3328_SD_ON1))|SD_Bit<<7);
	WriteI2C_Bus(&VEML3328_Data);
}

// Switch on the ALS Sensor only (Bit 14 Reg 0x00)
void VEML3328_Set_SD_ALS_Only(Byte ALS_Only)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]);
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]&~(VEML3328_SD_ALS_Only|VEML3328_SD_ALS_OFF))|ALS_Only;
	WriteI2C_Bus(&VEML3328_Data);
}

//Set Digital Gain (Bit 13:14 Reg 0x00)
void VEML3328_Set_DgGain(Byte DgGain_Bit)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]);
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]&~(VEML3328_DgGainx1|VEML3328_DgGainx2|VEML3328_DgGainx4))|DgGain_Bit;
	WriteI2C_Bus(&VEML3328_Data);
}

//Set Analog Gain (Bit 11:10 Reg 0x00)
void VEML3328_Set_Gain(Byte Gain_Bit)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]);
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]&~(VEML3328_Gainx1_2|VEML3328_Gainx1|VEML3328_Gainx2|VEML3328_Gainx4))|Gain_Bit;
	WriteI2C_Bus(&VEML3328_Data);
}

//Set Sensitivity of the sensor high or 1/3 (Bit 6 Reg 0x00)
void VEML3328_Set_Sense(Byte Sense_Bit)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]&~(VEML3328_Sense))|Sense_Bit;
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]);
	WriteI2C_Bus(&VEML3328_Data);
}

//Set Integration Time of the sensor (Bit 5:4 Reg 0x00). This is time sensor will take for one measurement
void VEML3328_Set_IT(Byte IT_Time)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]&~(VEML3328_IT_50ms|VEML3328_IT_100ms|VEML3328_IT_200ms|VEML3328_IT_400ms))|IT_Time;
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]);
	WriteI2C_Bus(&VEML3328_Data);
}

//Set the Mode of the sensor(AF Mode / Auto Mode) (Bit 3 Reg 0x00)
void VEML3328_Set_AF(Byte AF_Bit)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0]&~(VEML3328_AF_Force|VEML3328_Auto))|AF_Bit;
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]);
	WriteI2C_Bus(&VEML3328_Data);
}

//Set trigger to start a measurement for AF Mode (Bit 2 Reg 0x00)
void VEML3328_Set_Trig()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	VEML3328_Data.WData[0] =  (VEML3328_Data.WData[0])|VEML3328_TRIG;
	VEML3328_Data.WData[1] = (VEML3328_Data.RData[1]);
	WriteI2C_Bus(&VEML3328_Data);
}

//Universal function to write data to the sensor
void VEML3328_Write_Reg(Byte RegAdress, Byte LowByte, Byte HighByte)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = RegAdress;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	VEML3328_Data.WData[0] = LowByte;
	VEML3328_Data.WData[1] = HighByte;
	WriteI2C_Bus(&VEML3328_Data);
}

//Universal function to read data from the sensor
Word  VEML3328_Read_Reg(Byte Cmd)
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = Cmd;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//Read raw data from the clear channel
Word  VEML3328_Get_Clear_Data()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Clear_Data;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//Read raw data from the red channel
Word  VEML3328_Get_Red_Data()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Red_Data;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//Read raw data from green channel
Word  VEML3328_Get_Green_Data()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Green_Data;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//Read raw data from blue channel
Word  VEML3328_Get_Blue_Data()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Blue_Data;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//Read raw data from IR channel
Word  VEML3328_Get_IR_Data()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_IR_Data;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	ReadI2C_Bus(&VEML3328_Data);
	return (VEML3328_Data.RData[1]<<8|VEML3328_Data.RData[0]);
}

//****************************************************************************************************
//***************************************Application API**********************************************

// Calculate the sensitivity (in lux/count) of the sensor from the setup
float VEML3328_Cal_Sensitivity(Byte Sens, Byte IT, Byte Gain, Byte DG)
{
    float Sensitivity;
    // For low sensitivity
    if(Sens == VEML3328_Sense) 
    {
        if (IT == VEML3328_IT_400ms) 
        {
            if (Gain == VEML3328_Gainx4) Sensitivity = 0.036;
            if (Gain == VEML3328_Gainx2) Sensitivity = 0.072;
            if (Gain == VEML3328_Gainx1) Sensitivity = 0.144;
            if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.288;
        }
        if (IT == VEML3328_IT_200ms) 
        {
            if (Gain == VEML3328_Gainx4) Sensitivity = 0.072;
            if (Gain == VEML3328_Gainx2) Sensitivity = 0.144;
            if (Gain == VEML3328_Gainx1) Sensitivity = 0.288;
            if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.576;
        }
        if (IT == VEML3328_IT_100ms) 
        {
            if (Gain == VEML3328_Gainx4) Sensitivity = 0.144;
            if (Gain == VEML3328_Gainx2) Sensitivity = 0.288;
            if (Gain == VEML3328_Gainx1) Sensitivity = 0.576;
            if (Gain == VEML3328_Gainx1_2) Sensitivity = 1.152;
        }
        if (IT == VEML3328_IT_50ms) 
        {
            if (Gain == VEML3328_Gainx4) Sensitivity = 0.288;
            if (Gain == VEML3328_Gainx2) Sensitivity = 0.576;
            if (Gain == VEML3328_Gainx1) Sensitivity = 1.152;
            if (Gain == VEML3328_Gainx1_2) Sensitivity = 2.304;
        }
    }
    // For high sensitivity
    if(Sens == VEML3328_High_Sense) 
    {
        if(DG == VEML3328_DgGainx1)
        {
            if (IT == VEML3328_IT_400ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.096;
            }
            if (IT == VEML3328_IT_200ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.192;
            }
            if (IT == VEML3328_IT_100ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.192;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.384;
            }
            if (IT == VEML3328_IT_50ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.192;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.384;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.768;
            }
        }
        if(DG == VEML3328_DgGainx2)
        {
            if (IT == VEML3328_IT_400ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.006;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.048;
            }
            if (IT == VEML3328_IT_200ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.096;
            }
            if (IT == VEML3328_IT_100ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.192;
            }
            if (IT == VEML3328_IT_50ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.192;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.384;
            }
        }
        if(DG == VEML3328_DgGainx4)
        {
            if (IT == VEML3328_IT_400ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.003;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.006;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.024;
            }
            if (IT == VEML3328_IT_200ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.006;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.048;
            }
            if (IT == VEML3328_IT_100ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.012;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.096;
            }
            if (IT == VEML3328_IT_50ms) 
            {
                if (Gain == VEML3328_Gainx4) Sensitivity = 0.024;
                if (Gain == VEML3328_Gainx2) Sensitivity = 0.048;
                if (Gain == VEML3328_Gainx1) Sensitivity = 0.096;
                if (Gain == VEML3328_Gainx1_2) Sensitivity = 0.192;
            }
        }
    }
    return(Sensitivity);
}

// Calculate the Als (Lux)
float VEML3328_Cal_Lux(float Sensitivity, float Count)
{
    float Lux;
    Lux = Sensitivity*Count;
    return(Lux);
}

// Calculate the CCT using the emprical approach
float VEML3328_Cal_CCT(float Red_Count, float Green_Count, float Blue_Count)
{
    float CCT;
    float CCTi;
    if (Blue_Count < 1) CCTi = Red_Count + Blue_Count;
    if (Blue_Count >= 1)  CCTi = ((float)Red_Count + (float)Green_Count)/(float)Blue_Count;
    CCT = 11179*(pow(CCTi,-0.805));
    return(CCT);
}

//Reset the Sensor to the default value
void Reset_Sensor()
{
	struct TransferData VEML3328_Data;
	VEML3328_Data.Slave_Adress = VEML3328_SlaveAddress;
	VEML3328_Data.RegisterAdress = VEML3328_Config;
	VEML3328_Data.Select_I2C_Bus = I2C_Bus;
	VEML3328_Data.WData[0] = 0x00;
	VEML3328_Data.WData[1] = 0x00;
	WriteI2C_Bus(&VEML3328_Data);
}

//Print the Register Value (Only supported for PSoc Cypress and Teensy35)
void Print_Sensor(char mode, Byte DG, Byte Gain, Byte IT, Byte Sense)
{
    #ifdef Cypress
        
        //Set Buffer Size for COM Port
        #define TRANSMIT_BUFFER_SIZE  128
        char   TransmitBuffer[TRANSMIT_BUFFER_SIZE];
        char   TransmitBuffer2[TRANSMIT_BUFFER_SIZE];
        
        //Declare Variables
        Word value, Red_Count, Green_Count, Blue_Count;
		float Red_Lux, Green_Lux, Blue_Lux, Sensitivity, CCT;
       
        //Set Trigger for AF Mode
        if(mode == 'A')
        {
            // 1.) Reinitialize
            //Switch the colour sensor on
            VEML3328_Set_SD(VEML3328_SD_ON0);
            //0x00
            //Set Digital Gain 
            VEML3328_Set_DgGain(DG);
            //Set Analog Gain
            VEML3328_Set_Gain(Gain);
            //Set Sensitivity of the sensor high or 1/3
            VEML3328_Set_Sense(Sense);
            //Set integration time of the sensor. This is time sensor will take for one measurement
            VEML3328_Set_IT(IT);
            
            // 2.) Set trigger to start a measurement
            VEML3328_Set_Trig();
            //Delay needs to be changed depending on the IT
            if (IT == VEML3328_IT_50ms)CyDelay(50);
            if (IT == VEML3328_IT_100ms)CyDelay(100);
            if (IT == VEML3328_IT_200ms)CyDelay(200);
            if (IT == VEML3328_IT_400ms)CyDelay(400);
        }
        
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer2,"*************************************************** \r\n");
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
        
        //Print Register 0x00
        value = VEML3328_Read_Reg(VEML3328_Config);
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>Reg 0x00 : 0x%x \r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Get the Count from the Demo Board
		Red_Count = VEML3328_Get_Red_Data();
		Green_Count = VEML3328_Get_Green_Data();
		Blue_Count = VEML3328_Get_Blue_Data();

		//Determine Sensitivity from Settings
		Sensitivity = VEML3328_Cal_Sensitivity(Sense,IT,Gain,DG);

		//Calculate the Lux from the Sensitivity and the Count
		Red_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Red_Count));
		Green_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Green_Count));
		Blue_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Blue_Count));
		CCT = VEML3328_Cal_CCT((float)Red_Count,(float)Green_Count, (float)Blue_Count);
        
        //Print Sensitivity
        if(CDC_CDCIsReady() != 0u)
        {   
            ftoa(Sensitivity,TransmitBuffer, 4); 
            sprintf(TransmitBuffer2,">>>>>>>Sensitivity is: %s lx/count\r\n",TransmitBuffer);
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
        
        //Print Clear Data
        value = VEML3328_Get_Clear_Data();
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>Clear Data : 0d%d Counts\r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Print Red Data
        value = VEML3328_Get_Red_Data();
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>Red Data : 0d%d Counts\r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Print Red Lux
        if(CDC_CDCIsReady() != 0u)
        {   
            ftoa(Red_Lux,TransmitBuffer, 4); 
            sprintf(TransmitBuffer2,">>>>>>>Red Lux is: %s lx\r\n",TransmitBuffer);
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
        
        //Print Green Data
        value = VEML3328_Get_Green_Data();
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>Green Data : 0d%d Counts\r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Print Green Lux
        if(CDC_CDCIsReady() != 0u)
        {   
            ftoa(Green_Lux,TransmitBuffer, 4); 
            sprintf(TransmitBuffer2,">>>>>>>Green_Lux is: %s lx\r\n",TransmitBuffer);
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
        
        //Print Blue Data
		value = VEML3328_Get_Blue_Data();
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>Blue Data : 0d%d Counts\r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Print Blue Lux
        if(CDC_CDCIsReady() != 0u)
        {   
            ftoa(Blue_Lux,TransmitBuffer, 4); 
            sprintf(TransmitBuffer2,">>>>>>>Blue_Lux is: %s lx\r\n",TransmitBuffer);
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
		
        //Print Blue Data
		value = VEML3328_Get_IR_Data();
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer,">>>>>>>IR Data : 0d%d Counts\r\n",value);
            CDC_PutString(TransmitBuffer);
        }
        CyDelay(10);
        
        //Print CCT
        if(CDC_CDCIsReady() != 0u)
        {   
            ftoa(CCT,TransmitBuffer, 4); 
            sprintf(TransmitBuffer2,">>>>>>>CCT is: %s K\r\n",TransmitBuffer);
            CDC_PutString(TransmitBuffer2);
        }
        CyDelay(10);
        
        if(CDC_CDCIsReady() != 0u)
        {   
            sprintf(TransmitBuffer2,"*************************************************** \r\n");
            CDC_PutString(TransmitBuffer2);
        }

        CyDelay(1000);
    #endif


    #ifdef Teensy35
        
        Word value, Red_Count, Green_Count, Blue_Count;
		float Red_Lux, Green_Lux, Blue_Lux, Sensitivity, CCT;
		
		Serial.println("***************************************************");
        delay(50);
        
        value = VEML3328_Read_Reg(VEML3328_Config);
        Serial.print("Reg 0x00 Val : 0x");
        Serial.println(value,HEX);
        delay(10);
        
        //Set Trigger for AF Mode
        if(mode == 'A')
        {
            // 1.) Reinitialize
            //Switch the colour sensor on
            VEML3328_Set_SD(VEML3328_SD_ON0);
            //0x00
            //Set Digital Gain 
            VEML3328_Set_DgGain(DG);
            //Set Analog Gain
            VEML3328_Set_Gain(Gain);
            //Set Sensitivity of the sensor high or 1/3
            VEML3328_Set_Sense(Sense);
            //Set integration time of the sensor. This is time sensor will take for one measurement
            VEML3328_Set_IT(IT);
            
            // 2.) Set trigger to start a measurement
            VEML3328_Set_Trig();
            //Delay needs to be changed depending on the IT
            if (IT == VEML3328_IT_50ms)delay(50);
            if (IT == VEML3328_IT_100ms)delay(100);
            if (IT == VEML3328_IT_200ms)delay(200);
            if (IT == VEML3328_IT_400ms)delay(400);
        }
		
		
		// Get the Count from the Demo Board
		Red_Count = VEML3328_Get_Red_Data();
		Green_Count = VEML3328_Get_Green_Data();
		Blue_Count = VEML3328_Get_Blue_Data();

		// Determine Sensitivity from Settings
		Sensitivity = VEML3328_Cal_Sensitivity(Sense,IT,Gain,DG);

		// Calculate the Lux from the Sensitivity and the Count
		Red_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Red_Count));
		Green_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Green_Count));
		Blue_Lux = VEML3328_Cal_Lux (Sensitivity,(float)(Blue_Count));
		CCT = VEML3328_Cal_CCT((float)Red_Count,(float)Green_Count, (float)Blue_Count);
		
		//Print Sensitivity
		Serial.print("Sensitivity :");
		Serial.print(Sensitivity,5);
		Serial.println(" lx/counts");
		
		Serial.println("***************************************************");
		
		//Print Clear Data
        value = VEML3328_Get_Clear_Data();
        Serial.print("Clear Data : 0d");
        Serial.print(value,DEC);
		Serial.println(" Counts");
		delay(10);
		
		//Print Red Data
        Serial.print("Red Data : 0d");
        Serial.print(Red_Count,DEC);
		Serial.println(" Counts");
		delay(10);
		
		//Print Red Lux
        Serial.print("Red Lux : ");
        Serial.print(Red_Lux,5);
		Serial.println(" lx");
		delay(10);
		
		//Print Green Data
        Serial.print("Green Data : 0d");
        Serial.print(Green_Count,DEC);
		Serial.println(" Counts");
		delay(10);
		
		//Print Green Lux
		Serial.print("Green Lux : ");
        Serial.print(Green_Lux,5);
		Serial.println(" lx");
		delay(10);
		
		//Print Blue Data
        Serial.print("Blue Data : 0d");
        Serial.print(Blue_Count,DEC);
		Serial.println(" Counts");
		delay(10);
		
		//Print Blue Lux
		Serial.print("Blue Lux : ");
        Serial.print(Blue_Lux,5);
		Serial.println(" lx");
		delay(10);
		
		//Print CCT
		Serial.print("CCT : ");
        Serial.print(CCT,5);
		Serial.println(" K");
		delay(10);
		
		//Print IR Data
		value = VEML3328_Get_IR_Data();
        Serial.print("IR Data : 0d");
        Serial.print(value,DEC);
		Serial.println(" Counts");
        delay(10);
		
		Serial.println("***************************************************");
		
		delay(500);
            
    #endif
}

// Reverses a string 'str' of length 'len' 
void reverse(char* str, int len) 
{ 
    int i = 0, j = len - 1, temp; 
    while (i < j) { 
        temp = str[i]; 
        str[i] = str[j]; 
        str[j] = temp; 
        i++; 
        j--; 
    } 
} 
  
// Converts a given integer x to string str[].  
// d is the number of digits required in the output.  
// If d is more than the number of digits in x,  
// then 0s are added at the beginning. 
int intToStr(int x, char str[], int d) 
{ 
    int i = 0; 
    while (x) { 
        str[i++] = (x % 10) + '0'; 
        x = x / 10; 
    } 
  
    // If number of digits required is more, then 
    // add 0s at the beginning 
    while (i < d) 
        str[i++] = '0'; 
  
    reverse(str, i); 
    str[i] = '\0'; 
    return i; 
} 
// Converts a floating-point/double number to a string. 
void ftoa(float n, char* res, int afterpoint) 
{ 
    // Extract integer part 
    int ipart = (int)n; 
  
    // Extract floating part 
    float fpart = n - (float)ipart; 
  
    // convert integer part to string 
    int i = intToStr(ipart, res, 0); 
  
    // check for display option after point 
    if (afterpoint != 0) { 
        res[i] = '.'; // add dot 
  
        // Get the value of fraction part upto given no. 
        // of points after dot. The third parameter  
        // is needed to handle cases like 233.007 
        fpart = fpart* pow(10, afterpoint); 
  
        intToStr((int)fpart, res + i + 1, afterpoint); 
    }
}
