/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "semphr.h"
#include "timers.h"

/* BSP includes */
#include "bsp.h"
#include "bsp_led.h"
#include "bsp_ads1256.h"
#include "bsp_mcp4728.h"
#include "bsp_calibration.h"
#include "bsp_channel_sel.h"

/* HAL includes */
#include "i2c.h"
#include "usart.h"
#include "stm32f4xx_it.h"

/* Utility includes */
#include "delay.h"
#include "cmsis_gcc.h"

power_data_frame power_frame;
set_power_data_frame set_power_frame;
current_data_frame current_frame;

osSemaphoreId_t i2cSemaphore;

#ifdef I2C_SLAVE
osThreadId_t slaveTxTaskHandle = NULL;
osThreadId_t slaveRxTaskHandle = NULL;
#endif

#ifdef I2C_MASTER
osThreadId_t masterTxTaskHandle = NULL;
osThreadId_t masterRxTaskHandle = NULL;
#endif

/* Task attributes */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name = "DefaultTask",
    .stack_size = 1024 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

osTimerId_t led_timerHandle;
const osTimerAttr_t led_timer_attributes = {
    .name = "LEDTimer",
};

osMutexId_t show_mutexHandle;
osStaticMutexDef_t show_mutex_control_block;
const osMutexAttr_t show_mutex_attributes = {
    .name = "ShowMutex",
    .cb_mem = &show_mutex_control_block,
    .cb_size = sizeof(show_mutex_control_block),
};

osMutexId_t uart_mutex;
const osMutexAttr_t uart_mutex_attr = {
    .name = "UARTMutex"};

#ifdef I2C_SLAVE
const osThreadAttr_t slaveTxTask_attributes = {
    .name = "SlaveTxTask",
    .priority = osPriorityNormal,
    .stack_size = 128 * 4};

const osThreadAttr_t slaveRxTask_attributes = {
    .name = "SlaveRxTask",
    .priority = osPriorityNormal,
    .stack_size = 128 * 4};
#endif

/* Private function prototypes -----------------------------------------------*/
void led_timer_callback(void *argument);
void StartDefaultTask(void *argument);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

#ifdef I2C_SLAVE
void SlaveRxTask(void *argument);
void SlaveTxTask(void *argument);
#endif

#ifdef I2C_MASTER
void MasterRxTask(void *argument);
void MasterTxTask(void *argument);
#endif

/**
 * @brief Convert float to uint16 with rounding
 * @param value Float value to convert
 * @return Rounded uint16 value
 */
uint16_t float_to_uint16_round(float value) {
    if (value < 0) {
        return 0;
    }
    if (value > 65535) {
        return 65535;
    }
    return (uint16_t)(value + 0.5f);
}

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void)
{

  uart_mutex = osMutexNew(&uart_mutex_attr);
  show_mutexHandle = osMutexNew(&show_mutex_attributes);
  if (show_mutexHandle == NULL)
  {
    uart_send("show_mutexHandle create failed\r\n");
  }

  led_timerHandle = osTimerNew(led_timer_callback, osTimerPeriodic, NULL, &led_timer_attributes);
  if (led_timerHandle == NULL)
  {
    uart_send("led_timerHandle create failed\r\n");
  }

  // task_sample_init();

  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);
  if (defaultTaskHandle == NULL)

  {
    uart_send("defaultTaskHandle create failed\r\n");
  }


  i2cSemaphore = osSemaphoreNew(1, 1, NULL);
#ifdef I2C_SLAVE
  // slaveTxTaskHandle = osThreadNew(SlaveTxTask, NULL, &slaveTxTask_attributes);
  slaveRxTaskHandle = osThreadNew(SlaveRxTask, NULL, &slaveRxTask_attributes);
#endif

#ifdef I2C_MASTER
  const osThreadAttr_t masterTxTask_attributes = {
      .name = "MasterTxTask",
      .priority = osPriorityHigh7,
      .stack_size = 128 * 4};
  masterTxTaskHandle = osThreadNew(MasterTxTask, NULL, &masterTxTask_attributes);
#endif
}

