/**
 * @file       bsp_calibration.c
 * @brief      calibration
 * @author     wxhan
 * @version    1.0.0
 * @date       2025-08-06
 * @copyright  Copyright (c) 2025 gcoreinc
 * @license    MIT License
 */

#include "bsp_calibration.h"
#include "bsp_spi_flash.h"
#include <string.h>
#include <stdio.h>
#include "main.h"

/* Global variable definition */
calibration_manager_t g_calibration_manager = {0};
CRC_HandleTypeDef hcrc = {0};

/* Internal buffer */
static uint8_t cal_buffer[sizeof(calibration_data_t) + 256]; // Extra space for alignment



/**
 * @brief CRC32 calculation function (using STM32 hardware CRC)
 * @param data Data pointer
 * @param length Data length (bytes)
 * @return CRC32 value
 */
uint32_t calibration_calculate_crc32(uint8_t *data, uint32_t length)
{
    uint32_t crc_value;
    
    // Reset CRC calculator
    __HAL_CRC_DR_RESET(&hcrc);
    // Calculate 4-byte aligned part
    uint32_t word_count = length / 4;
    uint32_t remaining_bytes = length % 4;
    
    if (word_count > 0) {
        crc_value = HAL_CRC_Accumulate(&hcrc, (uint32_t*)data, word_count);
    } else {
        crc_value = hcrc.Instance->DR;
    }
    
    // Handle remaining bytes
    if (remaining_bytes > 0) {
        uint32_t last_word = 0;
        uint8_t *last_bytes = data + (word_count * 4);
        
        for (int i = 0; i < remaining_bytes; i++) {
            last_word |= ((uint32_t)last_bytes[i]) << (i * 8);
        }
        
        // Use HAL function for proper CRC accumulation
        crc_value = HAL_CRC_Accumulate(&hcrc, &last_word, 1);
    }
    
    return crc_value;
}

/**
 * @brief Verify calibration data CRC
 * @param cal_data Calibration data pointer
 * @return HAL_OK: CRC correct, HAL_ERROR: CRC error
 */
HAL_StatusTypeDef calibration_verify_crc(calibration_data_t *cal_data)
{
    uint32_t stored_crc = cal_data->crc32;
    uint32_t calc_crc = calibration_calculate_crc32((uint8_t*)cal_data, 
                                                   sizeof(calibration_data_t) - 5*sizeof(uint32_t));
    
    if (stored_crc == calc_crc) {
        return HAL_OK;
    } else {
        POWER_ENHANCE_INFO("CRC check failed: stored=0x%08lX, calculated=0x%08lX\r\n", stored_crc, calc_crc);
        g_calibration_manager.last_error = CAL_ERROR_CRC;
        return HAL_ERROR;
    }
}

/**
 * @brief Initialize SPI Flash
 * @return HAL status
 */
HAL_StatusTypeDef calibration_flash_init(void)
{
    // Read Flash ID to verify connection
    uint32_t flash_id = bsp_flash_read_id();
    g_calibration_manager.flash_id = flash_id;
    
    POWER_ENHANCE_INFO("Detected Flash ID: 0x%06lX\r\n", flash_id);
    
    // W25Q256JVEQ ID should be 0xEF4019
    if ((flash_id & 0xFFFFFF) == 0xEF4019) {
        POWER_ENHANCE_INFO("W25Q256JVEQ Flash detected successfully\r\n");
        return HAL_OK;
    } else {
        POWER_ENHANCE_INFO("Flash ID mismatch, expected: 0xEF4019, actual: 0x%06lX\r\n", flash_id);
        g_calibration_manager.last_error = CAL_ERROR_FLASH_READ;
        return HAL_ERROR;
    }
}

/**
 * @brief Set default calibration values
 * @return HAL status
 */
