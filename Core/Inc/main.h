/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32l4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define SPI1_EXTI1_Pin GPIO_PIN_0
#define SPI1_EXTI1_GPIO_Port GPIOA
#define SPI1_EXTI1_EXTI_IRQn EXTI0_IRQn
#define F3_MAIN_Pin GPIO_PIN_1
#define F3_MAIN_GPIO_Port GPIOA
#define EXP_NRST_Pin GPIO_PIN_2
#define EXP_NRST_GPIO_Port GPIOA
#define EN_DCHRG_Pin GPIO_PIN_3
#define EN_DCHRG_GPIO_Port GPIOA
#define WL_E_STOP_Pin GPIO_PIN_4
#define WL_E_STOP_GPIO_Port GPIOA
#define F1_MAIN_Pin GPIO_PIN_0
#define F1_MAIN_GPIO_Port GPIOB
#define SPI_EXTI2_Pin GPIO_PIN_1
#define SPI_EXTI2_GPIO_Port GPIOB
#define SPI_EXTI2_EXTI_IRQn EXTI1_IRQn
#define EN_POWER_Pin GPIO_PIN_8
#define EN_POWER_GPIO_Port GPIOA
#define TMP_ALERT_Pin GPIO_PIN_15
#define TMP_ALERT_GPIO_Port GPIOA
#define TMP_ALERT_EXTI_IRQn EXTI15_10_IRQn
#define V19_ALERT_Pin GPIO_PIN_3
#define V19_ALERT_GPIO_Port GPIOB
#define V19_ALERT_EXTI_IRQn EXTI3_IRQn
#define V24_ALERT_Pin GPIO_PIN_4
#define V24_ALERT_GPIO_Port GPIOB
#define V24_ALERT_EXTI_IRQn EXTI4_IRQn
#define EN_PRCHRG_MF_Pin GPIO_PIN_5
#define EN_PRCHRG_MF_GPIO_Port GPIOB
#define F2_MAIN_Pin GPIO_PIN_6
#define F2_MAIN_GPIO_Port GPIOB
#define F_PRCHRG_Pin GPIO_PIN_7
#define F_PRCHRG_GPIO_Port GPIOB
#define F_PRCHRG_EXTI_IRQn EXTI9_5_IRQn

/* USER CODE BEGIN Private defines */
#define EQUILIBRIO_PDB_FW "v1.0"
#define EQUILIBRIO_PDB_NAME "PDB"

#define TEMP_TASK_NAME "TEMP_TASK"
#define STACK_SIZE_SMALL 512U

#define INA_TASK_NAME "INA_TASK"
#define LORA_TASK_NAME "LORA_TASK"
#define DEFAULT_TASK_NAME "DEFAULT_TASK"
#define USB_TASK_NAME "USB_TASK"

// Macros for the event flags 
#define FLAG_PRECHARGE_REQUEST (1U << 0)
#define FLAG_MOTOR_ENABLE (1U << 1)
#define FLAG_DISCHARGE (1U << 2)
#define FLAG_DEAD_MAN_SWITCH (1U << 3)
#define FLAG_ESTOP (1U << 4)

#define FLAG_COMBINED FLAG_PRECHARGE_REQUEST | FLAG_MOTOR_ENABLE | FLAG_DISCHARGE | FLAG_DEAD_MAN_SWITCH | FLAG_ESTOP

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
