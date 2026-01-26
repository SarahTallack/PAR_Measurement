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

#include "Waveshare_AS7341.h"

#include "TCA9548A.h"
// #include "stm32l4xx_hal.h"
// #include "lcd_stm32f0.h"

#include "TMP117.h"

#include "AS7341.h"

#include "SH1106.h"
#include "fonts.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

void Example_MultipleDevices(void);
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

uint8_t received_byte;
uint8_t my_variable;

#define RX_BUFFER_SIZE 50

uint8_t rx_buffer[RX_BUFFER_SIZE];
int r, g, b, brightness, mode, pos;
uint16_t rx_index = 0; 

char uart_buffer[100];

float temperature;
uint16_t raw_temp;

/* TCA9548A handle */
TCA9548A_Handle_t tca9548a;
TCA9548A_Status_t tca_status;

AS7341_SpectralData_t spectral_data;
HAL_StatusTypeDef status;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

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
  printf("Starting\n\r");
  HAL_UART_Receive_IT(&huart2, &received_byte, 1);

  RGB(255, 0, 255, 25, 0, 0);
  HAL_GPIO_WritePin(I2C_RESET_GPIO_Port, I2C_RESET_Pin, GPIO_PIN_SET);

  AS7341_Config_t default_config = {
      .mode = eSpm,
      .gain = AS7341_CFG1_AGAIN_16X,
      .integration_time = 29,         // ~50ms with ASTEP=599
      .integration_steps = 599,
      .smux_config = 0,
      .interrupt_enable = 0
  };

  /* USER CODE END 2 */

  tca_status = TCA9548A_Init(&tca9548a, &hi2c2, TCA9548A_ADDR_A2A1A0_000);
  if (tca_status != TCA9548A_OK) {
      printf("Failed to initialize TCA9548A: %d\r\n", status);
  }
  tca_status = TCA9548A_SelectChannel(&tca9548a, TCA9548A_CHANNEL_0);
  if (tca_status != TCA9548A_OK) {
      printf("Could not select channel 0\r\n");
  }

  status = AS7341_ConfigureDevice(&default_config);
  if (status != HAL_OK) {
      printf("Failed to configure AS7341 (Error: %d)\r\n", status);
  }

  // SH1106_Init (); // initialise the display 
  // SH1106_GotoXY (12,10); // goto 10, 10 
  // SH1106_Puts ("HELLO", &Font_11x18, 1); // print Hello 
  // SH1106_GotoXY (12, 30); 
  // SH1106_Puts ("WORLD !!", &Font_11x18, 1); 
  // SH1106_UpdateScreen(); // update screen

  int num = 123456; float flt = 123.45;
  char bufnum[7]; char bufflt[7];
  SH1106_Init (); // initialise the display 
  sprintf (bufnum, "%d", num);
  sprintf (bufflt, "%.2f", flt);
  SH1106_GotoXY (12,10); // goto 10, 10 
  SH1106_Puts (bufnum, &Font_11x18, 1); // print Hello 
  SH1106_GotoXY (12, 30); 
  SH1106_Puts (bufflt, &Font_11x18, 1); 
  SH1106_UpdateScreen(); // update screen
  
  HAL_Delay(100);

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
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
          // Process the complete message here
          printf("Received message: %s\n", rx_buffer);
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
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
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
