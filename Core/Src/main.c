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
#include "adc.h"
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

/* ===== 第5天：ADC 参数 ==============================================
 * VREF      : 参考电压(板载 3.3V)
 * ADC_FULL  : 12 位 ADC 满量程 = 4095
 * DIV_RATIO : 分压比 = (R1+R2)/R2
 *             现在【没有分压电路】,PA1 直接接线  -> 1.0f
 *             将来用两个 10k 电阻分压电池        -> 2.0f
 * =================================================================== */
#define VREF            3.3f
#define ADC_FULL        4095.0f
#define DIV_RATIO       1.0f

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

volatile uint8_t rx_byte = 0;       // 中断接收缓冲(1字节)

/* ADC 模式控制 */
uint8_t          adc_continuous = 0;      // 当前模式: 0=单次, 1=连续
volatile uint8_t adc_mode_req   = 0xFF;   // 切换请求: 0xFF=无, 0=转单次, 1=转连续

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

static void uart_send(const char *str);

/* ADC 辅助函数 */
static void     adc_config(uint32_t continuous);   // 重新配置 ADC 模式
static uint16_t adc_read_single(void);             // 单次模式读一次
static float    adc_to_voltage(uint16_t raw);      // 原始值 -> 电压

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void uart_send(const char *str)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)str, (uint16_t)strlen(str), HAL_MAX_DELAY);
}

/* ===================== ADC 相关实现 ===================== */

/**
  * @brief 重新配置 ADC 的转换模式
  * @param continuous: ENABLE=连续模式, DISABLE=单次模式
  * @note  切换模式必须"先停 -> 反初始化 -> 改参数 -> 重新初始化 -> 重配通道"
  */
static void adc_config(uint32_t continuous)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  HAL_ADC_Stop(&hadc1);
  if (HAL_ADC_DeInit(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  hadc1.Init.ContinuousConvMode = (FunctionalState)continuous;   // 关键:单次 or 连续
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /* 重新指定通道(DeInit 后通道配置会丢失,必须重设) */
  sConfig.Channel      = ADC_CHANNEL_1;
  sConfig.Rank         = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* 连续模式:启动一次后硬件会一直转换 */
  if (continuous == ENABLE)
  {
    HAL_ADC_Start(&hadc1);
  }
}

/**
  * @brief 单次模式:完整走一遍 启动 -> 等待 -> 读取 -> 停止
  * @retval 12 位 ADC 原始值(0~4095)
  */
static uint16_t adc_read_single(void)
{
  uint16_t value;

  HAL_ADC_Start(&hadc1);                                  /* ① 启动转换 */
  if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK)    /* ② 等它转完(最多10ms) */
  {
    HAL_ADC_Stop(&hadc1);
    return 0;
  }
  value = (uint16_t)HAL_ADC_GetValue(&hadc1);             /* ③ 读结果 */
  HAL_ADC_Stop(&hadc1);                                   /* ④ 停止 */
  return value;
}

/**
  * @brief 原始值换算成实际电压
  */
static float adc_to_voltage(uint16_t raw)
{
  return ((float)raw / ADC_FULL) * VREF * DIV_RATIO;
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
  MX_ADC1_Init();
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
  OLED_Clear();
  OLED_ShowString(0, 0, "ADC Monitor", OLED_8X16);
  OLED_Update();                  /* 江协库:必须 Update 才真正刷屏 */

  uart_send("OLED init done\r\n");

  HAL_UART_Receive_IT(&huart1, (uint8_t *)&rx_byte, 1);   // 开启中断接收

  /* ---- ADC:默认单次模式 ---- */
  adc_config(DISABLE);
  uart_send("\r\n--- ADC test (PA1 / ADC1_IN1) ---\r\n");
  uart_send("cmd: s = single mode,  c = continuous mode\r\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint16_t adc_raw;
    uint16_t mv;
    static uint8_t slow_cnt = 0;

    /* ---- 处理 ADC 模式切换请求(由串口回调设置) ---- */
    if (adc_mode_req != 0xFF)
    {
      adc_config(adc_mode_req ? ENABLE : DISABLE);
      adc_continuous = adc_mode_req;
      adc_mode_req   = 0xFF;
      uart_send(adc_continuous ? "ADC mode -> CONTINUOUS\r\n" : "ADC mode -> SINGLE\r\n");
    }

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

    /* ---- ADC 采集 ----
     * 单次模式:每次主动触发,走完整 启动->等待->读->停止 流程
     * 连续模式:启动一次后硬件不停转换,这里直接读最新值 */
    if (adc_continuous)
    {
      adc_raw = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }
    else
    {
      adc_raw = adc_read_single();
    }

    /* 换算成毫伏(用整数显示,避免浮点 printf 占用大量空间) */
    mv = (uint16_t)(adc_to_voltage(adc_raw) * 1000.0f + 0.5f);

    /* ---- OLED 实时显示 ----
     * 江协库是"显存缓冲"模式:先往缓冲区画,最后 OLED_Update() 一次性刷屏
     * 注意:I2C 100kHz 刷一屏约 90ms,所以刷新周期取 200ms 比较合适 */
    OLED_Clear();
    OLED_Printf(0,  0, OLED_8X16, "ADC Monitor");
    OLED_Printf(0, 16, OLED_8X16, "Mode:%s", adc_continuous ? "CONT" : "SINGLE");
    OLED_Printf(0, 32, OLED_8X16, "Raw :%4u", adc_raw);
    OLED_Printf(0, 48, OLED_8X16, "Volt:%u.%03uV", mv / 1000, mv % 1000);
    OLED_Update();

    /* ---- 串口打印(降频到每 500ms 一次,避免刷屏) ---- */
    if (++slow_cnt >= 5)
    {
      slow_cnt = 0;

      MPU6500_GetAccel(&ax, &ay, &az);
      sprintf(msg, "ACC  X=%6d  Y=%6d  Z=%6d\r\n", ax, ay, az);
      uart_send(msg);

      sprintf(msg, "ADC raw=%4u  %.3fV  [%s]\r\n",
              adc_raw, adc_to_voltage(adc_raw),
              adc_continuous ? "CONT" : "SINGLE");
      uart_send(msg);
    }

    HAL_Delay(200);   /* OLED 刷新周期 200ms(5Hz) */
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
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

      case 's':                                     // ADC 切单次模式
        adc_mode_req = 0;
        break;

      case 'c':                                     // ADC 切连续模式
        adc_mode_req = 1;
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
