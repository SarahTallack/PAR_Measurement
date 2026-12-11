/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdlib.h"
#include "string.h"
#include "stdio.h"
#include "math.h"

#include "SH1106.h"
#include "fonts.h"

#include "WS2812.h"

#include "TCA9548A.h"

#include "INA226.h"

#include "AS7341.h"
#include "AS7343.h"
#include "VEML3328.h"

#include "VEML6040.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RX_BUFFER_SIZE 50

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE
{
  HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
  return ch;
}
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t AS7341_ATIME_options[] = {5, 11, 29, 59, 59, 119, 149, 74, 149, 19};
uint16_t AS7341_ASTEP_options[] = {599, 299, 599, 299, 599, 299, 1199, 2399, 2399, 17999};

uint8_t veml3328_int_time[] = {0x00, 0x01, 0x02, 0x03};
volatile uint8_t start_flag = 0;
/* Variables for HAL_UART_RxCpltCallback */
uint8_t received_byte;
uint8_t rx_buffer[RX_BUFFER_SIZE];
uint16_t rx_index = 0; 
int r, g, b, brightness, mode, pos;
int AS7341_gain;
int AS7343_gain;
int VEML_Gain;
int VEML_DGain;

/* TCA9548A handle */
TCA9548A_Handle_t tca9548a;
INA226_Handle_t ina226;

float bus_v, shunt_v, current, power;

HAL_StatusTypeDef status;


AS7341_Config_t AS7341_config = {
  .mode = eSpm,
  .gain = AS7341_CFG1_AGAIN_1X,
  .integration_time = 239,  // ~400ms with ASTEP=599
  .integration_steps = 599,
  .smux_config = 0,
  .interrupt_enable = 0
};
AS7341_SpectralData_t AS7341_spectral_data;  

AS7343_Config_t AS7343_config = {
  .integration_time_selector = 239,
  .integration_step_size = 999,
  .analog_gain = AS7343_GAIN_1X,
  .auto_smux_mode = AS7343_SMUX_MODE_18CH,
  .flicker_detection_enable = false,
  .wait_time = 0,
  .interrupt_enable = false,
  .low_power_mode = true,
  .fifo_enable = false,
  .auto_zero_frequency = 255
};
AS7343_SpectralData_t AS7343_spectral_data;

VEML3328_Handle_t veml3328;
VEML3328_Config_t veml3328_config = {
  .integration_time = VEML3328_IT_400MS,
  .digital_gain = VEML3328_DG_1X,
  .gain = VEML3328_GAIN_1X,
  .sensitivity = VEML3328_SENS_HIGH,
  .mode = VEML3328_MODE_AUTO,
  .power_mode = VEML3328_POWER_ON     
};
VEML3328_Data_t VEML3328_data;

rgb_t VEML_data;
/* USER CODE END PV */
void Example_ChannelScanning(void);

void scan_i2c_bus(I2C_HandleTypeDef *hi2c);

