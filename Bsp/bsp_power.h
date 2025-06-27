//
// Created by 17333 on 25-6-26.
//

#ifndef BSP_POWER_H
#define BSP_POWER_H

#include <bsp.h>

void bsp_power_elvdd_output_en(uint8_t en);

void bsp_power_elvss_output_en(uint8_t en);

void bsp_power_vbat_output_en(uint8_t en);

void bsp_power_elvdd_output_control(float vol);

void bsp_power_elvss_output_control(float vol);

void bsp_power_vbat_output_control(float vol);

#endif //BSP_POWER_H