HAL_StatusTypeDef calibration_set_defaults(void)
{
    calibration_data_t *cal = &g_calibration_manager.data;

    POWER_ENHANCE_INFO("Setting default calibration values...\r\n");

    // Clear the structure
    memset(cal, 0, sizeof(calibration_data_t));

    // Set header information
    cal->magic = CALIBRATION_MAGIC;
    cal->version = CALIBRATION_VERSION;
    cal->timestamp = HAL_GetTick();

    // Default VBAT calibration parameters
    cal->vbat_set_offset = 18884.6;
    cal->vbat_set_gain = -5.775;
    cal->vbat_read_offset = -66854;
    cal->vbat_read_gain = 2.5f;
    cal->vbat_current_offset = -0.527f;
    cal->vbat_current_gain = 1.0f;

    // Default ELVDD calibration parameters
    cal->elvdd_set_offset = 21802.9556;
    cal->elvdd_set_gain = -6.663;
    cal->elvdd_read_offset = 57760;
    cal->elvdd_read_gain = 2.5f;
    cal->elvdd_current_offset = -1.455f;
    cal->elvdd_current_gain = 1.0f;

    // Default ELVSS calibration parameters
    cal->elvss_set_offset = -18190.0;
    cal->elvss_set_gain = 6.576;
    cal->elvss_read_offset = 413339.95;
    cal->elvss_read_gain = -2.59942946f;
    cal->elvss_current_offset = 0.761f;
    cal->elvss_current_gain = 1.0f;

    // Clear reserved fields
    memset(cal->reserved, 0, sizeof(cal->reserved));

    // Update manager status
    g_calibration_manager.is_loaded = true;
    g_calibration_manager.is_valid = true;
    g_calibration_manager.last_error = CAL_ERROR_NONE;
    return HAL_OK;
}

/**
 * @brief Load calibration data from Flash
 * @return HAL status
 */
HAL_StatusTypeDef calibration_load(void)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    POWER_ENHANCE_INFO("Loading calibration data from Flash...\r\n");
    g_calibration_manager.load_attempts++;
    
    // Read data from Flash to buffer
    bsp_flash_read(cal_buffer, CALIBRATION_MAIN_ADDR, sizeof(calibration_data_t));
    
    // Copy to calibration data structure
    memcpy(cal, cal_buffer, sizeof(calibration_data_t));

    // Check magic number
    if (cal->magic != CALIBRATION_MAGIC) {
        POWER_ENHANCE_INFO("Magic number check failed: 0x%08lX (expected: 0x%08lX)\r\n", 
               cal->magic, CALIBRATION_MAGIC);
        
        if (cal->magic == 0xFFFFFFFF) {
            POWER_ENHANCE_INFO("   Flash area uninitialized, using default values\r\n");
        } else if (cal->magic == 0x00000000) {
            POWER_ENHANCE_INFO("   Flash area cleared, using default values\r\n");
        } else {
            POWER_ENHANCE_INFO("   Data format error, trying backup data\r\n");
            return calibration_restore_from_backup();
        }
        
        g_calibration_manager.last_error = CAL_ERROR_MAGIC;
        return HAL_ERROR;
    }
    
    // Check version compatibility
    if (cal->version > CALIBRATION_MAX_VERSION) {
        POWER_ENHANCE_INFO("Version not compatible: %lu (max supported: %d)\r\n", 
               cal->version, CALIBRATION_MAX_VERSION);
        g_calibration_manager.last_error = CAL_ERROR_VERSION;
        return HAL_ERROR;
    }
    
    // Verify CRC
    if (calibration_verify_crc(cal) != HAL_OK) {
        POWER_ENHANCE_INFO("CRC check failed, trying backup data\r\n");
        return calibration_restore_from_backup();
    }
    
    // Load successful
    g_calibration_manager.is_loaded = true;
    g_calibration_manager.is_valid = true;
    g_calibration_manager.last_error = CAL_ERROR_NONE;
    
    //完善日志输出
    POWER_ENHANCE_INFO("elvss_last_voltage:%f\r\n",g_calibration_manager.data.elvss_last_voltage);
    POWER_ENHANCE_INFO("elvdd_last_voltage:%f\r\n",g_calibration_manager.data.elvdd_last_voltage);
    POWER_ENHANCE_INFO("vbat_last_voltage:%f\r\n",g_calibration_manager.data.vbat_last_voltage);
    POWER_ENHANCE_INFO("Calibration data loaded successfully (version: %lu, timestamp: %lu, CRC: 0x%08lX)\r\n", 
           cal->version, cal->timestamp, cal->crc32);
    
    return HAL_OK;
}

/**
 * @brief Save calibration data to Flash
 * @return HAL status
 */
