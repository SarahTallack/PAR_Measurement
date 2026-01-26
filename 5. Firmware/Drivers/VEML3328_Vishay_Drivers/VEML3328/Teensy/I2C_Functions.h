/*
 * I2C_Functions.h
 *
 * Created: 17 July 2020
 * Modified: 17 July 2020
 * Author: HWanyusof
 */ 
 
#pragma once 

#include <stdio.h>
#include <stdlib.h>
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

struct TransferData
{
	uint8_t RegisterAdress;
	uint8_t WData[2];
	uint8_t RData[2];
	uint8_t length;
	uint8_t Slave_Adress;
    uint8_t Select_I2C_Bus;
};

uint8_t ReadI2C_Bus(struct TransferData *Data);
uint8_t WriteI2C_Bus(struct TransferData *Data);