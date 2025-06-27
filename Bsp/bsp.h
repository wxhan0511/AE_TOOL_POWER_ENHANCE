//
// Created by 薛斌 on 24-8-16.
//

#ifndef BSP_H
#define BSP_H

#include "stm32f4xx_hal.h"


extern UART_HandleTypeDef huart1;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi2;
extern I2C_HandleTypeDef hi2c1;


typedef enum
{
    COM_UART,
    COM_SPI,
}COM_ID;


typedef struct
{
    COM_ID id;
    uint8_t data[64];
}com_msg_t;

typedef enum
{
    COM_NORMAL,
    COM_IRQ,
    COM_DMA
}COM_MODE;

typedef enum
{
    BSP_OK,
    BSP_ERROR,
}BSP_STATUS;

extern uint8_t sw_version[4];
extern uint8_t magic_number[4];
//OS
extern osMessageQueueId_t com_queue_handle;
extern const osMessageQueueAttr_t com_queue_attributes;

//串口锁
extern osMutexId_t uart_mutex_handle;
extern const osMutexAttr_t uart_mutex_attributes;

//func
void bsp_init();

#endif //BSP_H
