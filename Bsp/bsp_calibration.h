#ifndef __BSP_CALIBRATION_H
#define __BSP_CALIBRATION_H

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include "bsp_spi_flash.h"

/* 校准数据魔数和版本 */
#define CALIBRATION_MAGIC           0x505745FF  // "PWEC" - Power Enhancement Calibration
#define CALIBRATION_VERSION         1
#define CALIBRATION_MAX_VERSION     10

/* W25Q256JVEQ存储地址配置 */
#define W25Q256_CALIBRATION_START   0x00400000    // 校准数据区起始地址 (3MB位置)
#define CALIBRATION_MAIN_ADDR       (W25Q256_CALIBRATION_START + 0x0000)     // 主校准数据
#define CALIBRATION_BACKUP1_ADDR    (W25Q256_CALIBRATION_START + 0x1000)     // 备份 (4KB后)

//#define FIRST_EDITION

/* 扇区大小定义 */
#define CALIBRATION_SECTOR_SIZE     4096        // W25Q256扇区大小 4KB

/**
 * @brief 电源增强板校准数据结构体
 */
typedef struct
{
    uint32_t magic;                 // 魔数标识: 0x50574543
    uint32_t version;               // 版本号
    uint32_t timestamp;             // 校准时间戳
    
    // VBAT校准参数
    float vbat_set_offset;          // VBAT设置偏移校准值
    float vbat_set_gain;            // VBAT设置增益校准值
    float vbat_read_offset;         // VBAT读取偏移校准值
    float vbat_read_gain;           // VBAT读取增益校准值
    float vbat_current_offset;      // VBAT电流偏移校准值
    float vbat_current_gain;        // VBAT电流增益校准值
    
    // ELVDD校准参数
    float elvdd_set_offset;         // ELVDD设置偏移校准值
    float elvdd_set_gain;           // ELVDD设置增益校准值
    float elvdd_read_offset;        // ELVDD读取偏移校准值
    float elvdd_read_gain;          // ELVDD读取增益校准值
    float elvdd_current_offset;     // ELVDD电流偏移校准值
    float elvdd_current_gain;       // ELVDD电流增益校准值
    
    // ELVSS校准参数
    float elvss_set_offset;         // ELVSS设置偏移校准值
    float elvss_set_gain;           // ELVSS设置增益校准值
    float elvss_read_offset;        // ELVSS读取偏移校准值
    float elvss_read_gain;          // ELVSS读取增益校准值
    float elvss_current_offset;     // ELVSS电流偏移校准值
    float elvss_current_gain;       // ELVSS电流增益校准值

    float elvss_last_voltage;       
    float vbat_last_voltage;       
    float elvdd_last_voltage;       
    
    uint32_t reserved[4];           // 保留字段（用于扩展）
    uint32_t crc32;                 // CRC32校验值（必须放在最后）
} __attribute__((packed)) calibration_data_t;

/**
 * @brief 校准数据管理器
 */
typedef struct {
    calibration_data_t data;        // 校准数据
    bool is_loaded;                 // 是否已加载
    bool is_valid;                  // 数据是否有效
    uint32_t load_attempts;         // 加载尝试次数
    uint32_t save_count;            // 保存次数
    uint32_t last_error;            // 最后一次错误码
    uint32_t flash_id;              // Flash ID
} calibration_manager_t;

/* 错误代码定义 */
#define CAL_ERROR_NONE              0x00
#define CAL_ERROR_MAGIC             0x01
#define CAL_ERROR_VERSION           0x02
#define CAL_ERROR_CRC               0x03
#define CAL_ERROR_FLASH_READ        0x04
#define CAL_ERROR_FLASH_WRITE       0x05
#define CAL_ERROR_FLASH_ERASE       0x06
#define CAL_ERROR_BACKUP_FAILED     0x07

/* 全局变量声明 */
extern calibration_manager_t g_calibration_manager;
extern CRC_HandleTypeDef hcrc;

/* 函数声明 */
HAL_StatusTypeDef calibration_init(void);
HAL_StatusTypeDef calibration_load(void);
HAL_StatusTypeDef calibration_save(void);
HAL_StatusTypeDef calibration_backup(void);
HAL_StatusTypeDef calibration_restore_from_backup(void);
HAL_StatusTypeDef calibration_set_defaults(void);
HAL_StatusTypeDef calibration_factory_reset(void);

// CRC计算函数
uint32_t calibration_calculate_crc32(uint8_t *data, uint32_t length);
HAL_StatusTypeDef calibration_verify_crc(calibration_data_t *cal_data);

// 数据访问函数
calibration_data_t* calibration_get_data(void);
bool calibration_is_valid(void);

// 参数设置函数
HAL_StatusTypeDef calibration_update_vbat_set(float offset, float gain);
HAL_StatusTypeDef calibration_update_vbat_read(float offset, float gain);
HAL_StatusTypeDef calibration_update_vbat_current(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvdd_set(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvdd_read(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvdd_current(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvss_set(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvss_read(float offset, float gain);
HAL_StatusTypeDef calibration_update_elvss_current(float offset, float gain);

// Flash操作函数
HAL_StatusTypeDef calibration_flash_init(void);


// 调试函数
void calibration_print_info(void);
void calibration_test_crc(void);
void calibration_dump_data(uint32_t addr, uint32_t size);


HAL_StatusTypeDef MX_CRC_Init(void);
#endif /* __BSP_CALIBRATION_H */