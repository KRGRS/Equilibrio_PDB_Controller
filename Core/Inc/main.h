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
#include "stm32f4xx_hal.h"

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
#define EN_PRCHRG_MF_Pin GPIO_PIN_13
#define EN_PRCHRG_MF_GPIO_Port GPIOC
#define EN_POWER_Pin GPIO_PIN_0
#define EN_POWER_GPIO_Port GPIOC
#define F1_MAIN_48V_Pin GPIO_PIN_1
#define F1_MAIN_48V_GPIO_Port GPIOC
#define F2_MAIN_48V_Pin GPIO_PIN_2
#define F2_MAIN_48V_GPIO_Port GPIOC
#define F3_MAIN_48V_Pin GPIO_PIN_3
#define F3_MAIN_48V_GPIO_Port GPIOC
#define F_PRCHRG_Pin GPIO_PIN_1
#define F_PRCHRG_GPIO_Port GPIOA
#define TMP_ALERT_Pin GPIO_PIN_0
#define TMP_ALERT_GPIO_Port GPIOB
#define SPI1_CS1_Pin GPIO_PIN_6
#define SPI1_CS1_GPIO_Port GPIOC
#define SPI1_EXTI1_Pin GPIO_PIN_7
#define SPI1_EXTI1_GPIO_Port GPIOC
#define SPI1_RST1_Pin GPIO_PIN_8
#define SPI1_RST1_GPIO_Port GPIOC
#define SPI1_CS2_Pin GPIO_PIN_9
#define SPI1_CS2_GPIO_Port GPIOC
#define SPI1_EXTI2_Pin GPIO_PIN_8
#define SPI1_EXTI2_GPIO_Port GPIOA
#define SPI1_RST2_Pin GPIO_PIN_9
#define SPI1_RST2_GPIO_Port GPIOA
#define LED_Pin GPIO_PIN_4
#define LED_GPIO_Port GPIOB
#define V19_5_ALERT_Pin GPIO_PIN_5
#define V19_5_ALERT_GPIO_Port GPIOB
#define WL_E_STOP_Pin GPIO_PIN_9
#define WL_E_STOP_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
#define EQUILIBRIO_PDB_FW "v1.5"
#define EQUILIBRIO_PDB_NAME "PDB"

#define TEMP_TASK_NAME "TEMP_TASK"

#define STACK_SIZE_LARGE 4096U
#define STACK_SIZE_MEDIUM 2048U
#define STACK_SIZE_SMALL 512U

#define INA_TASK_NAME "INA_TASK"
#define LORA_TASK_NAME "LORA_TASK"
#define DEFAULT_TASK_NAME "DEFAULT_TASK"
#define USB_TASK_NAME "USB_TASK"
#define MESSAGE_TASK_NAME "MESSAGE_TASK"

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