HAL_StatusTypeDef calibration_save(void)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    POWER_ENHANCE_INFO("Saving calibration data to Flash...\r\n");
    
    // Update timestamp and CRC
    cal->timestamp = HAL_GetTick();
    cal->crc32 = calibration_calculate_crc32((uint8_t*)cal, 
                                            sizeof(calibration_data_t) - 5*sizeof(uint32_t));
    
    // Copy data to buffer
    memcpy(cal_buffer, cal, sizeof(calibration_data_t));
    
    // Write to Flash
    if (!bsp_flash_write(cal_buffer, CALIBRATION_MAIN_ADDR, sizeof(calibration_data_t))) {
        POWER_ENHANCE_INFO(" Flash write failed\r\n");
        g_calibration_manager.last_error = CAL_ERROR_FLASH_WRITE;
        return HAL_ERROR;
    }
    
    // Verify written data
    bsp_flash_read(cal_buffer, CALIBRATION_MAIN_ADDR, sizeof(calibration_data_t));
    if (memcmp(cal_buffer, cal, sizeof(calibration_data_t)) != 0) {
        POWER_ENHANCE_INFO("Flash write verification failed\r\n");
        g_calibration_manager.last_error = CAL_ERROR_FLASH_WRITE;
        return HAL_ERROR;
    }
    
    g_calibration_manager.save_count++;
    POWER_ENHANCE_INFO("Calibration data saved successfully (CRC: 0x%08lX, save count: %lu)\r\n", 
           cal->crc32, g_calibration_manager.save_count);
    
    // Auto create backup
    if (calibration_backup() != HAL_OK) {
        POWER_ENHANCE_INFO("Backup creation failed, but main data saved\r\n");
    }
    
    return HAL_OK;
}

/**
 * @brief Create calibration data backup
 * @return HAL status
 */
HAL_StatusTypeDef calibration_backup(void)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    POWER_ENHANCE_INFO("Creating calibration data backup...\r\n");
    
    // Copy data to buffer
    memcpy(cal_buffer, cal, sizeof(calibration_data_t));
    
    // Write to backup 1
    if (!bsp_flash_write(cal_buffer, CALIBRATION_BACKUP1_ADDR, sizeof(calibration_data_t))) {
        POWER_ENHANCE_INFO("Backup 1 write failed\r\n");
        g_calibration_manager.last_error = CAL_ERROR_BACKUP_FAILED;
        return HAL_ERROR;
    }
    return HAL_OK;
}

/**
 * @brief Restore calibration data from backup
 * @return HAL status
 */
HAL_StatusTypeDef calibration_restore_from_backup(void)
{
    calibration_data_t temp_cal;
    calibration_data_t *cal = &g_calibration_manager.data;
    
    POWER_ENHANCE_INFO(" Restoring calibration data from backup...\r\n");
    
    // Try backup 1
    bsp_flash_read(cal_buffer, CALIBRATION_BACKUP1_ADDR, sizeof(calibration_data_t));
    memcpy(&temp_cal, cal_buffer, sizeof(calibration_data_t));
    
    if (temp_cal.magic == CALIBRATION_MAGIC && calibration_verify_crc(&temp_cal) == HAL_OK) {
        POWER_ENHANCE_INFO(" Restored successfully from backup 1\r\n");
        memcpy(cal, &temp_cal, sizeof(calibration_data_t));
        g_calibration_manager.is_loaded = true;
        g_calibration_manager.is_valid = true;
        
        // Restore main data
        return calibration_save();
    }
    
    // All backups failed, use default values
    POWER_ENHANCE_INFO(" All backup data corrupted, using default values\r\n");
    calibration_set_defaults();
    return calibration_save();
}

/**
 * @brief Factory reset
 * @return HAL status
 */
HAL_StatusTypeDef calibration_factory_reset(void)
{
    POWER_ENHANCE_INFO("Performing factory reset...\r\n");
    
    // Erase main data area
    bsp_flash_erase_sector(CALIBRATION_MAIN_ADDR);
    
    // Erase backup area
    bsp_flash_erase_sector(CALIBRATION_BACKUP1_ADDR);
    
    // Set default values and save
    calibration_set_defaults();
    return calibration_save();
}

/**
 * @brief Initialize calibration data system
 * @return HAL status
 */
HAL_StatusTypeDef calibration_init(void)
{
    POWER_ENHANCE_INFO("🚀 Initializing calibration data system...\r\n");
    
    // Initialize manager
    memset(&g_calibration_manager, 0, sizeof(calibration_manager_t));
    
    // Initialize Flash
    if (calibration_flash_init() != HAL_OK) {
        POWER_ENHANCE_INFO("Flash initialization failed\r\n");
        return HAL_ERROR;
    }
    
    // Try to load data from Flash
    if (calibration_load() == HAL_OK) {
        POWER_ENHANCE_INFO("Calibration data system initialized successfully\r\n");
        return HAL_OK;
    }
    
    // Load failed, use default values
    POWER_ENHANCE_INFO("Unable to load valid calibration data, using default values\r\n");
    calibration_set_defaults();
    
    // Save default values to Flash
    if (calibration_save() == HAL_OK) {
        POWER_ENHANCE_INFO("Default calibration data saved to Flash\r\n");
    }
    
    return HAL_OK;
}

