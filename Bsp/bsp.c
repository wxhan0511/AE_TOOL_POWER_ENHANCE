//
// Created by 薛斌 on 24-8-16.
//
#include <bsp.h>
#include <stdio.h>

#include "bsp_dwt.h"
#include "retarget.h"

__attribute__((section( ".fw_name"))) char fw_name[40] = "POWER BOARD APP";
__attribute__((section( ".fw_version"))) uint8_t sw_version[4] = {0, 0, 0, 1};
uint8_t magic_number[4] = {0x12, 0x34, 0xf8, 0x8f};


void bsp_init()
{
    //重定向 printf
    bsp_retarget_init(&huart1);
    printf("------------- bsp init -------------\r\n");

    bsp_init_dwt();

    printf("------------- bsp init finish -------------\r\n");
}
