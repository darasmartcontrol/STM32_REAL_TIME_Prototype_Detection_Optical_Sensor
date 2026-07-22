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
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */


extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern UART_HandleTypeDef hlpuart1;
extern DMA_HandleTypeDef hdma_tim4_ch4;
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
void fadeNeopixels();
void rainbow(uint8_t wait);
void IR_Reset(void);
extern volatile uint8_t command;
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

void LEDState(void) ;
void BlinkLed(void);
void FadeLed(void);
void neoRegOn(void);
void neoRegOff(void);
void adc_switch_machin(void);
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

// STM32G030C8: 2KB flash page
#define FLASH_PAGE_SIZE        2048
#define FLASH_USER_START_ADDR  0x0801F800UL   // Last page of 128KB flash
#define FLASH_MARKER           0xAAAAAAAAAAAAAAAAULL
void Flash_Save_Values(uint16_t val1, uint16_t val2);
void Flash_Read_Values(uint16_t *val1, uint16_t *val2);
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define REG_LED_Pin GPIO_PIN_8
#define REG_LED_GPIO_Port GPIOA
#define OUT1_Pin GPIO_PIN_9
#define OUT1_GPIO_Port GPIOA
#define OUT2_Pin GPIO_PIN_10
#define OUT2_GPIO_Port GPIOA
#define INPUT_Pin GPIO_PIN_11
#define INPUT_GPIO_Port GPIOA
#define IR_Tim4CH2_Pin GPIO_PIN_12
#define IR_Tim4CH2_GPIO_Port GPIOA
#define NEO_REG_Pin GPIO_PIN_15
#define NEO_REG_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
