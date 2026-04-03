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
#include "cmsis_os2.h"
#include "stm32l4xx_hal_gpio.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "debug_log.h"
#include "ina_task.h"
#include "lora_task.h"
#include "temp_task.h"
#include "usb_task.h"
#include <stdbool.h>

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

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name = "defaultTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityNormal,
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
int main(void) {

    /* USER CODE BEGIN 1 */
    // TODO: Validate the addresses with the datasheet;
    uint8_t temp_sensor_addr[3] = {0b10010000, 0b10010010, 0b10010100}; // placeholder values
    uint8_t ina_sensor_addr[2] = {0b10000101, 0b10000001};
    /* USER CODE END 1 */

    /* MCU Configuration--------------------------------------------------------*/

    /* Reset of all peripherals, Initializes the Flash interface and the Systick.
     */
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
    osThreadAttr_t temp_task_attr = {.name = TEMP_TASK_NAME,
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
    }

    osThreadAttr_t usb_task_attr = {.name = LORA_TASK_NAME,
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
    }

    // osThreadId_t ina_task_handle = osThreadNew();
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
    while (1) {
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
    }
    /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /** Configure the main internal regulator output voltage
     */
    if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK) {
        Error_Handler();
    }

    /** Configure LSE Drive Capability
     */
    HAL_PWR_EnableBkUpAccess();
    __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

    /** Initializes the RCC Oscillators according to the specified parameters
     * in the RCC_OscInitTypeDef structure.
     */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE | RCC_OSCILLATORTYPE_MSI;
    RCC_OscInitStruct.LSEState = RCC_LSE_ON;
    RCC_OscInitStruct.MSIState = RCC_MSI_ON;
    RCC_OscInitStruct.MSICalibrationValue = 0;
    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
    RCC_OscInitStruct.PLL.PLLM = 1;
    RCC_OscInitStruct.PLL.PLLN = 40;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
     */
    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        Error_Handler();
    }

    /** Enable MSI Auto calibration
     */
    HAL_RCCEx_EnableMSIPLLMode();
}

/**
 * @brief I2C1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_I2C1_Init(void) {

    /* USER CODE BEGIN I2C1_Init 0 */

    /* USER CODE END I2C1_Init 0 */

    /* USER CODE BEGIN I2C1_Init 1 */

    /* USER CODE END I2C1_Init 1 */
    hi2c1.Instance = I2C1;
    hi2c1.Init.Timing = 0x10D19CE4;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }

    /** Configure Analogue filter
     */
    if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK) {
        Error_Handler();
    }

    /** Configure Digital filter
     */
    if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK) {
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
static void MX_SPI1_Init(void) {

    /* USER CODE BEGIN SPI1_Init 0 */

    /* USER CODE END SPI1_Init 0 */

    /* USER CODE BEGIN SPI1_Init 1 */

    /* USER CODE END SPI1_Init 1 */
    /* SPI1 parameter configuration*/
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_4BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7;
    hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
    hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) {
        Error_Handler();
    }
    /* USER CODE BEGIN SPI1_Init 2 */

    /* USER CODE END SPI1_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* USER CODE BEGIN MX_GPIO_Init_1 */

    /* USER CODE END MX_GPIO_Init_1 */

    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOA,
                      F3_MAIN_Pin | EXP_NRST_Pin | EN_DCHRG_Pin | WL_E_STOP_Pin | EN_POWER_Pin,
                      GPIO_PIN_RESET);

    /*Configure GPIO pin Output Level */
    HAL_GPIO_WritePin(GPIOB, F1_MAIN_Pin | EN_PRCHRG_MF_Pin | F2_MAIN_Pin, GPIO_PIN_RESET);

    /*Configure GPIO pins : SPI1_EXTI1_Pin TMP_ALERT_Pin */
    GPIO_InitStruct.Pin = SPI1_EXTI1_Pin | TMP_ALERT_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /*Configure GPIO pins : F3_MAIN_Pin EXP_NRST_Pin EN_DCHRG_Pin WL_E_STOP_Pin
                             EN_POWER_Pin */
    GPIO_InitStruct.Pin = F3_MAIN_Pin | EXP_NRST_Pin | EN_DCHRG_Pin | WL_E_STOP_Pin | EN_POWER_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /*Configure GPIO pins : F1_MAIN_Pin EN_PRCHRG_MF_Pin F2_MAIN_Pin */
    GPIO_InitStruct.Pin = F1_MAIN_Pin | EN_PRCHRG_MF_Pin | F2_MAIN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /*Configure GPIO pins : SPI_EXTI2_Pin V19_ALERT_Pin V24_ALERT_Pin F_PRCHRG_Pin
     */
    GPIO_InitStruct.Pin = SPI_EXTI2_Pin | V19_ALERT_Pin | V24_ALERT_Pin | F_PRCHRG_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* EXTI interrupt init*/
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);

    HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);

    HAL_NVIC_SetPriority(EXTI3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);

    HAL_NVIC_SetPriority(EXTI4_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

    /* USER CODE BEGIN MX_GPIO_Init_2 */

    /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {

    /*
        TODO: Something has to happen here; either some processing has to happen or some flags need
       to be set; An Action has to happend; proper logging; exceptions are not implemented at all.
    */

    if (GPIO_Pin == SPI1_EXTI1_Pin) {
        // NOT USED at the moment
    } else if (GPIO_Pin == SPI_EXTI2_Pin) {
        // Not used at the moment
    } else if (GPIO_Pin == V19_ALERT_Pin) {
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
void StartDefaultTask(void *argument) {
    /* init code for USB_DEVICE */
    MX_USB_DEVICE_Init();
    /* USER CODE BEGIN 5 */
    LOG_SYS("boot;fw=%s;board=%s", EQUILIBRIO_PDB_FW, EQUILIBRIO_PDB_NAME);

    LOG_TASK("started;name=%s", DEFAULT_TASK_NAME);
    LOG_TASK("init_ok;name=%s", DEFAULT_TASK_NAME);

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
        osDelay(10);
    }
    /* USER CODE END 5 */
}

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
    /* USER CODE BEGIN Error_Handler_Debug */
    /* User can add his own implementation to report the HAL error return state */
    __disable_irq();
    while (1) {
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
void assert_failed(uint8_t *file, uint32_t line) {
    /* USER CODE BEGIN 6 */
    /* User can add his own implementation to report the file name and line
       number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
       line) */
    /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
