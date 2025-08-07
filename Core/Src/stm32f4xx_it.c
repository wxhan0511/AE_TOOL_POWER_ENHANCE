/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    stm32f4xx_it.c
 * @brief   Interrupt Service Routines.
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

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
#include "i2c.h"
#include "bsp_ads1256.h"
#include "usart.h"
#include "delay.h"

static uint8_t first_byte_state = 1; // 是否收到第1个字节,也就是偏移地址（0：已收到，1：没有收到）
uint8_t offset;                      // 从机寄存器当前偏移地址
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern DAC_HandleTypeDef hdac;
extern DMA_HandleTypeDef hdma_i2c1_rx;
extern DMA_HandleTypeDef hdma_i2c1_tx;
extern DMA_HandleTypeDef hdma_i2c2_rx;
extern DMA_HandleTypeDef hdma_i2c2_tx;
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;
extern DMA_HandleTypeDef hdma_spi1_rx;
extern DMA_HandleTypeDef hdma_spi1_tx;
extern DMA_HandleTypeDef hdma_spi3_rx;
extern DMA_HandleTypeDef hdma_spi3_tx;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi3;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim6;

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
 * @brief This function handles Non maskable interrupt.
 */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
 * @brief This function handles Hard fault interrupt.
 */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
 * @brief This function handles Memory management fault.
 */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
 * @brief This function handles Pre-fetch fault, memory access fault.
 */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
 * @brief This function handles Undefined instruction or illegal state.
 */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
 * @brief This function handles Debug monitor.
 */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
 * @brief This function handles EXTI line1 interrupt.
 */
void EXTI3_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI1_IRQn 0 */

  /* USER CODE END EXTI1_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(ADC_DRDY_Pin);
  /* USER CODE BEGIN EXTI1_IRQn 1 */

  /* USER CODE END EXTI1_IRQn 1 */
}
// TODO:i2c
/**
 * @brief This function handles EXTI line1 interrupt.
 */
void EXTI1_IRQHandler(void)
{
  
  /* USER CODE BEGIN EXTI1_IRQn 0 */

  /* USER CODE END EXTI1_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(I2C_EXTI1_Pin);
  /* USER CODE BEGIN EXTI1_IRQn 1 */

  /* USER CODE END EXTI1_IRQn 1 */
}

void EXTI0_IRQHandler(void)
{
  /* USER CODE BEGIN EXTI0_IRQn 0 */

  /* USER CODE END EXTI0_IRQn 0 */
  HAL_GPIO_EXTI_IRQHandler(I2C_EXTI0_Pin);
  /* USER CODE BEGIN EXTI0_IRQn 1 */

  /* USER CODE END EXTI0_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream0 global interrupt.
 */
void DMA1_Stream0_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream0_IRQn 0 */

  /* USER CODE END DMA1_Stream0_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_i2c1_rx);
  /* USER CODE BEGIN DMA1_Stream0_IRQn 1 */

  /* USER CODE END DMA1_Stream0_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream2 global interrupt.
 */
void DMA1_Stream2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream2_IRQn 0 */

  /* USER CODE END DMA1_Stream2_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi3_rx);
  /* USER CODE BEGIN DMA1_Stream2_IRQn 1 */

  /* USER CODE END DMA1_Stream2_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream3 global interrupt.
 */
void DMA1_Stream3_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream3_IRQn 0 */

  /* USER CODE END DMA1_Stream3_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_i2c2_rx);
  /* USER CODE BEGIN DMA1_Stream3_IRQn 1 */

  /* USER CODE END DMA1_Stream3_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream5 global interrupt.
 */
void DMA1_Stream5_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream5_IRQn 0 */

  /* USER CODE END DMA1_Stream5_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi3_tx);
  /* USER CODE BEGIN DMA1_Stream5_IRQn 1 */

  /* USER CODE END DMA1_Stream5_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream6 global interrupt.
 */
void DMA1_Stream6_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream6_IRQn 0 */

  /* USER CODE END DMA1_Stream6_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_i2c1_tx);
  /* USER CODE BEGIN DMA1_Stream6_IRQn 1 */

  /* USER CODE END DMA1_Stream6_IRQn 1 */
}

/**
 * @brief This function handles I2C1 event interrupt.
 */
