//
// Created by 薛斌 on 24-8-21.
//

#include "bsp_mcp4728.h"

#include <stdio.h>
#include <stdlib.h>
#include <tgmath.h>

#include "bsp_dwt.h"


i2c_dev_t i2c_bus_1 = {
    .handle = &hi2c1,
    .dev_addr = 0xc0,
};

dac_dev_t dac_dev = {
    .i2c_bus = &i2c_bus_1,
    .pd = {0,0,0,0},
    .vref = {0x01,0x01,0x01,0x01},
    .gain = {MCP4728_GAIN_2,MCP4728_GAIN_2,MCP4728_GAIN_2,MCP4728_GAIN_2},
    .val = {1500,1500,1500,1500}
};

/// dac初始化配置默认电压
/// @param dev dac设备结构体
void bsp_dac_init(dac_dev_t *dev)
{
    bsp_dac_single_voltage_set(dev,0,dev->val[0],0);
    HAL_Delay(10);
    bsp_dac_single_voltage_set(dev,1,dev->val[1],0);
    HAL_Delay(10);
    bsp_dac_single_voltage_set(dev,2,dev->val[2],0);
    HAL_Delay(10);
    bsp_dac_single_voltage_set(dev,3,dev->val[3],0);
}

/// dac单路电压设定
/// @param dev dac设备结构体
/// @param channel 0-3
/// @param voltage mV
/// @param en 0:立即生效 1：重启生效
/// @return 0: BSP_OK 1: BSP_ERROR
BSP_STATUS bsp_dac_single_voltage_set(dac_dev_t* dev, const uint8_t channel, const uint16_t voltage, const uint8_t en)
{
    uint8_t buf[3];
    dev->val[channel] = voltage;
    buf[0] = MCP4728_SINGLE_WRITE | (channel << 1) | en; // Command and channel
    buf[1] = dev->val[channel] >> 8 | dev->vref[channel] << 7 | dev->gain[channel] << 4 | dev->pd[channel] << 5;
    buf[2] = dev->val[channel] & 0xFF; // Lower 8 bits of the 12-bit DAC value

    const HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(
        dev->i2c_bus->handle, dev->i2c_bus->dev_addr, buf, 3, 1000);
    if (status != HAL_OK)
    {
        printf("I2C transmit failed %d \r\n", status);
        return BSP_ERROR;
    }
    bsp_delay_ms(10);
    return BSP_OK;
}

/// dac多路电压设定
/// @param dev dac设备结构体
/// @return 0: BSP_OK 1: BSP_ERROR
BSP_STATUS bsp_dac_multi_voltage_set(const dac_dev_t* dev) {
    uint8_t buf[12];
    uint8_t buf_index = 0;
    for (uint8_t i = 0; i < 4; i++) {
        const uint8_t pd = 0;
        buf[buf_index++] = MCP4728_MULTI_WRITE | (i << 1);
        buf[buf_index++] = dev->val[i] >> 8 | dev->vref[i] << 7 | dev->gain[i] << 4 | dev->pd[i] << 5;
        buf[buf_index++] = dev->val[i] & 0xFF; // Lower 8 bits of the 12-bit DAC value
    }

    const HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(
        dev->i2c_bus->handle, dev->i2c_bus->dev_addr, buf, buf_index, HAL_MAX_DELAY);
    if (status != HAL_OK)
    {
        printf("I2C transmit failed %d \r\n", status);
        return BSP_ERROR;
    }
    bsp_delay_ms(10);
    return BSP_OK;
}