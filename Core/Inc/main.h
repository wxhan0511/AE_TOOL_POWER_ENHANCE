/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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

  // #define I2C_MASTER
#define I2C_SLAVE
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
#define RA_DEBUG_ENABLE 1 // 开启调试输出
#if RA_DEBUG_ENABLE
    #define RA_PRINTF(fmt, ...)  printf("[POWER_ENHANCE] " fmt, ##__VA_ARGS__)
    #define RA_INFO(fmt, ...)    printf("[POWER_ENHANCE][INFO] " fmt, ##__VA_ARGS__)
    #define RA_WARN(fmt, ...)    printf("[POWER_ENHANCE][WARN] " fmt, ##__VA_ARGS__)
    #define RA_ERROR(fmt, ...)   printf("[POWER_ENHANCE][ERROR] " fmt, ##__VA_ARGS__)
    #define RA_DEBUG(fmt, ...)   printf("[POWER_ENHANCE][DEBUG] " fmt, ##__VA_ARGS__)
#else
    #define RA_PRINTF(fmt, ...)  do {} while(0)
    #define RA_INFO(fmt, ...)    do {} while(0)
    #define RA_WARN(fmt, ...)    do {} while(0)
    #define RA_ERROR(fmt, ...)   do {} while(0)
    #define RA_DEBUG(fmt, ...)   do {} while(0)
#endif

#define ELVDD_EN_Pin GPIO_PIN_2
#define ELVDD_EN_GPIO_Port GPIOE
#define VBAT_EN_Pin GPIO_PIN_3
#define VBAT_EN_GPIO_Port GPIOE
#define ELVSS_EN_Pin GPIO_PIN_4
#define ELVSS_EN_GPIO_Port GPIOE
#define RLY_ELVDD_Pin GPIO_PIN_0
#define RLY_ELVDD_GPIO_Port GPIOC
#define RLY_ELVSS_Pin GPIO_PIN_1
#define RLY_ELVSS_GPIO_Port GPIOC
#define RLY_VBAT_Pin GPIO_PIN_2
#define RLY_VBAT_GPIO_Port GPIOC
#define ADC_RESET_Pin GPIO_PIN_0
#define ADC_RESET_GPIO_Port GPIOA
#define ADC_SPI_CS_Pin GPIO_PIN_2
#define ADC_SPI_CS_GPIO_Port GPIOA
#define ADC_DRDY_Pin GPIO_PIN_3
#define ADC_DRDY_GPIO_Port GPIOA
#define LDAC_Pin GPIO_PIN_11
#define LDAC_Port GPIOA
#define I2C_SYNC_Pin GPIO_PIN_8
#define I2C_SYNC_GPIO_Port GPIOD
//i2c中断引脚给出定义//PB0、PB1 配置为 GPIO_EXTI（上升沿/下降沿触发）
//PD2、PD3 配置为 GPIO_Output
//从机 PD3 ——> 主机 PB0、主机 PD2 ——> 从机 PB1
#define I2C_EXTI0_Pin GPIO_PIN_0
#define I2C_EXTI0_GPIO_Port GPIOB
#define I2C_EXTI1_Pin GPIO_PIN_1
#define I2C_EXTI1_GPIO_Port GPIOB

#define LEVEL_SHIFT_DAC_Pin GPIO_PIN_4
#define LEVEL_SHIFT_DAC_GPIO_Port GPIOA
#define ADC_SPI_MISO_Pin GPIO_PIN_6
#define ADC_SPI_MISO_GPIO_Port GPIOA
#define ADC_SPI_MOSI_Pin GPIO_PIN_7
#define ADC_SPI_CLK_Pin GPIO_PIN_5
#define ADC_SPI_MOSI_GPIO_Port GPIOA
#define LIMIT_RESET_Pin GPIO_PIN_11
#define LIMIT_RESET_GPIO_Port GPIOE
#define LIMIT_ALL_Pin GPIO_PIN_12
#define LIMIT_ALL_GPIO_Port GPIOE
#define MASTER_TX_Pin GPIO_PIN_8
#define MASTER_TX_GPIO_Port GPIOD
#define MASTER_RX_Pin GPIO_PIN_9
#define MASTER_RX_GPIO_Port GPIOD
#define LED_Pin GPIO_PIN_10
#define LED_GPIO_Port GPIOD
#define FLASH_CS_Pin GPIO_PIN_9
#define FLASH_CS_GPIO_Port GPIOC
#define FLASH_CLK_Pin GPIO_PIN_10
#define FLASH_CLK_GPIO_Port GPIOC
#define FLASH_MISO_Pin GPIO_PIN_11
#define FLASH_MISO_GPIO_Port GPIOC
#define FLASH_MOSI_Pin GPIO_PIN_12
#define FLASH_MOSI_GPIO_Port GPIOC
#define LEVEL_SHIFT_OE_Pin GPIO_PIN_0
#define LEVEL_SHIFT_OE_GPIO_Port GPIOD
#define ADC_SPI_CLK_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
