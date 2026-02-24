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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "task.h"
#include "SEGGER_SYSVIEW.h"
#include "SEGGER_RTT.h"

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
TaskHandle_t task1_handle = NULL;
TaskHandle_t task2_handle = NULL;
TaskHandle_t task3_handle = NULL;
TaskHandle_t btn_handle = NULL;
TaskHandle_t next_task_handle = NULL;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void led_green_handler(void* parameters);
static void led_orange_handler(void* parameters);
static void led_red_handler(void* parameters);
static void button_handler(void* parameters);

extern void SEGGER_UART_init(uint32_t);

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
  BaseType_t status; 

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
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  SEGGER_UART_init(250000); 

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; 
  volatile uint32_t *DWT_LAR = (volatile uint32_t *) 0xE0001FB0;
  *DWT_LAR = 0xC5ACCE55; 
  DWT->CYCCNT = 0; 
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; 

  SEGGER_SYSVIEW_Conf();
  SEGGER_SYSVIEW_DisableEvents(SYSVIEW_EVTMASK_TIMER_ENTER); 
  SEGGER_SYSVIEW_DisableEvents(SYSVIEW_EVTMASK_TIMER_EXIT);
  HAL_Delay(3000); 
  SEGGER_SYSVIEW_Start(); 

  // Tworzenie zadań
  status = xTaskCreate(led_green_handler, "LED_green_task", 512, NULL, 3, &task1_handle);
  configASSERT(status == pdPASS);

  next_task_handle = task1_handle;

  status = xTaskCreate(led_orange_handler, "LED_orange_task", 512, NULL, 1, &task2_handle);
  configASSERT(status == pdPASS);

  status = xTaskCreate(led_red_handler, "LED_red_task", 512, NULL, 2, &task3_handle);
  configASSERT(status == pdPASS);
  
  // status = xTaskCreate(button_handler, "Button_task", 512, NULL, 4, &btn_handle);
  // configASSERT(status == pdPASS);

  vTaskStartScheduler();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = 0;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 16;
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
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV8;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void button_interrupt_handler(void)
{
  BaseType_t pxHigherPriorityTaskWoken;
  pxHigherPriorityTaskWoken = pdFALSE;

  traceISR_ENTER();
  if (next_task_handle != NULL) {          
      xTaskNotifyFromISR(next_task_handle, 0, eNoAction, &pxHigherPriorityTaskWoken);
  }
  portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);
  // traceISR_EXIT();
}


void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    __disable_irq();
    while(1) {
        __BKPT(0);
    }
}

static void led_green_handler(void* parameters)
{
  BaseType_t status;

  while(1)
  {
    SEGGER_SYSVIEW_PrintfTarget("Toggling green LED");
    HAL_GPIO_TogglePin(GPIOA, LED_GREEN_PIN);
    status = xTaskNotifyWait(0,0, NULL, pdMS_TO_TICKS(1000));
    if(status == pdTRUE){
      portENTER_CRITICAL(); // wyłacza wszystkie przerwania na czas dodstępu do wspólnych zasobów
      next_task_handle = task2_handle;
      HAL_GPIO_WritePin(GPIOA, LED_GREEN_PIN, GPIO_PIN_SET);
      portEXIT_CRITICAL(); //ponowne włączenie przerwań
      SEGGER_SYSVIEW_PrintfTarget("Delete greenLED Task");
      vTaskDelete(NULL);
    }
  }
}

static void led_orange_handler(void* parameters)
{
  BaseType_t status;

  while(1)
  {
    SEGGER_SYSVIEW_PrintfTarget("Toggling orange LED");
    HAL_GPIO_TogglePin(GPIOA, LED_ORANGE_PIN);
    status = xTaskNotifyWait(0,0, NULL, pdMS_TO_TICKS(800));
    if(status == pdTRUE){
      portENTER_CRITICAL();
      next_task_handle = task3_handle;
      HAL_GPIO_WritePin(GPIOA, LED_ORANGE_PIN, GPIO_PIN_SET);
      portEXIT_CRITICAL();
      SEGGER_SYSVIEW_PrintfTarget("Delete orange LED Task");
      vTaskDelete(NULL);
    }
  }
}

static void led_red_handler(void* parameters)
{
  while(1)
  {
    BaseType_t status;

    SEGGER_SYSVIEW_PrintfTarget("Toggling red LED");
    HAL_GPIO_TogglePin(GPIOA, LED_RED_PIN);
    status = xTaskNotifyWait(0,0, NULL, pdMS_TO_TICKS(400));
    if(status == pdTRUE){
      portENTER_CRITICAL();   
      next_task_handle = NULL;
      HAL_GPIO_WritePin(GPIOA, LED_RED_PIN, GPIO_PIN_SET);
      portEXIT_CRITICAL();
      SEGGER_SYSVIEW_PrintfTarget("Delete red LED Task");
      // vTaskDelete(btn_handle);
      vTaskDelete(NULL);
    }
  }
}

static void button_handler(void* parameters)
{
  uint8_t btn_read = 0;
  uint8_t prev_read = 0;
  while(1){
    btn_read = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);

    if (btn_read)
    {
      if (! prev_read)
        xTaskNotify(next_task_handle, 0, eNoAction);
    }
    prev_read = btn_read;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