void I2C1_EV_IRQHandler(void)
{
  /* USER CODE BEGIN I2C1_EV_IRQn 0 */

  /* USER CODE END I2C1_EV_IRQn 0 */
  HAL_I2C_EV_IRQHandler(&hi2c1);
  /* USER CODE BEGIN I2C1_EV_IRQn 1 */
  /* USER CODE END I2C1_EV_IRQn 1 */
}

/**
 * @brief This function handles I2C2 event interrupt.
 */
void I2C2_EV_IRQHandler(void)
{
  /* USER CODE BEGIN I2C2_EV_IRQn 0 */

  /* USER CODE END I2C2_EV_IRQn 0 */
  HAL_I2C_EV_IRQHandler(&hi2c2);
  /* USER CODE BEGIN I2C2_EV_IRQn 1 */

  /* USER CODE END I2C2_EV_IRQn 1 */
}

/**
 * @brief This function handles SPI1 global interrupt.
 */
void SPI1_IRQHandler(void)
{
  /* USER CODE BEGIN SPI1_IRQn 0 */

  /* USER CODE END SPI1_IRQn 0 */
  HAL_SPI_IRQHandler(&hspi1);
  /* USER CODE BEGIN SPI1_IRQn 1 */

  /* USER CODE END SPI1_IRQn 1 */
}

/**
 * @brief This function handles USART1 global interrupt.
 */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */

  /* USER CODE END USART1_IRQn 0 */
  HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */

  /* USER CODE END USART1_IRQn 1 */
}

/**
 * @brief This function handles DMA1 stream7 global interrupt.
 */
void DMA1_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream7_IRQn 0 */

  /* USER CODE END DMA1_Stream7_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_i2c2_tx);
  /* USER CODE BEGIN DMA1_Stream7_IRQn 1 */

  /* USER CODE END DMA1_Stream7_IRQn 1 */
}

/**
 * @brief This function handles SPI3 global interrupt.
 */
void SPI3_IRQHandler(void)
{
  /* USER CODE BEGIN SPI3_IRQn 0 */

  /* USER CODE END SPI3_IRQn 0 */
  HAL_SPI_IRQHandler(&hspi3);
  /* USER CODE BEGIN SPI3_IRQn 1 */

  /* USER CODE END SPI3_IRQn 1 */
}

/**
 * @brief This function handles TIM6 global interrupt, DAC1 and DAC2 underrun error interrupts.
 */
void TIM6_DAC_IRQHandler(void)
{
  /* USER CODE BEGIN TIM6_DAC_IRQn 0 */

  /* USER CODE END TIM6_DAC_IRQn 0 */
  //  if (hdac.State != HAL_DAC_STATE_RESET) {
  //    HAL_DAC_IRQHandler(&hdac);
  //  }
  HAL_TIM_IRQHandler(&htim6);
  /* USER CODE BEGIN TIM6_DAC_IRQn 1 */

  /* USER CODE END TIM6_DAC_IRQn 1 */
}

/**
 * @brief This function handles DMA2 stream0 global interrupt.
 */
void DMA2_Stream0_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream0_IRQn 0 */

  /* USER CODE END DMA2_Stream0_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi1_rx);
  /* USER CODE BEGIN DMA2_Stream0_IRQn 1 */

  /* USER CODE END DMA2_Stream0_IRQn 1 */
}

/**
 * @brief This function handles DMA2 stream2 global interrupt.
 */
void DMA2_Stream2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream2_IRQn 0 */

  /* USER CODE END DMA2_Stream2_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_rx);
  /* USER CODE BEGIN DMA2_Stream2_IRQn 1 */

  /* USER CODE END DMA2_Stream2_IRQn 1 */
}

/**
 * @brief This function handles DMA2 stream3 global interrupt.
 */
void DMA2_Stream3_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream3_IRQn 0 */

  /* USER CODE END DMA2_Stream3_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_spi1_tx);
  /* USER CODE BEGIN DMA2_Stream3_IRQn 1 */

  /* USER CODE END DMA2_Stream3_IRQn 1 */
}

/**
 * @brief This function handles DMA2 stream7 global interrupt.
 */
void DMA2_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream7_IRQn 0 */

  /* USER CODE END DMA2_Stream7_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_tx);
  /* USER CODE BEGIN DMA2_Stream7_IRQn 1 */

  /* USER CODE END DMA2_Stream7_IRQn 1 */
}