/**
 * @brief Get calibration data pointer
 * @return Calibration data pointer, NULL if invalid
 */
calibration_data_t* calibration_get_data(void)
{
    if (g_calibration_manager.is_valid) {
        return &g_calibration_manager.data;
    }
    return NULL;
}

/**
 * @brief Check if calibration data is valid
 * @return true: valid, false: invalid
 */
bool calibration_is_valid(void)
{
    return g_calibration_manager.is_valid;
}

/**
 * @brief Update VBAT set calibration parameters
 */
HAL_StatusTypeDef calibration_update_vbat_set(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    cal->vbat_set_offset = offset;
    cal->vbat_set_gain = gain;
    cal->version++;
    
    POWER_ENHANCE_INFO("Update VBAT set calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

/**
 * @brief Update VBAT read calibration parameters
 */
HAL_StatusTypeDef calibration_update_vbat_read(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    cal->vbat_read_offset = offset;
    cal->vbat_read_gain = gain;
    cal->version++;
    
    POWER_ENHANCE_INFO("Update VBAT read calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

/**
 * @brief Update VBAT current calibration parameters
 */
HAL_StatusTypeDef calibration_update_vbat_current(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    
    cal->vbat_current_offset = offset;
    cal->vbat_current_gain = gain;
    cal->version++;
    
    POWER_ENHANCE_INFO("Update VBAT current calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

// Other parameter update functions...
HAL_StatusTypeDef calibration_update_elvdd_set(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvdd_set_offset = offset;
    cal->elvdd_set_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVDD set calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

HAL_StatusTypeDef calibration_update_elvdd_read(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvdd_read_offset = offset;
    cal->elvdd_read_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVDD read calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

HAL_StatusTypeDef calibration_update_elvdd_current(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvdd_current_offset = offset;
    cal->elvdd_current_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVDD current calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

HAL_StatusTypeDef calibration_update_elvss_set(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvss_set_offset = offset;
    cal->elvss_set_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVSS set calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

HAL_StatusTypeDef calibration_update_elvss_read(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvss_read_offset = offset;
    cal->elvss_read_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVSS read calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

HAL_StatusTypeDef calibration_update_elvss_current(float offset, float gain)
{
    calibration_data_t *cal = &g_calibration_manager.data;
    cal->elvss_current_offset = offset;
    cal->elvss_current_gain = gain;
    cal->version++;
    POWER_ENHANCE_INFO("Update ELVSS current calibration: offset=%.6f, gain=%.6f\r\n", offset, gain);
    return calibration_save();
}

/**
 * @brief Print calibration info
 */
void calibration_print_info(void)
{
    calibration_data_t *cal = calibration_get_data();
    
    POWER_ENHANCE_INFO("\r\n=== Calibration Data Info ===\r\n");
    
    if (!cal) {
        POWER_ENHANCE_INFO("Calibration data invalid\r\n");
        return;
    }
    
    POWER_ENHANCE_INFO("Flash ID: 0x%06lX\r\n", g_calibration_manager.flash_id);
    POWER_ENHANCE_INFO("Magic: 0x%08lX\r\n", cal->magic);
    POWER_ENHANCE_INFO("Version: %lu\r\n", cal->version);
    POWER_ENHANCE_INFO("Timestamp: %lu\r\n", cal->timestamp);
    POWER_ENHANCE_INFO("CRC32: 0x%08lX\r\n", cal->crc32);
    
    POWER_ENHANCE_INFO("\r\n--- VBAT Calibration Parameters ---\r\n");
    POWER_ENHANCE_INFO("Set - Offset: %.6f, Gain: %.6f\r\n", cal->vbat_set_offset, cal->vbat_set_gain);
    POWER_ENHANCE_INFO("Read - Offset: %.6f, Gain: %.6f\r\n", cal->vbat_read_offset, cal->vbat_read_gain);
    POWER_ENHANCE_INFO("Current - Offset: %.6f, Gain: %.6f\r\n", cal->vbat_current_offset, cal->vbat_current_gain);
    
    POWER_ENHANCE_INFO("\r\n--- ELVDD Calibration Parameters ---\r\n");
    POWER_ENHANCE_INFO("Set - Offset: %.6f, Gain: %.6f\r\n", cal->elvdd_set_offset, cal->elvdd_set_gain);
    POWER_ENHANCE_INFO("Read - Offset: %.6f, Gain: %.6f\r\n", cal->elvdd_read_offset, cal->elvdd_read_gain);
    POWER_ENHANCE_INFO("Current - Offset: %.6f, Gain: %.6f\r\n", cal->elvdd_current_offset, cal->elvdd_current_gain);
    
    POWER_ENHANCE_INFO("\r\n--- ELVSS Calibration Parameters ---\r\n");
    POWER_ENHANCE_INFO("Set - Offset: %.6f, Gain: %.6f\r\n", cal->elvss_set_offset, cal->elvss_set_gain);
    POWER_ENHANCE_INFO("Read - Offset: %.6f, Gain: %.6f\r\n", cal->elvss_read_offset, cal->elvss_read_gain);
    POWER_ENHANCE_INFO("Current - Offset: %.6f, Gain: %.6f\r\n", cal->elvss_current_offset, cal->elvss_current_gain);
    
    POWER_ENHANCE_INFO("\r\n--- Manager Status ---\r\n");
    POWER_ENHANCE_INFO("Loaded: %s\r\n", g_calibration_manager.is_loaded ? "Yes" : "No");
    POWER_ENHANCE_INFO("Valid: %s\r\n", g_calibration_manager.is_valid ? "Yes" : "No");
    POWER_ENHANCE_INFO("Load attempts: %lu\r\n", g_calibration_manager.load_attempts);
    POWER_ENHANCE_INFO("Save count: %lu\r\n", g_calibration_manager.save_count);
    POWER_ENHANCE_INFO("Last error: 0x%02lX\r\n", g_calibration_manager.last_error);
    
    POWER_ENHANCE_INFO("\r\n--- Flash Address Map ---\r\n");
    POWER_ENHANCE_INFO("Main data: 0x%08X\r\n", CALIBRATION_MAIN_ADDR);
    POWER_ENHANCE_INFO("Backup1:   0x%08X\r\n", CALIBRATION_BACKUP1_ADDR);
}
/**
 * @brief Dump Flash data (for debugging)
 */
void calibration_dump_data(uint32_t addr, uint32_t size)
{
    if (size > sizeof(cal_buffer)) {
        size = sizeof(cal_buffer);
    }
    
    bsp_flash_read(cal_buffer, addr, size);
    
    POWER_ENHANCE_INFO("\r\n=== Flash Data Dump (Addr: 0x%08lX, Size: %lu) ===\r\n", addr, size);
    
    for (uint32_t i = 0; i < size; i++) {
        if (i % 16 == 0) {
            POWER_ENHANCE_INFO("\r\n%08lX: ", addr + i);
        }
        POWER_ENHANCE_INFO("%02X ", cal_buffer[i]);
    }
    POWER_ENHANCE_INFO("\r\n");
}

/**
 * @brief CRC function test
 */
void calibration_test_crc(void)
{
    POWER_ENHANCE_INFO("\r\n=== CRC Function Test ===\r\n");
    
    // Test data
    uint8_t test_data[] = "Hello W25Q256 Calibration!";
    uint32_t test_len = strlen((char*)test_data);
    
    uint32_t crc = calibration_calculate_crc32(test_data, test_len);
    POWER_ENHANCE_INFO("Test data: %s\r\n", test_data);
    POWER_ENHANCE_INFO("CRC32: 0x%08lX\r\n", crc);
    
    // Test calibration data CRC
    calibration_data_t *cal = calibration_get_data();
    if (cal) {
        uint32_t calc_crc = calibration_calculate_crc32((uint8_t*)cal, 
                                                       sizeof(calibration_data_t) - sizeof(uint32_t));
        POWER_ENHANCE_INFO("Calibration data stored CRC: 0x%08lX\r\n", cal->crc32);
        POWER_ENHANCE_INFO("Calibration data calculated CRC: 0x%08lX\r\n", calc_crc);
        POWER_ENHANCE_INFO("CRC check: %s\r\n", (calc_crc == cal->crc32) ? " Pass" : "Fail");
    }
}

/**
 * @brief CRC外设初始化
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef MX_CRC_Init(void)
{
    __HAL_RCC_CRC_CLK_ENABLE();
    POWER_ENHANCE_INFO("CRC init...\r\n");
    
    /* CRC外设配置 */
    hcrc.Instance = CRC;
    
    /* 调用HAL初始化，会自动调用HAL_CRC_MspInit */
    if (HAL_CRC_Init(&hcrc) != HAL_OK)
    {
        POWER_ENHANCE_INFO("CRC init fail\r\n");
        return HAL_ERROR;
    }
    
    POWER_ENHANCE_INFO("CRC init success\r\n");
    return HAL_OK;
}
