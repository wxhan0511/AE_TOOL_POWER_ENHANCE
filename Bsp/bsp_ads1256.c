//
// Created by 薛斌 on 24-8-16.
//

#include "bsp_ads1256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tgmath.h>

#include "bsp.h"
#include "bsp_dwt.h"
#include "main.h"


#define ADC_DEBUG 1

#define AVG_CNT 1

#define ADC_RATIO (0.596)

#define SINGLE_VOL_CHANGE_GEAR 0

ads1256_dev_t adc_dev = {
    .cs_group = ADC_SPI_CS_GPIO_Port,
    .cs_pin = ADC_SPI_CS_Pin,
    .drdy_group = ADC_DRDY_GPIO_Port,
    .drdy_pin = ADC_DRDY_Pin,
    .cs_control = HAL_GPIO_WritePin,
    .read_reg = bsp_ads1256_read_reg,
    .write_reg = bsp_ads1256_write_reg,
    .read_byte = bsp_ads1256_read_byte,
    .write_byte = bsp_ads1256_write_byte,
    .channel_en = 0,
    .work_mode = NORMAL_MODE,
    .work_channel = 0,
    .sample_res_gear = {0, 0, 0, 0, 0, 0, 0, 0},
    .step_cnt = 1,
    .sample_cnt = 0,
};

#define ADC_DRDY() HAL_GPIO_ReadPin(handle->drdy_group, handle->drdy_pin)

static void bsp_ads1256_wait_drdy(const ads1256_dev_t* handle)
{
    if (handle->work_mode == NORMAL_MODE)
    {
        uint32_t i = 40000000;
        while (ADC_DRDY())
        {
            if (i-- == 0)
            {
                break;
            }
        }
    }
}

BSP_STATUS bsp_ads1256_write_byte(const ads1256_dev_t* handle, uint8_t data)
{
    //dev->ops->cs_control(dev->cs_group,dev->cs_pin,0);
    const HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, &data, 1, 1000);
    //dev->ops->cs_control(dev->cs_group,dev->cs_pin,1);
    if (status != HAL_OK)
    {
        return BSP_ERROR;
    }
    return BSP_OK;
}

BSP_STATUS bsp_ads1256_read_byte(const ads1256_dev_t* handle, uint8_t* data)
{
    //dev->ops->cs_control(dev->cs_group,dev->cs_pin,0);

    const HAL_StatusTypeDef status = HAL_SPI_Receive(&hspi1, data, 1, 1000);
    //dev->ops->cs_control(dev->cs_group,dev->cs_pin,1);
    if (status != HAL_OK)
    {
        return BSP_ERROR;
    }
    return BSP_OK;
}

BSP_STATUS bsp_ads1256_read_reg(const ads1256_dev_t* handle, const uint8_t first_cmd, uint8_t* read_data,
                                const uint8_t reg_num)
{
    uint8_t send_data[2];
    send_data[0] = CMD_RREG | (first_cmd & 0x0f);
    send_data[1] = reg_num - 1;

    //const ads1256_dev_t *dev = (ads1256_dev_t *)handle;
    handle->cs_control(handle->cs_group, handle->cs_pin, 0);

    const HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, send_data, 2, 1000);

    bsp_delay_us(5);

    HAL_SPI_Receive(&hspi1, read_data, reg_num, 1000);
    //HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(&hspi1, send_data,read_data, 3, 1000);

    handle->cs_control(handle->cs_group, handle->cs_pin, 1);

    if (status != HAL_OK)
    {
        printf("！！！！！！！！！！！！！spi1 error \r\n");
        return BSP_ERROR;
    }
    return BSP_OK;
}

