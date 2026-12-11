/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
#include "mpu6500.h"
#include "OLED.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LED_PORT        GPIOC           // LED: PC13, 低电平点亮
#define LED_PIN         GPIO_PIN_13

#define KEY_PORT        GPIOA           // 按键: PA0, 上拉输入
#define KEY_PIN         GPIO_PIN_0

#define KEY_DEBOUNCE_MS 20              // 消抖时间(ms)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

volatile uint8_t rx_byte = 0;       // 中断接收缓冲(1字节)

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

static void uart_send(const char *str);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void uart_send(const char *str)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)str, (uint16_t)strlen(str), HAL_MAX_DELAY);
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
  MX_USART1_UART_Init();
  MX_I2C2_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  uart_send("\r\n=== STM32 UART Ready (115200 8N1) ===\r\n");
  uart_send("o=LED ON  f=LED OFF  t=Toggle  other=Echo\r\n");

  /* ---- MPU6500 初始化 + 读取 ID ---- */
  char msg[64];
  uint8_t id;
  int16_t ax, ay, az;

  MPU6500_Init();                 /* 唤醒 + 配置量程 */
  id = MPU6500_GetID();           /* 读 WHO_AM_I,MPU6500 应为 0x70 */

  sprintf(msg, "MPU6500 ID = 0x%02X\r\n", id);
  uart_send(msg);

  if (id == 0x70) {
    uart_send("MPU6500 Ready\r\n");
  } else {
    uart_send("MPU6500 not found\r\n");
  }

  /* ---- OLED 初始化(硬件 I2C1:PB8/PB9,100kHz)---- */
  OLED_Init();
  OLED_ShowString(0,  0, "OLED OK",      OLED_8X16);
  OLED_ShowString(0, 16, "I2C1 Hardware", OLED_8X16);
  OLED_Update();                  /* 江协库:必须 Update 才真正刷屏 */

  uart_send("OLED init done\r\n");

  HAL_UART_Receive_IT(&huart1, (uint8_t *)&rx_byte, 1);   // 开启中断接收

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* 按键翻转 LED */
    if (HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN) == GPIO_PIN_RESET)
    {
      HAL_Delay(KEY_DEBOUNCE_MS);

      if (HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN) == GPIO_PIN_RESET)
      {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);

        while (HAL_GPIO_ReadPin(KEY_PORT, KEY_PIN) == GPIO_PIN_RESET)
        {
          HAL_Delay(10);
        }
      }
    }

    /* 每 500ms 读一次加速度并打印 */
    MPU6500_GetAccel(&ax, &ay, &az);
    sprintf(msg, "ACC  X=%6d  Y=%6d  Z=%6d\r\n", ax, ay, az);
    uart_send(msg);

    HAL_Delay(500);   /* 500ms 刷新一次,避免刷屏 */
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* 串口接收完成回调: HAL 收满 1 字节后自动调用 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    switch (rx_byte)
    {
      case 'o':                                     // 开灯
        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);
        uart_send("LED ON\r\n");
        break;

      case 'f':                                     // 关灯
        HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
        uart_send("LED OFF\r\n");
        break;

      case 't':                                     // 翻转
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        uart_send("LED TOGGLE\r\n");
        break;

      default:                                      // 其他: 原样回显
        HAL_UART_Transmit(huart, (uint8_t *)&rx_byte, 1, 100);
        break;
    }

    HAL_UART_Receive_IT(&huart1, (uint8_t *)&rx_byte, 1);   // 必须重新开启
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