#ifdef I2C_SLAVE
void SlaveRxTask(void *argument)
{
  for (;;)
  {
    //i2cdeinit
    HAL_I2C_DeInit(&hi2c2); // 先反初始化I2C
    HAL_I2C_Init(&hi2c2); // 再初始化I2C

    HAL_GPIO_WritePin(I2C_SYNC_GPIO_Port, I2C_SYNC_Pin, GPIO_PIN_RESET); // PD8:i2c同步信号 高电平:进行握手发送数据

    memset(rx_buf, 0, sizeof(rx_buf)); // 清空接收缓冲区

    TIM2_Start(); // 启动定时器，用于i2c接收超时

    HAL_StatusTypeDef ret = HAL_I2C_Slave_Receive(&hi2c2, rx_buf, 32, 1000); // 获取指令
    if (ret != HAL_OK)
    {
      //POWER_ENHANCE_INFO("I2C Slave not receive power command!\r\n");
    }
    else
    {
      uint8_t ADC_channel[3];
      float IV_data = 0; // 初始化IV_data
      uint8_t cmd = rx_buf[1]; // 获取指令
      memset(&power_frame, 0, sizeof(power_frame));
      memset(&current_frame, 0, sizeof(current_frame));
      memset(&set_power_frame, 0, sizeof(set_power_frame));
      
      POWER_ENHANCE_DEBUG("I2C Slave received power command: 0x%02X\r\n", cmd);
      switch (cmd)
      {
      case GET_SOFTWARE_ID:
        memcpy(&power_frame, rx_buf, sizeof(power_frame));

        power_frame.cmd_status = success;
        // 填充固件版本信息
        memcpy(&power_frame.value.float_value[0], &sw_version, sizeof(sw_version));
        memcpy(tx_buf, &power_frame, sizeof(power_frame));

        break;
      case GET_HARDWARE_ID:
        memcpy(&power_frame, rx_buf, sizeof(power_frame));

        power_frame.cmd_status = success;
        // 填充硬件版本信息
        memcpy(&power_frame.value.float_value[0], &hw_version, sizeof(hw_version));
        memcpy(tx_buf, &power_frame, sizeof(power_frame));
        break;
      case GET_POWER_VOLTAGE: // 获取单路电源电压指令

        memcpy(&power_frame, rx_buf, sizeof(power_frame));

        // disable interrupts to ensure atomic operation
        __disable_irq();

        //select channel for ADS1256
        if (power_frame.cmd == GET_POWER_VOLTAGE)
        {
          if (power_frame.power_name == ELVSS) 
          {
            dev_vol.work_channel = ADC_CH_ELVSS; 
          }
          else if (power_frame.power_name == ELVDD)
          {
            dev_vol.work_channel = ADC_CH_ELVDD;
          }
          else if (power_frame.power_name == VBAT) 
          {
            dev_vol.work_channel = ADC_CH_VBAT;
          }
        }
      

        //sample data from ADS1256
        dev_vol.step_cnt = 6;           
        for (uint8_t i = 0; i < 7; i++)
        {
          while (HAL_GPIO_ReadPin(dev_vol.drdy_group, dev_vol.drdy_pin) == GPIO_PIN_RESET)
            ;
          {
            bsp_ads1256_irq_handle(&dev_vol);
          }
        }
        IV_data = raw_data_queue_get_data(raw_data_queue_head - 1);

        POWER_ENHANCE_DEBUG("raw IV_data: %f\r\n", IV_data);
        //calibration
        if (power_frame.cmd == GET_POWER_VOLTAGE) 
        {
          IV_data = IV_data * 1e6;

          if (power_frame.power_name == ELVSS)
          {
            IV_data = g_calibration_manager.data.elvss_read_gain*IV_data + g_calibration_manager.data.elvss_read_offset; 
            
          }
          else if (power_frame.power_name == ELVDD)
          {
            IV_data = g_calibration_manager.data.elvdd_read_gain*IV_data + g_calibration_manager.data.elvdd_read_offset;
          }
          else if (power_frame.power_name == VBAT)
          {
            IV_data = g_calibration_manager.data.vbat_read_gain*IV_data + g_calibration_manager.data.vbat_read_offset; // VBAT读取增益校准值
          }
        }

        POWER_ENHANCE_DEBUG("IV_data: %f\r\n", IV_data);
        POWER_ENHANCE_DEBUG("raw_data_queue_get_index: %d\r\n", raw_data_queue_get_index(raw_data_queue_head - 1));
        POWER_ENHANCE_DEBUG("__enable_irq\r\n");

        __enable_irq();
        
        memcpy(&power_frame.value, &IV_data, sizeof(IV_data));
        
        power_frame.cmd_status = success;
        
        memcpy(tx_buf, &power_frame, sizeof(power_frame));

        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[4]: 0x%02X\r\n", tx_buf[4]);
        
        break;

      case GET_POWER_CURRENT: // 获取单路电源电流指令

        memcpy(&current_frame, rx_buf, sizeof(current_frame));

        // disable interrupts to ensure atomic operation
        __disable_irq();

        //select channel for ADS1256
        if (current_frame.cmd == GET_POWER_CURRENT)
        {
          if (current_frame.power_name == VBAT) 
          {
            dev_vol.work_channel = ADC_CH_VBAT_I;
            if(current_frame.gear == 0) dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_mA;
            else  dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_uA;
          }
          else if (current_frame.power_name == ELVDD)
          {
            dev_vol.work_channel = ADC_CH_ELVDD_I;
            if(current_frame.gear == 0) dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_mA;
            else  dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_uA;
          }
          else if (current_frame.power_name == ELVSS) 
          {
            dev_vol.work_channel = ADC_CH_ELVSS_I;
            if(current_frame.gear == 0) dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_mA;
            else  dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_uA;            

          }
        }

        POWER_ENHANCE_DEBUG("current_frame.gear: %d\r\n", current_frame.gear);
        /* Set sampling gear */
        bsp_select_sample_gear(dev_vol.sample_res_gear);
        bsp_ads1256_init(&dev_vol);

        //sample data from ADS1256
        dev_vol.step_cnt = 6;           
        for (uint8_t i = 0; i < 7; i++)
        {
          while (HAL_GPIO_ReadPin(dev_vol.drdy_group, dev_vol.drdy_pin) == GPIO_PIN_RESET)
            ;
          {
            bsp_ads1256_irq_handle(&dev_vol);
          }
        }
        IV_data = raw_data_queue_get_data(raw_data_queue_head - 1);
        POWER_ENHANCE_DEBUG("raw IV_data: %f\r\n", IV_data);
        //calibration
        if (current_frame.cmd == GET_POWER_CURRENT)
        {
          IV_data = IV_data * 500; 

          if (current_frame.power_name == ELVSS)
          {
            IV_data = -IV_data; // ELVSS电流为负值
            IV_data = IV_data * g_calibration_manager.data.elvss_current_gain + g_calibration_manager.data.elvss_current_offset; // ELVSS电流偏移值
          }
          else if (current_frame.power_name == ELVDD)
          {
            IV_data = IV_data * g_calibration_manager.data.elvdd_current_gain + g_calibration_manager.data.elvdd_current_offset; // ELVDD电流偏移值
          }
          else if (current_frame.power_name == VBAT)
          {
            IV_data = IV_data * g_calibration_manager.data.vbat_current_gain + g_calibration_manager.data.vbat_current_offset; // VBAT电流偏移值
          }
        }
        POWER_ENHANCE_DEBUG("IV_data: %f\r\n", IV_data);
        POWER_ENHANCE_DEBUG("raw_data_queue_get_index: %d\r\n", raw_data_queue_get_index(raw_data_queue_head - 1));
        POWER_ENHANCE_DEBUG("__enable_irq\r\n");



        __enable_irq();
        
        memcpy(&current_frame.value, &IV_data, sizeof(IV_data));
        
        current_frame.cmd_status = success;
        
        memcpy(tx_buf, &current_frame, sizeof(current_frame));

        if (current_frame.gear == 1) tx_buf[3] = 0x00;

        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[5]: %f\r\n", *(float *)&tx_buf[5]);

        break;
      case GET_3CH_POWER_VOLTAGE: // 获取3路电源电压指令
        
      
        memcpy(&power_frame, rx_buf, sizeof(power_frame));

        __disable_irq();
        
        ELVSS_ENABLE();
        ELVDD_ENABLE();
        VBAT_ENABLE();

        IV_data = 0; // 初始化IV_data
        uint8_t ADC_channel[3];
        // 根据指令类型选择通道
        if(power_frame.cmd == GET_3CH_POWER_VOLTAGE)
        {
          ADC_channel[0] = ADC_CH_VBAT;
          ADC_channel[1] = ADC_CH_ELVDD;
          ADC_channel[2] = ADC_CH_ELVSS;
        }


        // 从ADC_channel中获取通道进行for循环
        for (uint8_t i = 0; i < 3; i++)
        {
          osDelay(1000); // 延时1s，确保通道切换稳定
          POWER_ENHANCE_DEBUG("ADC_channel[%d]: %d\r\n", i, ADC_channel[i]);

          dev_vol.work_channel = ADC_channel[i];

          POWER_ENHANCE_DEBUG("dev_vol.work_channel: %d\r\n", dev_vol.work_channel);

          dev_vol.step_cnt = 6;           // 初始化采样step
          for (uint8_t j = 0; j < 7; j++) // 7次DRAY得到结果
          {
            while (HAL_GPIO_ReadPin(dev_vol.drdy_group, dev_vol.drdy_pin) == GPIO_PIN_RESET);
            bsp_ads1256_irq_handle(&dev_vol); // 处理ADS1256中断
          }

          dev_vol.work_channel = ADC_channel[i];

          IV_data = raw_data_queue_get_data(raw_data_queue_head - 1); // 获取VBAT的最新采样数据
          if (power_frame.cmd == GET_3CH_POWER_VOLTAGE) 
          {
            IV_data = IV_data * 1e6;

            if (i == 2)
            {
              IV_data = g_calibration_manager.data.elvss_read_gain*IV_data + g_calibration_manager.data.elvss_read_offset; 
              
            }
            else if (i == 1) // ELVDD
            {
              IV_data = g_calibration_manager.data.elvdd_read_gain*IV_data + g_calibration_manager.data.elvdd_read_offset;
            }
            else if (i == 0) // VBAT
            {
              IV_data = g_calibration_manager.data.vbat_read_gain*IV_data + g_calibration_manager.data.vbat_read_offset; // VBAT读取增益校准值
            }
          }
          
          POWER_ENHANCE_DEBUG("raw_data_queue_head: %d\r\n", raw_data_queue_head);
          POWER_ENHANCE_DEBUG("IV_data: %f\r\n", IV_data);
          POWER_ENHANCE_DEBUG("raw_data_queue_get_index: %d\r\n", raw_data_queue_get_index(raw_data_queue_head - 1));
          memcpy(&power_frame.value.float_value[i], &IV_data, sizeof(IV_data));
        }
        __enable_irq();
        power_frame.cmd_status = success;
        memcpy(tx_buf, &power_frame, sizeof(power_frame));

        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[4]: %f\r\n", *(float *)&tx_buf[4]);
        POWER_ENHANCE_DEBUG("tx_buf[5]: %f\r\n", *(float *)&tx_buf[8]);
        POWER_ENHANCE_DEBUG("tx_buf[6]: %f\r\n", *(float *)&tx_buf[12]);
        break;
      case GET_3CH_POWER_CURRENT: // 获取3路电源电流指令
        
        memcpy(&current_frame, rx_buf, sizeof(current_frame));
      
        __disable_irq();
        
        ELVSS_ENABLE();
        ELVDD_ENABLE();
        VBAT_ENABLE();

        IV_data = 0; // 初始化IV_data
        // 根据指令类型选择通道
        if(current_frame.cmd == GET_3CH_POWER_CURRENT)
        {
          ADC_channel[0] = ADC_CH_VBAT_I;
          ADC_channel[1] = ADC_CH_ELVDD_I;
          ADC_channel[2] = ADC_CH_ELVSS_I;
        }

        if(current_frame.gear == 0) 
        {
          dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_mA;
          dev_vol.sample_res_gear[ADC_CH_ELVDD_I] = GEAR_mA;
          dev_vol.sample_res_gear[ADC_CH_ELVSS_I] = GEAR_mA;
        }
        else 
        {
          dev_vol.sample_res_gear[ADC_CH_VBAT_I] = GEAR_uA;
          dev_vol.sample_res_gear[ADC_CH_ELVDD_I] = GEAR_uA;
          dev_vol.sample_res_gear[ADC_CH_ELVSS_I] = GEAR_uA;
        }

        /* Set sampling gear */
        bsp_select_sample_gear(dev_vol.sample_res_gear);


        // 从ADC_channel中获取通道进行for循环
        for (uint8_t i = 0; i < 3; i++)
        {
          osDelay(1000); // 延时1s，确保通道切换稳定
          POWER_ENHANCE_DEBUG("ADC_channel[%d]: %d\r\n", i, ADC_channel[i]);

          dev_vol.work_channel = ADC_channel[i];

          POWER_ENHANCE_DEBUG("dev_vol.work_channel: %d\r\n", dev_vol.work_channel);

          dev_vol.step_cnt = 6;           // 初始化采样step
          for (uint8_t j = 0; j < 7; j++) // 7次DRAY得到结果
          {
            while (HAL_GPIO_ReadPin(dev_vol.drdy_group, dev_vol.drdy_pin) == GPIO_PIN_RESET);
            bsp_ads1256_irq_handle(&dev_vol); // 处理ADS1256中断
          }

          dev_vol.work_channel = ADC_channel[i];

          IV_data = raw_data_queue_get_data(raw_data_queue_head - 1); // 获取VBAT的最新采样数据
          if (current_frame.cmd == GET_3CH_POWER_CURRENT)
          {
            IV_data = IV_data * 500; 

            if (current_frame.power_name == ELVSS)
            {
              IV_data = -IV_data; // ELVSS电流为负值
              IV_data = IV_data * g_calibration_manager.data.elvss_current_gain + g_calibration_manager.data.elvss_current_offset; // ELVSS电流偏移值
            }
            else if (current_frame.power_name == ELVDD)
            {
              IV_data = IV_data * g_calibration_manager.data.elvdd_current_gain + g_calibration_manager.data.elvdd_current_offset; // ELVDD电流偏移值
            }
            else if (current_frame.power_name == VBAT)
            {
              IV_data = IV_data * g_calibration_manager.data.vbat_current_gain + g_calibration_manager.data.vbat_current_offset; // VBAT电流偏移值
            }
          }
          
          

          POWER_ENHANCE_DEBUG("raw_data_queue_head: %d\r\n", raw_data_queue_head);
          POWER_ENHANCE_DEBUG("IV_data: %f\r\n", IV_data);
          POWER_ENHANCE_DEBUG("raw_data_queue_get_index: %d\r\n", raw_data_queue_get_index(raw_data_queue_head - 1));
          memcpy(&current_frame.value.float_value[i], &IV_data, sizeof(IV_data));
        }
        __enable_irq();
        current_frame.cmd_status = success;
        memcpy(tx_buf, &current_frame, sizeof(current_frame));
        if (current_frame.gear == 1) tx_buf[3] = 0x00;
        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[4]: %f\r\n", *(float *)&tx_buf[4]);
        POWER_ENHANCE_DEBUG("tx_buf[5]: %f\r\n", *(float *)&tx_buf[8]);
        POWER_ENHANCE_DEBUG("tx_buf[6]: %f\r\n", *(float *)&tx_buf[12]);
        break;

      case SET_POWER_VOLTAGE:         // 设定电源电压

        memcpy(&set_power_frame, rx_buf, sizeof(set_power_frame));

        if(set_power_frame.power_name == VBAT)
        {
          VBAT_DISABLE();

          POWER_ENHANCE_DEBUG("target VBAT: %f\r\n", set_power_frame.value.float_value[0]);

          
          set_power_frame.value.float_value[0] = (set_power_frame.value.float_value[0] - g_calibration_manager.data.vbat_set_offset)/g_calibration_manager.data.vbat_set_gain; 
          
          POWER_ENHANCE_DEBUG("vi: %f\r\n", set_power_frame.value.float_value[0]);
          POWER_ENHANCE_DEBUG("vbat_set_offset: %f\r\n", g_calibration_manager.data.vbat_set_offset);
          POWER_ENHANCE_DEBUG("vbat_set_gain: %f\r\n", g_calibration_manager.data.vbat_set_gain);
          
          //save last voltage
          g_calibration_manager.data.vbat_last_voltage = set_power_frame.value.float_value[0];
          calibration_save();
          
          //float to uint16_t
          dac_dev.val[0] = float_to_uint16_round(set_power_frame.value.float_value[0]);
          POWER_ENHANCE_DEBUG("dac_dev.val[0]: %d\r\n", dac_dev.val[0]);
          
          //set vi
          BSP_STATUS ADJ_VBAT_status = bsp_dac_single_voltage_set(&dac_dev, 2, dac_dev.val[0], 0);
          if (ADJ_VBAT_status != BSP_OK)
          {
              POWER_ENHANCE_DEBUG("bsp_dac_single_voltage_set channel 0 VBAT failed\r\n");
          }
          osDelay(500);
          VBAT_ENABLE(); // 重新使能VBAT
        }
        else if(set_power_frame.power_name == ELVDD)
        {
          ELVDD_DISABLE();

          POWER_ENHANCE_DEBUG("target ELVDD: %f\r\n", set_power_frame.value.float_value[0]);
          
          set_power_frame.value.float_value[0] = (set_power_frame.value.float_value[0] - g_calibration_manager.data.elvdd_set_offset)/g_calibration_manager.data.elvdd_set_gain; 
          
          POWER_ENHANCE_DEBUG("vi: %f\r\n", set_power_frame.value.float_value[0]);
          POWER_ENHANCE_DEBUG("elvdd_set_offset: %f\r\n", g_calibration_manager.data.elvdd_set_offset);
          POWER_ENHANCE_DEBUG("elvdd_set_gain: %f\r\n", g_calibration_manager.data.elvdd_set_gain);
          //save last voltage
          g_calibration_manager.data.elvdd_last_voltage = set_power_frame.value.float_value[0];
          calibration_save();
          //float to uint16_t
          dac_dev.val[1] = float_to_uint16_round(set_power_frame.value.float_value[0]);

          //set vi
          BSP_STATUS ADJ_ELVDD_status = bsp_dac_single_voltage_set(&dac_dev, 0, dac_dev.val[1], 0);
          if (ADJ_ELVDD_status != BSP_OK)
          {
              POWER_ENHANCE_DEBUG("bsp_dac_single_voltage_set channel 1 ELVDD failed\r\n");
          }
          osDelay(500);
          ELVDD_ENABLE(); // 重新使能ELVDD
        }
        else if(set_power_frame.power_name == ELVSS)
        {
          ELVSS_DISABLE();

          set_power_frame.value.float_value[0] = -set_power_frame.value.float_value[0]; // ELVSS电压为负值
          POWER_ENHANCE_DEBUG("target ELVSS: %f\r\n", set_power_frame.value.float_value[0]);
          
          set_power_frame.value.float_value[0] = (set_power_frame.value.float_value[0] - g_calibration_manager.data.elvss_set_offset)/g_calibration_manager.data.elvss_set_gain; 
          
          POWER_ENHANCE_DEBUG("vi: %f\r\n", set_power_frame.value.float_value[0]);
          POWER_ENHANCE_DEBUG("elvss_set_offset: %f\r\n", g_calibration_manager.data.elvss_set_offset);
          POWER_ENHANCE_DEBUG("elvss_set_gain: %f\r\n", g_calibration_manager.data.elvss_set_gain);
          //save last voltage
          g_calibration_manager.data.elvss_last_voltage = set_power_frame.value.float_value[0];
          calibration_save();

          //float to uint16_t
          dac_dev.val[2] = float_to_uint16_round(set_power_frame.value.float_value[0]);

          //set vi
          BSP_STATUS ADJ_ELVSS_status = bsp_dac_single_voltage_set(&dac_dev, 1, dac_dev.val[2], 0);
          if (ADJ_ELVSS_status != BSP_OK)
          {
              POWER_ENHANCE_DEBUG("bsp_dac_single_voltage_set channel 2 ELVSS failed\r\n");
          }
          osDelay(500);
          ELVSS_ENABLE(); // 重新使能ELVSS
        }

        memcpy(&power_frame, &set_power_frame, sizeof(set_power_frame));
        power_frame.cmd_status = success;
        memcpy(tx_buf, &power_frame, sizeof(power_frame));
        

        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[4]: %f\r\n", *(float *)&tx_buf[4]);
        POWER_ENHANCE_DEBUG("tx_buf[5]: %f\r\n", *(float *)&tx_buf[8]);
        POWER_ENHANCE_DEBUG("tx_buf[6]: %f\r\n", *(float *)&tx_buf[12]);
        break;
      case FACTORY_SETTING:           // 限流设定
        memcpy(&set_power_frame, rx_buf, sizeof(set_power_frame));
        
        //报警电流=设定电压*5/6（单位A)
        set_power_frame.value.float_value[0] = set_power_frame.value.float_value[0]*5/6;

        POWER_ENHANCE_DEBUG("warn current: %f mA\r\n", set_power_frame.value.float_value[0]);

        // 将电压值转换为uint16_t
        dac_dev.val[3] = float_to_uint16_round(set_power_frame.value.float_value[0]);
        POWER_ENHANCE_DEBUG("Lim_DAP: %d\r\n", dac_dev.val[3]);
        BSP_STATUS Lim_DAP_status = bsp_dac_single_voltage_set(&dac_dev, 3, dac_dev.val[3], 0);
        
        if (Lim_DAP_status != BSP_OK)
        {
          POWER_ENHANCE_DEBUG("bsp_dac_single_voltage_set channel 3 Lim_DAP_status failed\r\n");
        }

        memcpy(tx_buf, &set_power_frame, sizeof(set_power_frame));

        POWER_ENHANCE_DEBUG("tx_buf[0]: 0x%02X\r\n", tx_buf[0]);
        POWER_ENHANCE_DEBUG("tx_buf[1]: 0x%02X\r\n", tx_buf[1]);
        POWER_ENHANCE_DEBUG("tx_buf[2]: 0x%02X\r\n", tx_buf[2]);
        POWER_ENHANCE_DEBUG("tx_buf[3]: 0x%02X\r\n", tx_buf[3]);
        POWER_ENHANCE_DEBUG("tx_buf[4]: %f\r\n", *(float *)&tx_buf[4]);
        POWER_ENHANCE_DEBUG("tx_buf[5]: %f\r\n", *(float *)&tx_buf[8]);
        POWER_ENHANCE_DEBUG("tx_buf[6]: %f\r\n", *(float *)&tx_buf[12]);

        break;
      case POWER_ON_SEQUENCE_SETTING: // 上电时序设定
        memcpy(&power_frame, rx_buf, sizeof(power_frame));
        ELVDD_DISABLE();
        ELVSS_DISABLE();
        VBAT_DISABLE();
        
        dac_dev.val[0] = float_to_uint16_round(g_calibration_manager.data.elvdd_last_voltage);
        dac_dev.val[2] = float_to_uint16_round(g_calibration_manager.data.vbat_last_voltage);
        dac_dev.val[1] = float_to_uint16_round(g_calibration_manager.data.elvss_last_voltage);
        //set vi
        bsp_dac_single_voltage_set(&dac_dev, 2, dac_dev.val[2], 0);
        bsp_dac_single_voltage_set(&dac_dev, 1, dac_dev.val[1], 0);
        bsp_dac_single_voltage_set(&dac_dev, 0, dac_dev.val[0], 0);

        POWER_ENHANCE_DEBUG("VBAT last voltage: %d\r\n", dac_dev.val[2]);
        POWER_ENHANCE_DEBUG("ELVDD last voltage: %d\r\n", dac_dev.val[0]);
        POWER_ENHANCE_DEBUG("ELVSS last voltage: %d\r\n", dac_dev.val[1]);
        osDelay(500);
        if (power_frame.power_name & 0x01) 
        {
          HAL_GPIO_WritePin(VBAT_EN_GPIO_Port, VBAT_EN_Pin, GPIO_PIN_SET);// bit0
          POWER_ENHANCE_DEBUG("VBAT_EN_PIN set\r\n");
        }
        else if (!(power_frame.power_name & 0x01)) 
        {
          HAL_GPIO_WritePin(VBAT_EN_GPIO_Port, VBAT_EN_Pin, GPIO_PIN_RESET);// bit0
          POWER_ENHANCE_DEBUG("VBAT_EN_PIN reset\r\n");
        }
        if (power_frame.power_name & 0x02) 
        {
          HAL_GPIO_WritePin(ELVDD_EN_GPIO_Port, ELVDD_EN_Pin, GPIO_PIN_SET);// bit1
          POWER_ENHANCE_DEBUG("ELVDD_EN_PIN set\r\n");
        }
        else if (!(power_frame.power_name & 0x02))
        {
          HAL_GPIO_WritePin(ELVDD_EN_GPIO_Port, ELVDD_EN_Pin, GPIO_PIN_RESET);// bit1
          POWER_ENHANCE_DEBUG("ELVDD_EN_PIN reset\r\n");
        }
        if (power_frame.power_name & 0x04) 
        {
          HAL_GPIO_WritePin(ELVSS_EN_GPIO_Port, ELVSS_EN_Pin, GPIO_PIN_RESET);// bit2
          POWER_ENHANCE_DEBUG("ELVSS_EN_PIN reset\r\n");
        }
        else if (!(power_frame.power_name & 0x04))
        {
          HAL_GPIO_WritePin(ELVSS_EN_GPIO_Port, ELVSS_EN_Pin, GPIO_PIN_SET);// bit2
          POWER_ENHANCE_DEBUG("ELVSS_EN_PIN set\r\n");
        }
        break;
      default:
        break;
      }
      
      HAL_GPIO_WritePin(I2C_SYNC_GPIO_Port, I2C_SYNC_Pin, GPIO_PIN_SET);
      // 这里和主机握手发送数据
      ret = HAL_I2C_Slave_Receive(&hi2c2, rx_buf, 1, 1000);
      if (ret != HAL_OK)
      {
        POWER_ENHANCE_DEBUG("I2C Handshake error!\r\n");
      }
      ret = HAL_I2C_Slave_Transmit(&hi2c2, tx_buf, 32, 1000);
      if (ret != HAL_OK)
      {
        POWER_ENHANCE_DEBUG("I2C transmit data error!\r\n");
      }
    }
    //TIM2_Stop();
    osDelay(100);
  }
}

