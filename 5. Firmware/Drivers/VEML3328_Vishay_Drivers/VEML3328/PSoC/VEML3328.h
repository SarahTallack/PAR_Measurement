/*
 * VEML3328.h
 *
 * Created: 17 July 2020
 * Modified: 17 July 2020
 * Author: HWanyusof
 */ 

#define VEML3328_SlaveAddress	0x10

//Register Overview
#define VEML3328_Config			0x00
#define VEML3328_Clear_Data		0x04
#define VEML3328_Red_Data		0x05
#define VEML3328_Green_Data		0x06
#define VEML3328_Blue_Data		0x07
#define VEML3328_IR_Data		0x08

//Low Byte Setting Register
#define VEML3328_Sense			0x01<<6
#define VEML3328_High_Sense		0x00<<6
#define VEML3328_IT_50ms		0x00<<4
#define VEML3328_IT_100ms		0x01<<4
#define VEML3328_IT_200ms		0x02<<4
#define VEML3328_IT_400ms		0x03<<4
#define VEML3328_Auto			0x00<<3
#define VEML3328_AF_Force		0x01<<3
#define VEML3328_TRIG			0x01<<2
#define VEML3328_SD_ON0			0x00<<0
#define VEML3328_SD_OFF0		0x01<<0
#define VEML3328_SD_ON1			0x00<<7
#define VEML3328_SD_OFF1		0x01<<7

//High Byte Setting Register
#define VEML3328_SD_ALS_Only	0x01<<6
#define VEML3328_SD_ALS_OFF		0x00<<6
#define VEML3328_DgGainx1		0x00<<4
#define VEML3328_DgGainx2		0x01<<4
#define VEML3328_DgGainx4		0x02<<4
#define VEML3328_Gainx1_2		0x03<<2
#define VEML3328_Gainx1			0x00<<2
#define VEML3328_Gainx2			0x01<<2
#define VEML3328_Gainx4			0x02<<2

#define VEML3328_Mask		~(VEML3328_SD_OFF)