void VEML6040_Read_RGBW(uint16_t *rgbw_data);
void VEML6040_Start();
/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM2_Init();
  MX_I2C2_Init();
  MX_USART2_UART_Init();
  MX_I2C3_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  HAL_UART_Receive_IT(&huart2, &received_byte, 1);
  // RGB(0,255,0,10,0,0);

  SH1106_Init (); // initialise the display 
  SH1106_GotoXY (12,10); // goto 10, 10 
  SH1106_Puts ("TESTING", &Font_11x18, 1);
  SH1106_GotoXY (12, 30); 
  SH1106_Puts ("RIG ^_^", &Font_11x18, 1); 
  SH1106_UpdateScreen(); // update screen

  // scan_i2c_bus(&hi2c2);
  // TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_100);

  // Example_ChannelScanning();

  // TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_011);
  // Example_ChannelScanning();
  TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_000);
  // Example_ChannelScanning();
  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_7);

  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }


  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_1);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }

  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_2);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }

  // TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_011);


  // TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_000);

  // Example_ChannelScanning();

  // TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_100);
  // Example_ChannelScanning();

  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }


  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_1);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }

  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_2);
  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }

  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  status = AS7341_ConfigureDevice(&AS7341_config);
  AS7341_gain = pow(2, AS7341_config.gain-1);
  if (status != HAL_OK) {
      printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  }



  // status = AS7341_ConfigureDevice(&AS7341_config);
  // AS7341_gain = pow(2, AS7341_config.gain-1);
  // if (status != HAL_OK) {
  //     printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  // }
  // else{
  //   printf("AS7341 configured\r\n");
  // }

  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_1);
  // status = AS7341_ConfigureDevice(&AS7341_config);
  // AS7341_gain = pow(2, AS7341_config.gain-1);
  // if (status != HAL_OK) {
  //     printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  // }
  
  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_2);
  // status = AS7341_ConfigureDevice(&AS7341_config);
  // AS7341_gain = pow(2, AS7341_config.gain-1);
  // if (status != HAL_OK) {
  //     printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  // }
  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  
  // don't think this is used but don't want to delete
  // VEML6040_SetConfiguration(&hi2c1, VEML6040_IT_320MS | VEML6040_AF_AUTO | VEML6040_SD_ENABLE);
	  

  // status = AS7341_ConfigureDevice(&AS7341_config);
  // AS7341_gain = pow(2, AS7341_config.gain-1);
  // if (status != HAL_OK) {
  //     printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  // }
  // else {
  //   printf("AS7341 Configured :)");
  // }
  


  // if (AS7343_Init() != HAL_OK) Error_Handler();
  // AS7343_gain = pow(2, AS7343_config.analog_gain-1);
  // if (AS7343_Configure(&AS7343_config) != HAL_OK) Error_Handler();



  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  // }
  // if (VEML3328_Configure(&veml3328, &veml3328_config) != HAL_OK){
  //   printf("Error: Could not configure VEML3328\r\n");
  // }
  // VEML_Gain = pow(2, veml3328.config.gain);
  // VEML_DGain = pow(2, veml3328.config.digital_gain);


  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  // TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  // Initialize INA226 with 0.1Ω shunt resistor
  // if (INA226_Init(&ina226, &hi2c1, INA226_I2C_ADDR_DEFAULT, 75.0f) == INA226_OK) {
  //   // Calibrate for 1A maximum current
  //   INA226_Calibrate(&ina226, 0.002f);
  // }
  // printf("configured\r\n");
  

  /* USER CODE END 2 */
  
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    // if (INA226_ReadAll(&ina226, &bus_v, &shunt_v, &current, &power) == INA226_OK) {
    // // Use the measurements
    // printf("Bus: %.3fV, Current: %.3fmA, Power: %.3fmW\n", bus_v, current*1000, power*1000);
    // }
    // INA226_DebugRegisters(&ina226);

    // VEML_data = VEML_GetData(&hi2c1);
		// printf("%d,%d,%d,%d,%ld\r\n", VEML_data.r, VEML_data.g, VEML_data.b, VEML_data.w, VEML6040_IT_320MS);
    // Example_ChannelScanning();
    // AS7341_ReadAllChannels(&AS7341_spectral_data);
    // printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n", 
    //         AS7341_spectral_data.f1, 
    //         AS7341_spectral_data.f2, 
    //         AS7341_spectral_data.f3, 
    //         AS7341_spectral_data.f4, 
    //         AS7341_spectral_data.f5,
    //         AS7341_spectral_data.f6, 
    //         AS7341_spectral_data.f7, 
    //         AS7341_spectral_data.f8, 
    //         AS7341_spectral_data.clear, 
    //         AS7341_spectral_data.nir,
    //         AS7341_config.integration_time,
    //         AS7341_config.integration_steps,
    //         AS7341_gain);

    while (start_flag == 1){
      for (int j = 0; j <= 9 && start_flag == 1; j++){
        AS7341_config.integration_time = AS7341_ATIME_options[j];
        AS7341_config.integration_steps = AS7341_ASTEP_options[j];
        AS7341_ConfigureDevice(&AS7341_config);
        for (int i = 0; i < 5 && start_flag == 1; i++){
          AS7341_ReadAllChannels(&AS7341_spectral_data);
          printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n", 
                  AS7341_spectral_data.f1, 
                  AS7341_spectral_data.f2, 
                  AS7341_spectral_data.f3, 
                  AS7341_spectral_data.f4, 
                  AS7341_spectral_data.f5,
                  AS7341_spectral_data.f6, 
                  AS7341_spectral_data.f7, 
                  AS7341_spectral_data.f8, 
                  AS7341_spectral_data.clear, 
                  AS7341_spectral_data.nir,
                  AS7341_config.integration_time,
                  AS7341_config.integration_steps,
                  AS7341_gain,
                  tca9548a.channel_state);
        }
      }
      start_flag = 0;
    }    
    
    
    // AS7343_StartMeasurement();
    // if (AS7343_WaitForData(1000)!= HAL_OK){
    //   // printf("No data from sensor\r\n");
    // } //Error_Handler();
    // if (AS7343_ReadSpectralData(&AS7343_spectral_data) != HAL_OK){
    //   printf("Could not read data\r\n");
    // } //Error_Handler();
    // AS7343_StopMeasurement();

    // printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n\r",
    //         AS7343_spectral_data.f1,
    //         AS7343_spectral_data.f2,
    //         AS7343_spectral_data.fz,
    //         AS7343_spectral_data.f3,
    //         AS7343_spectral_data.f4,
    //         AS7343_spectral_data.fy,
    //         AS7343_spectral_data.f5,
    //         AS7343_spectral_data.fxl,
    //         AS7343_spectral_data.f6,
    //         AS7343_spectral_data.f7,
    //         AS7343_spectral_data.f8,
    //         AS7343_spectral_data.clear_channel,
    //         AS7343_spectral_data.nir,
    //         AS7343_config.integration_time_selector,
    //         AS7343_config.integration_step_size,
    //         AS7343_gain);

    while (start_flag == 1){
      for (int j = 0; j <= 3 && start_flag == 1; j++){
        veml3328_config.integration_time = veml3328_int_time[j];
        VEML3328_Configure(&veml3328, &veml3328_config);
        HAL_Delay(1000);
        for (int i = 0; i < 10 && start_flag == 1; i++){
          if (VEML3328_ReadAllChannels(&veml3328, &VEML3328_data) == HAL_OK) 
          {
            printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n", 
              VEML3328_data.red, 
              VEML3328_data.green, 
              VEML3328_data.blue, 
              VEML3328_data.clear,
              VEML3328_data.ir,
              veml3328.config.integration_time,
              VEML_Gain,
              VEML_DGain,
              tca9548a.channel_state);
              HAL_Delay(100);
          }
        }
      }
      start_flag = 0;
    } 
    // if (VEML3328_ReadAllChannels(&veml3328, &VEML3328_data) == HAL_OK) 
    //   {
    //     printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n", 
    //       VEML3328_data.red, 
    //       VEML3328_data.green, 
    //       VEML3328_data.blue, 
    //       VEML3328_data.clear,
    //       VEML3328_data.ir,
    //       veml3328.config.integration_time,
    //       VEML_Gain,
    //       VEML_DGain,
    //       tca9548a.channel_state);
    //       HAL_Delay(100);
    //   }

    HAL_Delay(100);
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)  // Check if the interrupt is for USART2
    {
      // Store the received byte in the buffer
      rx_buffer[rx_index++] = received_byte;

      // Check for end of message (newline) or buffer overflow
      if (received_byte == '\n' || rx_index >= RX_BUFFER_SIZE)
      {
          // Make sure the buffer is a valid C string (needed if it filled up)
          rx_buffer[rx_index < RX_BUFFER_SIZE ? rx_index : RX_BUFFER_SIZE - 1] = '\0';

          printf("\n\r");

          if (strncmp((char *)rx_buffer, "START", 5) == 0)
          {
              // START command received
              start_flag = 1;
          }
          else if (strncmp((char *)rx_buffer, "STOP", 4) == 0)
          {
              // STOP command received
              start_flag = 0;
          }
          else if (strncmp((char *)rx_buffer, "CH", 2) == 0)
          {
              // Channel selection command
              switch (rx_buffer[2])
              {
                case '0':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
                  break;

                case '1':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_1);
                  break;

                case '2':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_2);
                  break;

                case '3':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_3);
                  break;

                case '4':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_4);
                  break;

                case '5':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_5);
                  break;

                case '6':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_6);
                  break;

                case '7':
                  TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_7);
                  break;
              }
            
          }
          else
          {
              // Normal RGB command
              sscanf((char *)rx_buffer, "%d,%d,%d,%d,%d,%d", &r, &g, &b, &brightness, &mode, &pos);
              RGB(r, g, b, brightness, mode, pos);
          }

          // Reset the buffer index for the next message
          rx_index = 0;
          memset(rx_buffer, 0, RX_BUFFER_SIZE);
      }

      // Re-enable UART to receive the next byte
      HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
      HAL_UART_Receive_IT(&huart2, &received_byte, 1);
    }
}

