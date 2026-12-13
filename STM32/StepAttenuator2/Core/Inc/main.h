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
#include "stm32g0xx_hal.h"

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
#define TestQ_Pin GPIO_PIN_2
#define TestQ_GPIO_Port GPIOA
#define RCLK_Pin GPIO_PIN_4
#define RCLK_GPIO_Port GPIOA
#define OE_Pin GPIO_PIN_6
#define OE_GPIO_Port GPIOA
#define ATT40A_IN_Pin GPIO_PIN_0
#define ATT40A_IN_GPIO_Port GPIOB
#define ATT40A_IN_EXTI_IRQn EXTI0_1_IRQn
#define ATT40A_OUT_Pin GPIO_PIN_1
#define ATT40A_OUT_GPIO_Port GPIOB
#define ATT40A_OUT_EXTI_IRQn EXTI0_1_IRQn
#define ATT20_IN_Pin GPIO_PIN_2
#define ATT20_IN_GPIO_Port GPIOB
#define ATT20_IN_EXTI_IRQn EXTI2_3_IRQn
#define ATT20_OUT_Pin GPIO_PIN_3
#define ATT20_OUT_GPIO_Port GPIOB
#define ATT20_OUT_EXTI_IRQn EXTI2_3_IRQn
#define ATT40B_IN_Pin GPIO_PIN_4
#define ATT40B_IN_GPIO_Port GPIOB
#define ATT40B_IN_EXTI_IRQn EXTI4_15_IRQn
#define ATT40B_OUT_Pin GPIO_PIN_5
#define ATT40B_OUT_GPIO_Port GPIOB
#define ATT40B_OUT_EXTI_IRQn EXTI4_15_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
