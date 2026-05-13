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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "debug_log.h"
#include "ina_task.h"
#include "lora_task.h"
#include "stm32f4xx_hal_def.h"
#include "temp_task.h"
#include "usb_task.h"
#include <stdbool.h>
#include "core_cm4.h"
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
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* USER CODE BEGIN PV */
osMutexId_t i2c_mutex;
osMutexId_t g_spi_mutex;
osMessageQueueId_t temp_queue;
osMessageQueueId_t ina_queue;
osEventFlagsId_t system_event_flags;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);
void StartDefaultTask(void *argument);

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
  uint8_t temp_sensor_addr[3] = {0b10010000, 0b10010010, 0b10010100};
  uint8_t ina_sensor_addr[2] = {0b10000101, 0b10000001};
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
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
    i2c_mutex = osMutexNew(NULL);
    if (i2c_mutex == NULL) {
        Error_Handler();
    }
    g_spi_mutex = osMutexNew(NULL);
    if (g_spi_mutex == NULL) {
        Error_Handler();
    }
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
    temp_queue = osMessageQueueNew(12, sizeof(temp_queue_obj_t), NULL); // standard attr
    if (temp_queue == NULL) {
        Error_Handler();
    }

    ina_queue = osMessageQueueNew(12, sizeof(ina_queue_obj_t), NULL); // standard attr
    if (temp_queue == NULL) {
        Error_Handler();
    }
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
      // TODO: Validate all scheduling periods and priorities from the TASK
    // TODO: Configure RTOS (time-splitting, priorityInversion, etc. pp. (but in the RTSO config))
   /*osThreadAttr_t temp_task_attr = {.name = TEMP_TASK_NAME,
                                     .attr_bits = osThreadDetached,
                                     .cb_mem = NULL,
                                     .cb_size = 0,
                                     .stack_mem = 0,
                                     .stack_size = STACK_SIZE_SMALL,
                                     .priority = osPriorityLow,
                                     .tz_module = 0};

    osThreadId_t temp_task_handle =
        osThreadNew(temp_task_run, (void *)temp_sensor_addr, &temp_task_attr);
    if (temp_task_handle == NULL) {
        Error_Handler();
    }

    osThreadAttr_t ina_task_attr = {.name = INA_TASK_NAME,
                                    .attr_bits = osThreadDetached,
                                    .cb_mem = NULL,
                                    .cb_size = 0,
                                    .stack_mem = 0,
                                    .stack_size = STACK_SIZE_SMALL,
                                    .priority = osPriorityBelowNormal,
                                    .tz_module = 0};

    osThreadId_t ina_task_handle =
        osThreadNew(ina745birelr_task, (void *)ina_sensor_addr, &ina_task_attr);
    if (ina_task_handle == NULL) {
        Error_Handler();
    }

    osThreadAttr_t lora_task_attr = {.name = LORA_TASK_NAME,
                                     .attr_bits = osThreadDetached,
                                     .cb_mem = NULL,
                                     .cb_size = 0,
                                     .stack_mem = 0,
                                     .stack_size = STACK_SIZE_SMALL,
                                     .priority = osPriorityHigh,
                                     .tz_module = 0};

    osThreadId_t lora_task_handle = osThreadNew(lora_task_run, NULL, &lora_task_attr);
    if (lora_task_handle == NULL) {
        Error_Handler();
    }*/

    /*osThreadAttr_t usb_task_attr = {.name = LORA_TASK_NAME,
                                    .attr_bits = osThreadDetached,
                                    .cb_mem = NULL,
                                    .cb_size = 0,
                                    .stack_mem = 0,
                                    .stack_size = STACK_SIZE_SMALL,
                                    .priority = osPriorityAboveNormal,
                                    .tz_module = 0};

    osThreadId_t usb_task_handle = osThreadNew(usb_task_run, NULL, &lora_task_attr);
    if (usb_task_handle == NULL) {
        Error_Handler();
    }*/

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  system_event_flags = osEventFlagsNew(NULL); // basic attr
    if (system_event_flags == NULL) {
        Error_Handler();
    }
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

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
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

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
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, RST1_Pin|CS1_Pin|EN_POWER_Pin|F_PRCHRG_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, CS2_Pin|EN_PRCHRG_MF_Pin|EN_DCHRG_Pin|WL_E_STOP_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(RST2_GPIO_Port, RST2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : RST1_Pin CS1_Pin EN_POWER_Pin F_PRCHRG_Pin */
  GPIO_InitStruct.Pin = RST1_Pin|CS1_Pin|EN_POWER_Pin|F_PRCHRG_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : EXTI1_Pin */
  GPIO_InitStruct.Pin = EXTI1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(EXTI1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : EXTI2_Pin F2_MAIN_48V_Pin F1_MAIN_48V_Pin */
  GPIO_InitStruct.Pin = EXTI2_Pin|F2_MAIN_48V_Pin|F1_MAIN_48V_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : CS2_Pin EN_PRCHRG_MF_Pin EN_DCHRG_Pin WL_E_STOP_Pin */
  GPIO_InitStruct.Pin = CS2_Pin|EN_PRCHRG_MF_Pin|EN_DCHRG_Pin|WL_E_STOP_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : RST2_Pin */
  GPIO_InitStruct.Pin = RST2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(RST2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : V19_5_ALERT_Pin V24_ALERT_Pin TMP_ALERT_Pin */
  GPIO_InitStruct.Pin = V19_5_ALERT_Pin|V24_ALERT_Pin|TMP_ALERT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : F3_MAIN_48V_Pin */
  GPIO_InitStruct.Pin = F3_MAIN_48V_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(F3_MAIN_48V_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static inline void ITM_SendChar_Blocking(uint8_t ch)
{
    if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk) == 0) {
        return;
    }

    while (ITM->PORT[0].u32 == 0) {
    }

    ITM->PORT[0].u8 = ch;
}

static void SWO_Print(const char *s)
{
    while (*s) {
        ITM_SendChar_Blocking((uint8_t)*s++);
    }
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {

    /*
        TODO: Something has to happen here; either some processing has to happen or some flags need
       to be set; An Action has to happend; proper logging; exceptions are not implemented at all.
    */

    if (GPIO_Pin == EXTI1_Pin) {
        // NOT USED at the moment
    } else if (GPIO_Pin == EXTI2_Pin) {
        // Not used at the moment
    } else if (GPIO_Pin == V19_5_ALERT_Pin) {
        // NOT USED at the moment
        LOG_ERR("source=%s,reason=%s", "MAIN", "V19_ALERT");
    } else if (GPIO_Pin == V24_ALERT_Pin) {
        LOG_ERR("source=%s,reason=%s", "MAIN", "V24_ALERT");
    } else if (GPIO_Pin == F_PRCHRG_Pin) {
        LOG_ERR("source=%s,reason=%s", "MAIN", "F_PRCHRG");
    } else if (GPIO_Pin == TMP_ALERT_Pin) {
        LOG_ERR("source=%s,reason=%s", "MAIN", "TMP_ALERT_PIN");
    };
};  
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */
 LOG_SYS("boot;fw=%s;board=%s", EQUILIBRIO_PDB_FW, EQUILIBRIO_PDB_NAME);

    LOG_TASK("started;name=%s", DEFAULT_TASK_NAME);
    LOG_TASK("init_ok;name=%s", DEFAULT_TASK_NAME);

    //TODO check: Da isch nume zum debuge oder? falls nöd comment entferne 
    //For debug purposes only, to be uncommented
    while(1){
    const uint8_t msg[] = "Hello World!\r\n";
    HAL_UART_Transmit(&huart1, (uint8_t*)msg, sizeof(msg) - 1, HAL_MAX_DELAY);
    HAL_Delay(100);
    SWO_Print("Hello via SWO\r\n");
    HAL_Delay(100); 
    }

    uint32_t wait_flag;
    /* Infinite loop */
    for (;;) {
        wait_flag =
            osEventFlagsWait(system_event_flags, FLAG_COMBINED, osFlagsWaitAny, osWaitForever);

        bool precharge = (wait_flag & FLAG_PRECHARGE_REQUEST) != 0U;
        bool motor_enable = (wait_flag & FLAG_MOTOR_ENABLE) != 0U;
        bool discharge = (wait_flag & FLAG_DISCHARGE) != 0U;
        bool estop = (wait_flag & FLAG_ESTOP) != 0U;

        if (estop) {
            // Emergency shutdown: everything off, maybe discharge on
            HAL_GPIO_WritePin(EN_PRCHRG_MF_GPIO_Port, EN_PRCHRG_MF_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_POWER_GPIO_Port, EN_POWER_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_DCHRG_GPIO_Port, EN_DCHRG_Pin, GPIO_PIN_RESET);

            LOG_HR("Power manager entered ESTOP state");
        } else if (discharge) {
            // discharge only
            HAL_GPIO_WritePin(EN_PRCHRG_MF_GPIO_Port, EN_PRCHRG_MF_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_POWER_GPIO_Port, EN_POWER_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_DCHRG_GPIO_Port, EN_DCHRG_Pin, GPIO_PIN_SET);

            LOG_HR("Power manager entered discharge state");
        } else if (precharge && !motor_enable) {
            // enable precharge, keep main off
            HAL_GPIO_WritePin(EN_PRCHRG_MF_GPIO_Port, EN_PRCHRG_MF_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(EN_POWER_GPIO_Port, EN_POWER_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_DCHRG_GPIO_Port, EN_DCHRG_Pin, GPIO_PIN_RESET);

            LOG_HR("Power manager entered precharge state");
        } else if (!precharge && motor_enable) {
            // enable main power
            HAL_GPIO_WritePin(EN_PRCHRG_MF_GPIO_Port, EN_PRCHRG_MF_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_POWER_GPIO_Port, EN_POWER_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(EN_DCHRG_GPIO_Port, EN_DCHRG_Pin, GPIO_PIN_RESET);

            LOG_HR("Power manager enabled main power");
        } else {
            // safe default: everything off
            HAL_GPIO_WritePin(EN_PRCHRG_MF_GPIO_Port, EN_PRCHRG_MF_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_POWER_GPIO_Port, EN_POWER_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(EN_DCHRG_GPIO_Port, EN_DCHRG_Pin, GPIO_PIN_RESET);

            LOG_HR("Power manager entered idle/off state");
        }

        // TODO: Scheduling right? which priority is this task how fast should it run. 
        //Should probably have the highest priority to react as fast as possible to estop and other events
        osDelay(10);
    }
  /* USER CODE END 5 */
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
    //TODO Error handling not implemented at all - I2C, SPI, UART errors are not handled in any way; also no error handling for RTOS objects (mutexes, queues, etc.) is implemented. This needs to be added.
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