void scan_i2c_bus(I2C_HandleTypeDef *hi2c) {
    HAL_StatusTypeDef result;
    uint8_t i;

    printf("Scanning I2C bus...\r\n");

    for (i = 1; i < 128; i++) {
        /*
         * HAL_I2C_IsDeviceReady returns HAL_OK if a device acknowledges on the address.
         * The address must be shifted left by 1 (7-bit address format).
         */
        result = HAL_I2C_IsDeviceReady(hi2c, (i << 1), 3, 5);
        if (result == HAL_OK) {
            printf("Device found at 0x%02X\r\n", i);
        }
        HAL_Delay(10);
    }

    printf("Scan complete.\r\n");
}

void Example_ChannelScanning(void)
{
    TCA9548A_Status_t status;
    TCA9548A_ChannelScanResult_t results[8];
    
    /* Scan all channels for I2C devices */
    printf("Scanning all channels for I2C devices...\r\n");
    status = TCA9548A_ScanChannels(&tca9548a, results);
    
    if (status == TCA9548A_OK) {
        for (int ch = 0; ch < 8; ch++) {
            printf("Channel %d: ", ch);
            if (results[ch].device_count == 0) {
                printf("No devices found\r\n");
            } else {
                printf("%d device(s) found: ", results[ch].device_count);
                for (int i = 0; i < results[ch].device_count; i++) {
                    printf("0x%02X ", results[ch].device_addresses[i]);
                }
                printf("\r\n");
            }
        }
    } else {
        printf("Scan failed with error: %d\r\n", status);
    }
    
    printf("\r\n");
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  // printf("VEML3328 Last Error: %s\r\n", HAL_Status_to_String(veml3328.last_error));
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
