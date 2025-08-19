/**
 * @file       bsp.c
 * @brief      BSP Board Support Package Initialization
 * @author     Xue Bin
 * @version    1.0.0
 * @date       2024-08-16
 * @copyright  Copyright (c) 2025 gcoreinc
 * @license    MIT License
 */

/* System header files */
#include <stdio.h>
#include <string.h>

/* HAL library and main configuration */
#include "bsp.h"
#include "main.h"
#include "usart.h"

/* BSP function modules */
#include "bsp_ads1256.h"
#include "bsp_channel_sel.h"
#include "bsp_dwt.h"
#include "bsp_mcp4728.h"
#include "bsp_spi_flash.h"
#include "bsp_calibration.h"

/* Tool modules */
#include "retarget.h"
#include "delay.h"

/* Private function prototypes */
static void bsp_print_version_info(void);
static HAL_StatusTypeDef bsp_init_crc_module(void);
static HAL_StatusTypeDef bsp_init_calibration_system(void);
static HAL_StatusTypeDef bsp_init_adc_system(void);
static HAL_StatusTypeDef bsp_init_dac_system(void);
static void bsp_init_power_control(void);
static void bsp_init_interrupts(void);


/**
 * @brief Firmware name stored in specific section
 * @note Used for firmware identification and version management
 */
__attribute__((section(".fw_name"))) const char fw_name[40] = "POWER BOARD APP v1.0";

/**
 * @brief Software version [Major.Minor.Patch.Build]
 */
__attribute__((section(".fw_version"))) uint8_t sw_version[4] = {1, 0, 0, 1};

/**
 * @brief Hardware name
 */
__attribute__((section(".hw_name"))) const char hw_name[40] = "AE POWER ENHANCEMENT BOARD";

/**
 * @brief Hardware version [Major.Minor.Patch.Build]
 */
__attribute__((section(".hw_version"))) uint8_t hw_version[4] = {1, 0, 0, 1};

/**
 * @brief Magic number for firmware verification
 */
uint8_t magic_number[4] = {0x12, 0x34, 0xf8, 0x8f};



/**
 * @brief BSP Board Support Package Initialization
 * @details Initialize all peripherals and function modules in sequence
 * @retval None
 */
void bsp_init()
{

    bsp_retarget_init(&huart1);

    bsp_init_dwt();

    /* Print system version information */
    bsp_print_version_info();

    MX_CRC_Init();
    HAL_Delay(1000);

     /* Erase chip */
    // bsp_flash_erase_chip();
    // POWER_ENHANCE_INFO("Flash chip erase completed\r\n");
    // calibration_set_defaults();
    // calibration_save();
    calibration_load();

    
    //LIMIT_RESET_Pin给个上升沿
    HAL_GPIO_WritePin(LIMIT_RESET_GPIO_Port, LIMIT_RESET_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LIMIT_RESET_GPIO_Port, LIMIT_RESET_Pin, GPIO_PIN_SET);
    
    //close the power control pins
    ELVSS_DISABLE();
    ELVDD_DISABLE();
    VBAT_DISABLE();

    bsp_init_adc_system();

    bsp_dac_init(&dac_dev);

    dac_dev.val[3] = 1800; // Lim_DAP
    BSP_STATUS Lim_DAP_status = bsp_dac_single_voltage_set(&dac_dev, 3, dac_dev.val[3], 0);


    //
    bsp_dac_single_voltage_set(&dac_dev, 0, 3300, 0);
    bsp_dac_single_voltage_set(&dac_dev, 1, 3300, 0);
    bsp_dac_single_voltage_set(&dac_dev, 2, 3300, 0);
    POWER_ENHANCE_INFO("Lim_DAP initial voltage: %d mV\r\n", dac_dev.val[3]);
    
    POWER_ENHANCE_INFO("------------- bsp init finish -------------\r\n");
}


/**
 * @brief Print system version information
 * @retval None
 */