void SlaveTxTask(void *argument)
{
  for (;;)
  {
    TIM2_Start();
    if (HAL_I2C_Slave_Transmit(&hi2c2, tx_buf, 33, 1000) != HAL_OK)
    {
      TIM2_Stop();
      HAL_I2C_DeInit(&hi2c2);
      HAL_I2C_Init(&hi2c2);
      TIM2_Start();
      HAL_I2C_Slave_Transmit(&hi2c2, tx_buf, 33, 1000);
      TIM2_Stop();
    }
    TIM2_Stop();
    osDelay(500);
  }
}
#endif

#ifdef I2C_MASTER
// 主机发送任务
void MasterTxTask(void *argument)
{
  for (;;)
  {
    if (osSemaphoreAcquire(i2cSemaphore, I2C_TIMEOUT) == osOK)
    {
      TIM2_Start();
      // 填充发送数据（可根据需求动态生成）
      tx_buf[1]++; // 示例：数据递增
      if (HAL_I2C_Master_Transmit(&hi2c2, SLAVE_ADDR, tx_buf, DATA_SIZE, 1000) != HAL_OK)
      {
        // 错误处理
        printf("I2C transmit error!\r\n");
        HAL_I2C_DeInit(&hi2c2);
        HAL_I2C_Init(&hi2c2);
      }
      TIM2_Stop();
      osSemaphoreRelease(i2cSemaphore);
    }
    osDelay(100); // 每100ms发送一次
  }
}

#endif

/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
void StartDefaultTask(void *argument)
{
  osTimerStart(led_timerHandle, 1000);
  for (;;)
  {
    osDelay(1000);
  }
}

/* led_timer_callback function */
/**
 * @brief  Function implementing the led_timer.
 * @param  argument: Not used
 * @retval None
 */
void led_timer_callback(void *argument)
{
  for (;;)
  {
    bsp_led_on();
    osDelay(100);
    bsp_led_off();
    osDelay(100);
  }
}
/* USER CODE END Application */
