/*
 * I2C_Functions.cpp
 *
 * Created: 17 July 2020
 * Modified: 17 July 2020
 * Author: HWanyusof
 */ 
 
#include "I2C_Functions.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef STM

extern I2C_HandleTypeDef hi2c1;

uint8_t WriteI2C_Bus(struct TransferData *Data)
{
	int Error = 0;
	uint8_t WData[3]={Data->RegisterAdress, Data->WData[0], Data->WData[1]};
	Error = HAL_I2C_Master_Transmit(&hi2c1, (Data->Slave_Adress)<<1, WData, 3, 100);
	if (Error !=HAL_OK)
	{
		return -1;
	}
	else
	{
		return HAL_OK;
	}
}

int ReadI2C_Bus (struct TransferData *Data)
{
	int Error= 0;
	Error = HAL_I2C_Mem_Read(&hi2c1, (Data->Slave_Adress)<<1, Data->RegisterAdress, 1,Data->RData,2,100);
	if (Error !=HAL_OK)
	{
		return -1;
	}
	else
	{
		return HAL_OK;
	}
}

int GetGestureStream (struct GestureTransferData *Data)
{
	int Error= 0;
	//  Error = HAL_I2C_Mem_Read(&hi2c1, (Data->Slave_Adress)<<1, Data->RegisterAdress, 1,Data->RData,6,100);
	Error = HAL_I2C_Master_Receive(&hi2c1,(Data->Slave_Adress)<<1,Data->RData,6,100);
	if (Error !=HAL_OK)
	{
		return -1;
	}
	else
	{
		return HAL_OK;
	}
}
#endif



//Atmel specific i2c api call
#ifdef Atmel

#include "asf.h"

 uint8_t WriteI2_Bus(struct TransferData *Data) 
{ 
	twi_package_t packet_write = {
		.addr[0]         = Data->RegisterAdress,      // TWI slave memory address data
		.addr_length  = sizeof (uint8_t),    // TWI slave memory address data size
		.chip         = Data->Slave_Adress,      // TWI slave bus address
		.buffer       = (void *)Data->WData, // transfer data source buffer
		.length       = sizeof(Data->WData)  // transfer data size (bytes)
	};
	while (twi_master_write(TWI0, &packet_write) != TWI_SUCCESS);

    return 0;
}

int ReadI2C_Bus (struct TransferData *Data)
{
	twi_package_t packet_read = {
		.addr[0]      = Data->RegisterAdress,      // TWI slave memory address data
		.addr_length  = sizeof (uint8_t),    // TWI slave memory address data size
		.chip         = Data->Slave_Adress,      // TWI slave bus address
		.buffer       = Data->RData,        // transfer data destination buffer
		.length       = Data->length                    // transfer data size (bytes)
	};

	if(twi_master_read(TWI0, &packet_read) == TWI_SUCCESS)
	{   
		*RData= Data;
	}
	else 
	{
		Error = -1;
	}
	return 0;
}
#endif

//cypress specific i2c api call
# ifdef Cypress
#include "project.h"
    
uint8_t WriteI2C_Bus(struct TransferData *Data) 
{
    int i=0;
    int Error =0;
  
    while (I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER){}
    I2C_1_MasterSendStart(Data->Slave_Adress,I2C_1_WRITE_XFER_MODE);
    I2C_1_MasterWriteByte(Data->RegisterAdress);
    for(i=0;i<2;i++)
    {
        Error = I2C_1_MasterWriteByte(Data->WData[i]);
        if(Error!=I2C_1_MSTR_NO_ERROR)
        {
            return -1;
        }
    }
    I2C_1_MasterSendStop(); 
    while(I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER ){}
    I2C_1_MasterClearWriteBuf();
    return 0; 
    return -1;
 }

    
uint8_t ReadI2C_Bus(struct TransferData *Data)
{
    while (I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER){}
    I2C_1_MasterSendStart(Data->Slave_Adress,I2C_1_WRITE_XFER_MODE);
    I2C_1_MasterWriteByte(Data->RegisterAdress);
    I2C_1_MasterSendRestart(Data->Slave_Adress,I2C_1_READ_XFER_MODE);
    Data->RData[0]  = I2C_1_MasterReadByte(I2C_1_ACK_DATA) ;
    Data->RData[1]  = (I2C_1_MasterReadByte(I2C_1_NAK_DATA));

    I2C_1_MasterSendStop();
            
    while(I2C_1_MasterStatus()!=I2C_1_MODE_COMPLETE_XFER ){}
    
    I2C_1_MasterClearReadBuf();
    
    return -2;
}

#endif


#ifdef Teensy35
uint8_t WriteI2C_Bus(struct TransferData *Data)
{
    switch (Data->Select_I2C_Bus)
    {
    case 1:
		Wire.begin();
		Wire.beginTransmission(Data->Slave_Adress);
		Wire.write(Data->RegisterAdress);
		Wire.write(Data->WData[0]);
		Wire.write(Data->WData[1]);
		Wire.endTransmission();
		break;
    case 2:
		Wire1.begin();
		Wire1.beginTransmission(Data->Slave_Adress);
		Wire1.write(Data->RegisterAdress);
		Wire1.write(Data->WData[0]);
		Wire1.write(Data->WData[1]);
		Wire1.endTransmission();
        break;
    default:
		Wire.begin();
		Wire.beginTransmission(Data->Slave_Adress);
		Wire.write(Data->RegisterAdress);
		Wire.write(Data->WData[0]);
		Wire.write(Data->WData[1]);
		Wire.endTransmission();
		break;
    }
	return 0;
}

uint8_t ReadI2C_Bus(struct TransferData *Data)
{
    switch (Data->Select_I2C_Bus)
    {
    case 1:
		Wire.begin();
		Wire.beginTransmission(Data->Slave_Adress);
		Wire.write(Data->RegisterAdress);
		Wire.endTransmission(false);
		Wire.requestFrom(Data->Slave_Adress, 2);
		Data->RData[0] = Wire.read();
		Data->RData[1] = Wire.read();
		break;
    case 2:
		Wire1.begin();
		Wire1.beginTransmission(Data->Slave_Adress);
		Wire1.write(Data->RegisterAdress);
		Wire1.endTransmission(false);
		Wire1.requestFrom(Data->Slave_Adress, 2);
		Data->RData[0] = Wire1.read();
		Data->RData[1] = Wire1.read();
		break;
    default:
		Wire.begin();
		Wire.beginTransmission(Data->Slave_Adress);
		Wire.write(Data->RegisterAdress);
		Wire.endTransmission(false);
		Wire.requestFrom(Data->Slave_Adress, 2);
		Data->RData[0] = Wire.read();
		Data->RData[1] = Wire.read();
		break;
	}
	return 0;
}
#endif 