BSP_STATUS bsp_ads1256_write_reg(const ads1256_dev_t* handle, const uint8_t first_cmd, const uint8_t* write_data,
                                 const uint8_t reg_num)
{
    uint8_t send_data[reg_num + 2];
    send_data[0] = CMD_WREG | first_cmd & 0x0f;
    send_data[1] = reg_num;
    memcpy(&send_data[2], write_data, reg_num);

    handle->cs_control(handle->cs_group, handle->cs_pin, 0);

    const HAL_StatusTypeDef status = HAL_SPI_Transmit(&hspi1, send_data, 2 + reg_num, 1000);

    handle->cs_control(handle->cs_group, handle->cs_pin, 1);

    if (status != HAL_OK)
    {
        return BSP_ERROR;
    }
    return BSP_OK;
}

void bsp_ads1256_init(const ads1256_dev_t* handle)
{
    uint8_t data[5];
    HAL_GPIO_WritePin(ADC_RESET_GPIO_Port, ADC_RESET_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(ADC_RESET_GPIO_Port, ADC_RESET_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ADC_RESET_GPIO_Port, ADC_RESET_Pin, GPIO_PIN_SET);

    HAL_GPIO_WritePin(handle->cs_group, handle->cs_pin, GPIO_PIN_SET);

    bsp_delay_ms(100);

    bsp_ads1256_wait_drdy(handle);

    handle->cs_control(handle->cs_group, handle->cs_pin, 0);

    handle->write_byte(handle, CMD_SELFCAL);

    handle->cs_control(handle->cs_group, handle->cs_pin, 1);

    bsp_delay_ms(100);

    //wait ready
    bsp_ads1256_wait_drdy(handle);

    data[0] = 0x04;
    data[1] = 0x08;
    data[2] = 0x00;
    data[3] = 0x63;//50sps
    //data[3] = 0x82;//500sps
    data[4] = 0x00;
    handle->write_reg(handle, 0x00, data, 5);

    bsp_delay_ms(100);
}

BSP_STATUS bsp_ads1256_read_data(const ads1256_dev_t* handle, int32_t* val)
{
    uint8_t read_data[3] = {0, 0, 0};
    uint32_t convert_data = 0;
    if (handle == NULL)
    {
        return BSP_ERROR;
    }


    // //wait ready
    // bsp_ads1256_wait_drdy(handle);

    handle->cs_control(handle->cs_group, handle->cs_pin, 0);

    BSP_STATUS status = handle->write_byte(handle, CMD_RDATA);

    bsp_delay_us(7);

    status |= handle->read_byte(handle, &read_data[2]);
    status |= handle->read_byte(handle, &read_data[1]);
    status |= handle->read_byte(handle, &read_data[0]);

    handle->cs_control(handle->cs_group, handle->cs_pin, 1);

    convert_data = (read_data[2] << 16) | (read_data[1] << 8) | read_data[0];
    //
    if (convert_data & 0x800000)
    {
        convert_data += 0xFF000000;
    }

    *val = (int32_t)convert_data;
    //printf("raw data %f ", *val*0.596/1000);
    //printf("vol %f ,cur %f\r\n",*val*0.596,*val*0.596-3766);//3766

    //printf("read data converted %d Vol %f ,Cur %f,0x%x 0x%x 0x%x\n",  convert_data,*val*0.596/1000,(*val*0.596/1000-1344)/10,read_data[0],read_data[1],read_data[2]);
    return status;
}

void bsp_ads1256_config(ADS1256_GAIN gain, ADS1256_SPS sps)
{
    //wait ready
    // bsp_ads1256_wait_drdy(handle);
}

BSP_STATUS bsp_ads1256_read_id(const ads1256_dev_t* handle, uint8_t* id)
{
    uint8_t reg_val = 0;

    //wait ready
    bsp_ads1256_wait_drdy(handle);

    const BSP_STATUS ret = handle->read_reg(handle, REG_STATUS, &reg_val, 1);
    *id = reg_val;
    return ret;
}

/// 设定ADS1256单端采样通道
/// @param handle
/// @param channel 通道 0-7
/// @return
BSP_STATUS bsp_ads1256_set_single_channel(const ads1256_dev_t* handle, const uint8_t channel)
{
    if (channel > 7)
        return BSP_ERROR;

    // //wait ready
    // bsp_ads1256_wait_drdy(handle);

    const uint8_t data = channel << 4 | 0x08;
    const BSP_STATUS status = bsp_ads1256_write_reg(handle, REG_MUX, &data, 1);
    return status;
}

void bsp_ads1256_irq_enable(const ads1256_dev_t* handle)
{
}

void bsp_ads1256_set_sample_channel(ads1256_dev_t* handle, const uint8_t channel_en)
{
    handle->channel_en = channel_en;
}

uint8_t bsp_ads1256_get_sample_channel(const ads1256_dev_t* handle)
{
    return handle->channel_en;
}

void bsp_ads1256_irq_handle(ads1256_dev_t* handle)
{
    if (handle->step_cnt == 0)
    {
        //1、通道选择
        //printf("channel %d \r\n",handle->work_channel);
        bsp_ads1256_set_single_channel(handle, handle->work_channel);
        bsp_delay_us(5);
    }
    else if (handle->step_cnt == 1)
    {
        //2、同步唤醒
        bsp_ads1256_sync_wakeup(handle);
    }
    else if (handle->step_cnt == 2)
    {
        //3、读取数据

        bsp_ads1256_read_data(
            handle, &handle->data_buffer[handle->work_channel][handle->sample_cnt[handle->work_channel]]);
        //printf("%d %d: %d \r\n", handle->work_channel,handle->sample_cnt,handle->data_buffer[handle->work_channel][handle->sample_cnt]);
    }
    else if (handle->step_cnt == 3)
    {
        //4、选择下一个通道
        handle->last_channel = handle->work_channel;
        handle->work_channel += 1;
        while (1)
        {
            if ((handle->channel_en >> handle->work_channel & 0x01) == 1 && handle->work_channel != 8)
            {
                break;
            }
            handle->work_channel += 1;
            if (handle->work_channel == 8)
            {
                handle->work_channel = 0;
            }
        }
    }
    else if (handle->step_cnt == 4)
    {
        //5、结束采样
        handle->sample_cnt[handle->last_channel] += 1;
        if (handle->sample_cnt[handle->last_channel] == AVG_CNT)
        {
            double sum = 0;
            for (uint8_t i = 0; i < AVG_CNT; i++)
            {
                sum += handle->data_buffer[handle->last_channel][i];
                //printf("%d \r\n",handle->data_buffer[handle->last_channel][i]);
            }

            handle->data_buffer_avg[handle->last_channel] = sum / AVG_CNT;
            handle->sample_cnt[handle->last_channel] = 0;
            //printf("channel %d ,vol %f \r\n",handle->last_channel,handle->data_buffer_avg[handle->last_channel]);
        }

    }
    else if(handle->step_cnt == 5)
    {
        //if(handle->vol_en == 1)
        {
            const double raw_data = handle->data_buffer_avg[handle->last_channel]*0.596;
            //const double compare = bsp_adc_vol_convert_64pin(handle->vol_gear,raw_data,handle->single_vol_cali_en);
            //handle->data_buffer_avg[handle->last_channel] = compare;
            //printf("vol raw data %d gear %d ,%f %.3f \r\n",handle->last_channel,handle->vol_gear,raw_data,compare);
        }
    }
    else if(handle->step_cnt == 6)
    {
        handle->step_cnt = 0;
        return;
    }
    handle->step_cnt += 1;
}

uint8_t first_loop_flag[8] = {0};

void bsp_ads1256_sync_wakeup(const ads1256_dev_t* handle)
{
    handle->write_byte(handle, CMD_SYNC);
    bsp_delay_us(5);

    handle->write_byte(handle, CMD_WAKEUP);
    bsp_delay_us(25);
}
