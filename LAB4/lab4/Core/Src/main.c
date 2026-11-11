/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdarg.h>
#include "scheduler.h"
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
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
static uint32_t id_print_10ms = NO_TASK_ID;   // biến lưu ID của task in mỗi 10 ms
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
static void uart_printf(const char *fmt, ...);
static void Task_LED1_500ms(void);
static void Task_LED2_1000ms(void);
static void Task_LED3_1500ms(void);
static void Task_LED4_2000ms(void);
static void Task_LED5_2500ms(void);
static void Task_Print_10ms(void); //cứ 10 ms thì in một dòng [10ms] t=....
static void Task_Stop_10ms(void); //sau 1 giây thì gọi SCH_Delete_Task(id_print_10ms) để xóa task 10 ms rồi in kết quả trả về
static void Task_OneShot_1(void); //chứng minh SCH_Add_Task với PERIOD = 0 chạy đúng
static void Task_OneShot_2(void);
static void Task_OneShot_3(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// hàm in ra UART (không gọi trong ngắt vì delay lớn)
static void uart_printf(const char *fmt, ...)
{
    char buf[64];
    va_list args;
    va_start(args, fmt); //đọc các tham số nằm sau fmt
    int n = vsnprintf(buf, sizeof(buf), fmt, args); //thay các %lu, %u… trong fmt bằng giá trị thật rồi ghi kết quả vào buf
    va_end(args);//kết thúc việc đọc tham số
    //range
    if (n < 0) return;
    if (n > (int)sizeof(buf) - 1) n = sizeof(buf) - 1;
    //truyền nguyên chuỗi ra bằng uart
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, (uint16_t)n, 100);
}

// 5 task tuần hoàn: 0.5 s, 1 s, 1.5 s, 2 s, 2.5 s
static void Task_LED1_500ms(void)
{
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    uart_printf("[L1] t=%lu\r\n", get_time());
}

static void Task_LED2_1000ms(void)
{
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    uart_printf("[L2] t=%lu\r\n", get_time());
}

static void Task_LED3_1500ms(void)
{
    HAL_GPIO_TogglePin(LED3_GPIO_Port, LED3_Pin);
    uart_printf("[L3] t=%lu\r\n", get_time());
}

static void Task_LED4_2000ms(void)
{
    HAL_GPIO_TogglePin(LED4_GPIO_Port, LED4_Pin);
    uart_printf("[L4] t=%lu\r\n", get_time());
}

static void Task_LED5_2500ms(void)
{
    HAL_GPIO_TogglePin(LED5_GPIO_Port, LED5_Pin);
    uart_printf("[L5] t=%lu\r\n", get_time());
}

// Callback mỗi 10 ms in ra bằng get_time()
static void Task_Print_10ms(void)
{
    uart_printf("[10ms] t=%lu\r\n", get_time());
}

// One-shot: xoá task 10 ms (demo phần SCH_Delete_Task)
static void Task_Stop_10ms(void)
{
    uint8_t ret = SCH_Delete_Task(id_print_10ms);
    uart_printf("[DEL id=%lu] ret=%u t=%lu\r\n", id_print_10ms, ret, get_time());
}

// các one-shot khai báo trước while(1), chi in timestamp
static void Task_OneShot_1(void)
{
    uart_printf("[OS1 exp 3000] t=%lu\r\n", get_time());
}

static void Task_OneShot_2(void)
{
    uart_printf("[OS2 exp 5550] t=%lu\r\n", get_time());
}

static void Task_OneShot_3(void)
{
    uart_printf("[OS3 exp 7770] t=%lu\r\n", get_time());
}

//ngắt timer chỉ gọi SCH_Update
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2) {
        SCH_Update();
    }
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
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  SCH_Init();

  uart_printf("\r\n===== Lab 4: Cooperative Scheduler =====\r\n");

  // 5 task tuần hoàn (1 tick = 10 ms)
  SCH_Add_Task(Task_LED1_500ms,  0, 50);    // 0.5 s
  SCH_Add_Task(Task_LED2_1000ms, 0, 100);   // 1 s
  SCH_Add_Task(Task_LED3_1500ms, 0, 150);   // 1.5 s
  SCH_Add_Task(Task_LED4_2000ms, 0, 200);   // 2 s
  SCH_Add_Task(Task_LED5_2500ms, 0, 250);   // 2.5 s

  // Callback mỗi 10 ms in bằng get_time(), lưu ID để xoá sau
  id_print_10ms = SCH_Add_Task(Task_Print_10ms, 0, 1);
  // One-shot sau 1 s: xoá task 10 ms
  SCH_Add_Task(Task_Stop_10ms, 100, 0);

  // các one-shot (delay đủ dài để vào while(1) trước khi chúng chạy)
  SCH_Add_Task(Task_OneShot_1, 300, 0);     // 3 s
  SCH_Add_Task(Task_OneShot_2, 555, 0);     // 5.55 s
  SCH_Add_Task(Task_OneShot_3, 777, 0);     // 7.77 s

  // bật timer sau cùng, để get_time() bắt đầu từ 0 khi vào loop
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    SCH_Dispatch_Tasks();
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 7999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 9;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LED1_Pin|LED2_Pin|LED3_Pin|LED4_Pin
                          |LED5_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : LED1_Pin LED2_Pin LED3_Pin LED4_Pin
                           LED5_Pin */
  GPIO_InitStruct.Pin = LED1_Pin|LED2_Pin|LED3_Pin|LED4_Pin
                          |LED5_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
