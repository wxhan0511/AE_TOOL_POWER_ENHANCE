//
// Created by 薛斌 on 24-8-16.
//

#ifndef BSP_H
#define BSP_H

#include <bsp_log.h>
#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <string.h>
#include "bsp_dwt.h"
#include "cmsis_os.h"

extern UART_HandleTypeDef huart1;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi2;
extern I2C_HandleTypeDef hi2c1;

typedef StaticSemaphore_t osStaticMutexDef_t;
typedef StaticQueue_t osStaticMessageQDef_t;

#define GEAR_GPIO_Port GPIOC
#define GEAR_CUR_ELVDD_Pin GPIO_PIN_0
#define GEAR_CUR_ELVSS_Pin GPIO_PIN_1
#define GEAR_CUR_VABT_Pin GPIO_PIN_2

// 添加ELVDD_EN电源使能宏定义
#define ELVDD_EN_GPIO_Port GPIOE
#define ELVDD_EN_Pin GPIO_PIN_2
// 添加ELVSS_EN电源使能宏定义
#define ELVSS_EN_GPIO_Port GPIOE
#define ELVSS_EN_Pin GPIO_PIN_4
// 添加VBAT_EN电源使能宏定义
#define VBAT_EN_GPIO_Port GPIOE
#define VBAT_EN_Pin GPIO_PIN_3

#define ELVSS_ENABLE() HAL_GPIO_WritePin(ELVSS_EN_GPIO_Port, ELVSS_EN_Pin, GPIO_PIN_RESET)
#define ELVDD_ENABLE() HAL_GPIO_WritePin(ELVDD_EN_GPIO_Port, ELVDD_EN_Pin, GPIO_PIN_SET)
#define VBAT_ENABLE() HAL_GPIO_WritePin(VBAT_EN_GPIO_Port, VBAT_EN_Pin, GPIO_PIN_SET)

#define ELVSS_DISABLE() HAL_GPIO_WritePin(ELVSS_EN_GPIO_Port, ELVSS_EN_Pin, GPIO_PIN_SET)
#define ELVDD_DISABLE() HAL_GPIO_WritePin(ELVDD_EN_GPIO_Port, ELVDD_EN_Pin, GPIO_PIN_RESET)
#define VBAT_DISABLE() HAL_GPIO_WritePin(VBAT_EN_GPIO_Port, VBAT_EN_Pin, GPIO_PIN_RESET)

#define BSP_VOL_WORK 1
#define BSP_VOL_DEBUG 0
#define BSP_CUR_WORK 1
#define BSP_CUR_DEBUG 0

typedef enum
{
    COM_UART,
    COM_SPI,
} COM_ID;

typedef struct
{
    COM_ID id;
    uint8_t data[64];
} com_msg_t;

typedef enum
{
    COM_NORMAL,
    COM_IRQ,
    COM_DMA
} COM_MODE;

typedef enum
{
    BSP_OK,
    BSP_ERROR,
} BSP_STATUS;

extern uint8_t sw_version[4];
extern uint8_t magic_number[4];
extern uint8_t hw_version[4];

// func
void bsp_init();

#endif // BSP_H