#ifdef I2C_SLAVE
// 开启I2C从机监听，使能地址匹配中断。
// 当主机寻址到本从机地址时，自动进入 HAL 库的相关回调（如 HAL_I2C_AddrCallback）。
// 支持多主多从环境下的动态寻址和多次通信。
// 只有调用了该函数，从机才能响应主机的寻址，否则主机寻址时从机不会应答。
void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *hi2c)
{
  // 完成一次通信，清除状态
  first_byte_state = 1;
  offset = 0;
  printf("1\r\n");
  HAL_I2C_EnableListen_IT(hi2c); // slave is ready again
}

// I2C设备地址回调函数（地址匹配上以后会进入该函数）
void HAL_I2C_AddrCallback(I2C_HandleTypeDef *hi2c, uint8_t TransferDirection, uint16_t AddrMatchCode)
{
  //  if (TransferDirection == I2C_DIRECTION_TRANSMIT)
  //  { // 主机发送，从机接收
  //
  //      // 准备接收第1个字节数据
  //      // 用于I2C从机监听模式（即已调用 HAL_I2C_EnableListen_IT）。
  //      // 支持分阶段（Sequence）接收，可指定本次接收是否为最后一帧（LastOption 参数）。
  //      // 适合主机和从机之间需要多次、连续数据交互的场景。
  //      // I2C_NEXT_FRAME：表示本次传输不是最后一帧，后面还会有数据帧。用于连续收发。
  //      // I2C_LAST_FRAME：表示本次传输是最后一帧，本次通信完成后，I2C总线会释放（产生STOP或RESTART）。
  //      // 数据接收完成后会进入 HAL_I2C_SlaveRxCpltCallback 回调。
  //	  if(first_byte_state) {
  //
  //		  HAL_I2C_Slave_Seq_Receive_IT(hi2c, &rx_buf[offset], 1, I2C_NEXT_FRAME);  // 每次第1个数据均为偏移地址
  //
  //	  }
  //}
  //  else
  //  {// 主机接收，从机发送
  //	  printf("3\r\n");
  //    HAL_I2C_Slave_Seq_Transmit_IT(hi2c, &tx_buf[offset], 1, I2C_NEXT_FRAME);  // 打开中断并把tx_buf[]里面对应的数据发送给主机
  //  }
  //
  if (TransferDirection == I2C_DIRECTION_TRANSMIT)
  {
    HAL_I2C_Slave_Receive_IT(hi2c, rx_buf, DATA_SIZE);
  }
  else
  {
    HAL_I2C_Slave_Transmit_IT(hi2c, tx_buf, DATA_SIZE);
  }
#if 0
  HAL_I2C_Slave_Seq_Receive_IT(hi2c, &rx_buf[offset], 1, I2C_NEXT_FRAME);  // 每次第1个数据均为偏移地址
#endif
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
  if (hi2c->Instance == hi2c1.Instance)
  {
    HAL_I2C_EnableListen_IT(&hi2c1);
  }
  // 处理其他I2C实例的错误
  else if (hi2c->Instance == hi2c2.Instance)
  {
    uart_send("I2C2 error occurred\r\n");
    osSemaphoreRelease(i2cSemaphore);
    HAL_I2C_EnableListen_IT(&hi2c1);
  }
}

