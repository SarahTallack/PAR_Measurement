/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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

#include "WS2812.h"

#include "AS7341.h"

#include "TCA9548APWR.h"
#include "stm32l4xx_hal.h"
#include "lcd_stm32f0.h"

#include "TMP117.h"

#include "AS7343.h"
#include "VEML3328.h"
// #include "ina219.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint8_t i = 0;
uint8_t ret;


// sModeOneData_t data1;
// sModeTwoData_t data2;
AS7341_SpectralData_t spectral_data;
HAL_StatusTypeDef status;

uint16_t channelData;

// uint8_t t_int;

uint8_t received_byte;
uint8_t my_variable;

#define RX_BUFFER_SIZE 50

uint8_t rx_buffer[RX_BUFFER_SIZE];
int r, g, b, brightness, mode, pos;
uint16_t rx_index = 0; 

char uart_buffer[100];

float temperature;
uint16_t raw_temp;


AS7343_Config_t config = {
  .integration_time_selector = 29,
  .integration_step_size = 599,
  .analog_gain = AS7343_GAIN_1X,
  .auto_smux_mode = AS7343_SMUX_MODE_18CH,
  .flicker_detection_enable = false,
  .wait_time = 0,
  .interrupt_enable = false,
  .low_power_mode = true,
  .fifo_enable = false,
  .auto_zero_frequency = 255
};
AS7343_SpectralData_t spectral_data;
VEML3328_Handle_t veml3328;
VEML3328_Data_t data;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
const char* HAL_Status_to_String(HAL_StatusTypeDef status);
// void Get_AS7341_Data(void);
void Get_TMP117_Data(void);

void scan_i2c_bus(void);

// void Get_AS7343_Data(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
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
  /* USER CODE BEGIN 2 */
  // t_int = 40;
  printf("Starting\n\r");
  HAL_UART_Receive_IT(&huart2, &received_byte, 1);

  r = 255;
  g = 0;
  b = 255;
  brightness = 50;
  mode = 1;
  pos = 1;
  // RGB(r, g, b, brightness, mode, pos);
  // printf("failure");
  RGB(255, 0, 0, 100, 0, 0);
  
  TCA9548A_Initialise();
  // Detect_TCA_Multiplexers(&hi2c2); // populates tca_count and
  // scan_i2c_multiplexer(&hi2c2, TCA_ADDRESS_1);


  
  if (TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_1, 0) != HAL_OK){
    printf("Could not initialise");
  }
  else {
    AS7341_Config_t default_config = {
      .mode = eSpm,
      .gain = AS7341_CFG1_AGAIN_16X,
      .integration_time = 29,         // ~50ms with ASTEP=599
      .integration_steps = 599,
      .smux_config = 0,
      .interrupt_enable = 0
    };
    status = AS7341_ConfigureDevice(&default_config);
    if (status != HAL_OK) {
        printf("Failed to configure AS7341 (Error: %d)\r\n", status);
    }
  }


  
  // TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_4, 0);
  // AS7341_Start();



  // if (TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_1, 0) != HAL_OK)
  // {
  //   printf("Failed to select channel 3\n\r");
  //   Error_Handler();
  // }

  // if (AS7343_Init() != HAL_OK) Error_Handler();
  // if (AS7343_Configure(&config) != HAL_OK) Error_Handler();

  // if (TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_1, 4) != HAL_OK)
  // {
  //   printf("Could not select channel");
  // }

  // if (VEML3328_Init(&veml3328, &hi2c2) != HAL_OK) 
  // {
  //     printf("Error: Failed to initialize VEML3328!\r\n");
  //     Error_Handler();
  // }
  // printf("All devices configured\r\n");  
  // HAL_Delay(100);

  // printf("%d, %d, %d\r\n", r, g, b);
  // scan_i2c_bus();
  
  /* USER CODE END 2 */
  

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    AS7341_ReadAllChannels(&spectral_data);
    printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n",  spectral_data.f1, 
                                                    spectral_data.f2, 
                                                    spectral_data.f3, 
                                                    spectral_data.f4, 
                                                    spectral_data.f5,
                                                    spectral_data.f6, 
                                                    spectral_data.f7, 
                                                    spectral_data.f8, 
                                                    spectral_data.clear, 
                                                    spectral_data.nir, 
                                                    spectral_data.astatus);
    HAL_Delay(100);
    // if (TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_1, 0) != HAL_OK)
    // {
    //   printf("Failed to select channel 3\n\r");
    //   Error_Handler();
    // }
    // AS7343_StartMeasurement();
    // if (AS7343_WaitForData(1000)!= HAL_OK) Error_Handler();
    // if (AS7343_ReadSpectralData(&spectral_data) != HAL_OK) Error_Handler();
    // AS7343_StopMeasurement();

    // printf("AS7343: %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n\r",
    //    spectral_data.f1,
    //    spectral_data.f2,
    //    spectral_data.fz,
    //    spectral_data.f3,
    //    spectral_data.f4,
    //    spectral_data.fy,
    //    spectral_data.f5,
    //    spectral_data.fxl,
    //    spectral_data.f6,
    //    spectral_data.f7,
    //    spectral_data.f8,
    //    spectral_data.nir,
    //    spectral_data.vis_channel,
    //    spectral_data.clear_channel,
    //    spectral_data.astatus,
    //    spectral_data.gain_applied);


    // if (TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_1, 4) != HAL_OK)
    // {
    //   printf("Could not select channel");
    // }
    // if (VEML3328_ReadAllChannels(&veml3328, &data) == HAL_OK) 
    // {
    //   printf("VEML3328: %d,%d,%d,%d,%d\r\n", data.clear, data.red, data.green, data.blue, data.ir);
    // }

    // TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_4, 0);
    // printf("%d,%d", TCA_ADDRESS_4, 0);
    // Get_AS7341_Data();
    // HAL_Delay(10);

    // TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_4, 1);
    // printf("%d,%d", TCA_ADDRESS_4, 1);
    // Get_AS7341_Data();
    // HAL_Delay(10);

    // TCA9548A_Select_Channel(&hi2c2, TCA_ADDRESS_4, 2);
    // printf("%d,%d", TCA_ADDRESS_4, 2);
    // Get_AS7341_Data();

    HAL_Delay(1000);
    /* USER CODE END WHILE */
   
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
// void Get_AS7341_Data(void)
// {
//   AS7341_startMeasure(eF1F4ClearNIR);
//   data1 = AS7341_ReadSpectralDataOne();
//   AS7341_startMeasure(eF5F8ClearNIR);
//   data2 = AS7341_ReadSpectralDataTwo();
//   printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n", data1.channel1, data1.channel2, data1.channel3, data1.channel4, data2.channel5, data2.channel6, data2.channel7, data2.channel8, data2.CLEAR, data2.NIR, t_int, AGAIN);

