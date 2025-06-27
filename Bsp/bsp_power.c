//
// Created by 17333 on 25-6-26.
//

#include "bsp_power.h"

#include <math.h>

#include "bsp_mcp4728.h"
#include "main.h"

typedef enum
{
    ELVDD,
    ELVSS,
    VBAT,
    LIMITT
}DAC_CHANNEL_NAME;

void bsp_power_elvdd_output_en(const uint8_t en)
{
    HAL_GPIO_WritePin(ELVDD_EN_GPIO_Port,ELVDD_EN_Pin,en);
}

void bsp_power_elvss_output_en(const uint8_t en)
{
    HAL_GPIO_WritePin(ELVSS_EN_GPIO_Port,ELVSS_EN_Pin,en);
}

void bsp_power_vbat_output_en(const uint8_t en)
{
    HAL_GPIO_WritePin(VBAT_EN_GPIO_Port,VBAT_EN_Pin,en);
}

void bsp_power_elvdd_output_at_once(const float vol)
{
    const uint16_t dac_val = floor((18 - 5.733 * vol)*1000);
    bsp_dac_single_voltage_set(&dac_dev,ELVDD,dac_val,0);
}

void bsp_power_elvss_output_at_once(const float vol)
{
    const uint16_t dac_val = floor((18 - 5.733 * vol)*1000);
    bsp_dac_single_voltage_set(&dac_dev,ELVDD,dac_val,0);
}

void bsp_power_vbat_output_at_once(const float vol)
{

}

void bsp_power_elvdd_output(const float vol)
{
    const uint16_t dac_val = floor((18 - 5.733 * vol)*1000);
    bsp_dac_single_voltage_set(&dac_dev,ELVDD,dac_val,1);
}

void bsp_power_elvss_output(const float vol)
{
    const uint16_t dac_val = floor((18 - 5.733 * vol)*1000);
    bsp_dac_single_voltage_set(&dac_dev,ELVDD,dac_val,1);
}

void bsp_power_vbat_output(const float vol)
{

}

void bsp_power_current_limit(const float cur)
{
    const uint16_t dac_val = floor((18 - 5.733 * vol)*1000);
    bsp_dac_single_voltage_set(&dac_dev,LIMITT,dac_val,1);
}