// I2C数据接收回调函数（在I2C完成一次接收时会关闭中断并调用该函数，因此在处理完成后需要手动重新打开中断）
void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
{
#if 0
  offset++;  // 每收到一个数据，偏移+1
  // 打开I2C中断接收,下一个收到的数据将存放到rx_buf[offset]
  //HAL_StatusTypeDef ret = HAL_I2C_Slave_Seq_Receive_IT(hi2c, &rx_buf[offset], sizeof(rx_buf), I2C_LAST_FRAME);  // 接收数据存到rx_buf[]里面对应的位置
  //printf("4\r\n");
  HAL_StatusTypeDef ret = HAL_I2C_Slave_Seq_Receive_IT(hi2c, &rx_buf[offset], 1, I2C_NEXT_FRAME);
  if(offset == 2){
	  printf("4\r\n");
	  offset = 0;
	          HAL_I2C_DeInit(&hi2c1);
	          HAL_I2C_Init(&hi2c1);
	  HAL_I2C_EnableListen_IT(hi2c); // slave is ready again
  }
//  if(ret != HAL_OK) {
//        uart_send("I2C transmit start error!\r\n");
//        // 可选：立即复位I2C
//        //i2c外设复位代码
//        // I2C1硬件复位
//        __HAL_RCC_I2C1_FORCE_RESET();
//        __HAL_RCC_I2C1_RELEASE_RESET();
//        HAL_I2C_DeInit(&hi2c1);
//        HAL_I2C_Init(&hi2c1);
//        i2c_bus_busy = 0;
//        //仍然无法恢复i2c通信，则为从机拉低SDA总线
//  }
  //打印rx_buf
  //printf("rx_buf rec\r\n");
   i2c_bus_busy =0;
#endif
  offset++; // 每收到一个数据，偏移+1
  HAL_StatusTypeDef ret = HAL_I2C_Slave_Seq_Receive_IT(hi2c, &rx_buf[offset], 1, I2C_NEXT_FRAME);
  if (offset == 2)
  {
    printf("4\r\n");
    offset = 0;
    HAL_I2C_DeInit(&hi2c1);
    HAL_I2C_Init(&hi2c1);
    HAL_I2C_EnableListen_IT(hi2c); // slave is ready again
  }
}

// I2C数据发送回调函数（在I2C完成一次发送后会关闭中断并调用该函数，因此在处理完成后需要手动重新打开中断）
void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *hi2c)
{

  offset++;                                                                             // 每发送一个数据，偏移+1
  HAL_I2C_Slave_Seq_Transmit_IT(hi2c, &tx_buf[offset], sizeof(tx_buf), I2C_NEXT_FRAME); // 打开中断并把ram[]里面对应的数据发送给主机
  osSemaphoreRelease(i2cSemaphore);
}
#endif

#ifdef I2C_MASTER
// I2C中断回调
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c)
{
}

void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c)
{

  printf("Master received ...\r\n");
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{
  HAL_I2C_DeInit(&hi2c1);
  HAL_I2C_Init(&hi2c1);
}
#endif
void I2C1_ER_IRQHandler(void)
{
  HAL_I2C_ErrorCallback(&hi2c1);
}

// 电压电流采样回调函数
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == ADC_DRDY_Pin)
  {

#if BSP_VOL_DEBUG
    if (cnt == 0)
    {
      printf("-----%d----\r\n", channel);

      bsp_ads1256_set_single_channel(&dev_vol, channel);
      bsp_delay_us(5);
    }
    else if (cnt == 1)
    {
      bsp_ads1256_sync_wakeup(&dev_vol);
    }
    else if (cnt == 2)
    {
      bsp_ads1256_read_data(&dev_vol, &buf[channel]);
      if (channel == 5)
      {
        channel = 1;
      }
      else
      {
        channel = 5;
      }
      cnt = 0;
      return;
    }

    cnt += 1;
#elif BSP_VOL_WORK
    bsp_ads1256_irq_handle(&dev_vol);
#endif

#if BSP_CUR_DEBUG
    if (cnt == 0)
    {
      printf("cur -----%d----\r\n", channel);

      bsp_ads1256_set_single_channel(&dev_cur, channel);
      bsp_delay_us(5);
    }
    else if (cnt == 1)
    {
      bsp_ads1256_sync_wakeup(&dev_cur);
    }
    else if (cnt == 2)
    {
      bsp_ads1256_read_data(&dev_cur, &buf[channel]);
      if (channel == 2)
      {
        channel = 1;
      }
      else
      {
        channel = 2;
      }
    }
    else if (cnt == 3)
    {
      cnt = 0;
      return;
    }
    cnt += 1;
#elif BSP_CUR_WORK
    // bsp_ads1256_irq_handle(&dev_cur);
#endif
  }
#ifdef I2C_MASTER
  if (GPIO_Pin == I2C_EXTI0_Pin) // 主机收到从机通知
  {
    printf("I2C Master received notify from Slave\r\n");
    TIM2_Start();
    if (HAL_I2C_Master_Receive(&hi2c1, SLAVE_ADDR, rx_buf, DATA_SIZE, 1000) != HAL_OK)
    {
      printf("I2C Master not received...\r\n");
    }
    TIM2_Stop();
  }
#endif
}
/* USER CODE END 1 */