// }

void Get_TMP117_Data(void)
{
  if (TMP117_GetRawTemperature(&hi2c2, &raw_temp) == HAL_OK) 
  {
    float temperature = TMP117_ConvertToCelsius(raw_temp);
          
    // Send raw and converted temperature over UART
    // sprintf(uart_buffer, "Raw: 0x%04X, Temp: %d.%02d C ", raw_temp, (int)temperature, (int)((temperature - (int)temperature) * 100));
    // HAL_UART_Transmit(&huart2, (uint8_t*)uart_buffer, strlen(uart_buffer), HAL_MAX_DELAY);
    printf(",%04X,%d.%02d", raw_temp, (int)temperature, (int)((temperature - (int)temperature) * 100));
  } else 
  {
    char *error_msg = "Error reading temperature!\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t*)error_msg, strlen(error_msg), HAL_MAX_DELAY);
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)  // Check if the interrupt is for USART2
    {    
      // Store the received byte in the buffer
      rx_buffer[rx_index++] = received_byte;

      // Check for end of message (newline) or buffer overflow
      if (received_byte == '\n' || rx_index >= RX_BUFFER_SIZE)
      {
          // Process the complete message here
          printf("\n\r");
          sscanf((char *)rx_buffer, "%d,%d,%d,%d,%d,%d", &r, &g, &b, &brightness, &mode, &pos);
          RGB(r, g, b, brightness, mode, pos);
          // Reset the buffer index for the next message
          rx_index = 0;
          memset(rx_buffer, 0, RX_BUFFER_SIZE);
      }

      // Re-enable UART to receive the next byte
      HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
      HAL_UART_Receive_IT(&huart2, &received_byte, 1);
    }
}

void scan_i2c_bus(void) {
    HAL_StatusTypeDef result;
    uint8_t i;

    printf("Scanning I2C bus on I2C2...\r\n");

    for (i = 1; i < 128; i++) {
        /*
         * HAL_I2C_IsDeviceReady returns HAL_OK if a device acknowledges on the address.
         * The address must be shifted left by 1 (7-bit address format).
         */
        result = HAL_I2C_IsDeviceReady(&hi2c2, (i << 1), 3, 5);
        if (result == HAL_OK) {
            printf("Device found at 0x%02X\r\n", i);
        }
    }

    printf("Scan complete.\r\n");
}

const char* HAL_Status_to_String(HAL_StatusTypeDef status)
{
    switch (status)
    {
        case HAL_OK:
            return "HAL_OK";
        case HAL_ERROR:
            return "HAL_ERROR";
        case HAL_BUSY:
            return "HAL_BUSY";
        case HAL_TIMEOUT:
            return "HAL_TIMEOUT";
        default:
            return "UNKNOWN_HAL_STATUS";
    }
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
  printf("VEML3328 Last Error: %s\r\n", HAL_Status_to_String(veml3328.last_error));
  __disable_irq();
  while (1) 
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