static void bsp_print_version_info(void)
{
    POWER_ENHANCE_INFO("================================================\r\n");
    POWER_ENHANCE_INFO("AE Power Enhancement Board System Information\r\n");
    POWER_ENHANCE_INFO("================================================\r\n");
    POWER_ENHANCE_INFO("Firmware Name: %s\r\n", fw_name);
    POWER_ENHANCE_INFO("Software Version: %d.%d.%d.%d\r\n", 
                       sw_version[0], sw_version[1], sw_version[2], sw_version[3]);
    POWER_ENHANCE_INFO("Hardware Name: %s\r\n", hw_name);
    POWER_ENHANCE_INFO("Hardware Version: %d.%d.%d.%d\r\n", 
                       hw_version[0], hw_version[1], hw_version[2], hw_version[3]);
    POWER_ENHANCE_INFO("================================================\r\n");
}

/**
 * @brief Initialize ADC system (ADS1256)
 * @retval HAL_StatusTypeDef
 */
static HAL_StatusTypeDef bsp_init_adc_system(void)
{
    /* Configure ADS1256 device parameters */
    dev_vol.work_channel = 0;
    dev_vol.channel_en = 0b1011111; // 采样AIN0,AIN1,AIN2,AIN3，AIN4，AIN6
    dev_vol.auto_change_gear = 0;   /* Disable auto gear change */

    /* Configure ADS1256 gear settings for 8 channels */
    for (uint8_t i = 0; i < 8; i++)
    {
        if (i == 3 || i == 4 || i == 6)
            dev_vol.sample_res_gear[i] = GEAR_mA;
    }

    /* Initialize ADS1256 */
    bsp_ads1256_init(&dev_vol);

    /* Set sampling gear */
    bsp_select_sample_gear(dev_vol.sample_res_gear);

    //ADC_DRDY_Pin:PA3--EXTI3
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    
    POWER_ENHANCE_INFO("------------- bsp init ads1256 finish -------------\r\n");
}

/* Optional: Flash test function (currently disabled) */
#if 0
/**
 * @brief Test SPI Flash read/write/erase operations
 * @retval None
 */
static void bsp_test_spi_flash(void)
{
    POWER_ENHANCE_INFO("Starting SPI Flash test...\r\n");
    
    uint8_t write_data[256] = {0};
    uint8_t read_data[256] = {0};
    
    /* Initialize test data */
    for (uint32_t i = 0; i < 256; i++) {
        write_data[i] = i;
    }
    
    /* Erase chip */
    bsp_flash_erase_chip();
    POWER_ENHANCE_INFO("Flash chip erase completed\r\n");
    
    /* Read 256 bytes from SPI Flash */
    bsp_flash_read(read_data, 0x00000000, 256);
    POWER_ENHANCE_INFO("Flash read completed\r\n");
    
    /* Print read data */
    for (uint32_t i = 0; i < 256; i++) {
        POWER_ENHANCE_INFO("%02X ", read_data[i]);
        if ((i + 1) % 16 == 0) {
            POWER_ENHANCE_INFO("\r\n");
        }
    }
    
    /* Write 256 bytes to SPI Flash */
    POWER_ENHANCE_INFO("Flash write start\r\n");
    BSP_STATUS status = bsp_flash_write(write_data, 0x00000000, 256);
    if (status != BSP_OK) {
        POWER_ENHANCE_ERROR("Flash write failed\r\n");
    } else {
        POWER_ENHANCE_INFO("Flash write succeeded\r\n");
    }
    
    /* Read back and verify */
    bsp_flash_read(read_data, 0x00000000, 256);
    POWER_ENHANCE_INFO("Flash read verification completed\r\n");
    
    /* Print verification data */
    for (uint32_t i = 0; i < 256; i++) {
        POWER_ENHANCE_INFO("%02X ", read_data[i]);
        if ((i + 1) % 16 == 0) {
            POWER_ENHANCE_INFO("\r\n");
        }
    }
}
#endif