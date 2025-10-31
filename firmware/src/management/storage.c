#include "management/storage.h"
#include "core/terminal_info.h"
#include <zephyr/fs/nvs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <errno.h>
#include <string.h>

LOG_MODULE_REGISTER(storage, LOG_LEVEL_INF);

// ============================================================================
// PRIVATE CONSTANTS AND TYPES
// ============================================================================

#define STORAGE_MAX_RETRIES 3
#define STORAGE_VERIFY_RETRIES 3
#define STORAGE_VERIFY_DELAY_MS 50  // Delay after write before verify to allow flash to settle

// ============================================================================
// PRIVATE VARIABLES
// ============================================================================

static struct nvs_fs fs;
static bool storage_initialized = false;
static storage_stats_t storage_stats = {0};

// ============================================================================
// PRIVATE FUNCTION DECLARATIONS
// ============================================================================

static storage_result_t storage_verify_data(storage_key_t key, const void *data, size_t size);
static storage_result_t storage_retry_write(storage_key_t key, const void *data, size_t size);
static void storage_update_stats_write(bool success);
static void storage_update_stats_read(bool success);
static storage_result_t convert_nvs_error(int nvs_error);
static storage_result_t storage_deinit(void);

// ============================================================================
// CORE STORAGE FUNCTIONS
// ============================================================================

storage_result_t storage_init(void)
{
    int ret;
    const struct flash_area *fa;

    if (storage_initialized) {
        LOG_WRN("Storage: Already initialized");
        return STORAGE_SUCCESS;
    }

    // Reset statistics
    memset(&storage_stats, 0, sizeof(storage_stats_t));

    // Get the flash area for the storage partition from the devicetree
    ret = flash_area_open(FLASH_AREA_ID(storage), &fa);
    if (ret < 0) {
        LOG_ERR("Storage: FLASH AREA FAILED (%d: %s)", ret, 
                ret == -ENOENT ? "NOT FOUND" : 
                ret == -EINVAL ? "INVALID" : 
                ret == -ENODEV ? "NO DEVICE" : "UNKNOWN");
        storage_update_stats_write(false);
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    // Initialize the NVS filesystem struct
    fs.flash_device = fa->fa_dev;
    if (!device_is_ready(fs.flash_device)) {
        LOG_ERR("Storage: FLASH DEVICE NOT READY");
        storage_update_stats_write(false);
        return STORAGE_ERROR_NOT_INITIALIZED;
    }
    fs.offset = fa->fa_off;

    struct flash_pages_info info;
    ret = flash_get_page_info_by_offs(fs.flash_device, fs.offset, &info);
    if (ret) {
        LOG_ERR("Storage: PAGE INFO FAILED (%d: %s)", ret,
                ret == -EINVAL ? "INVALID OFFSET" :
                ret == -ENODEV ? "NO DEVICE" : "UNKNOWN");
        storage_update_stats_write(false);
        return STORAGE_ERROR_NOT_INITIALIZED;
    }
    fs.sector_size = info.size;
    fs.sector_count = fa->fa_size / fs.sector_size;

    // Mount the NVS filesystem
    ret = nvs_mount(&fs);
    if (ret < 0) {
        LOG_ERR("Storage: MOUNT FAILED (%d: %s)", ret,
                ret == -ENODEV ? "NO DEVICE" :
                ret == -EINVAL ? "INVALID PARAMS" :
                ret == -ENOMEM ? "NO MEMORY" : "UNKNOWN");
        storage_update_stats_write(false);
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    // Update statistics
    storage_stats.total_sectors = fs.sector_count;
    storage_stats.sector_size = fs.sector_size;
    storage_initialized = true;

    LOG_INF("Storage: OK (sectors: %d, size: %d)", fs.sector_count, fs.sector_size);
    return STORAGE_SUCCESS;
}

static storage_result_t storage_deinit(void)
{
    if (!storage_initialized) {
        return STORAGE_SUCCESS;
    }

    // Clear the filesystem structure
    memset(&fs, 0, sizeof(struct nvs_fs));
    storage_initialized = false;
    
    LOG_INF("Storage: Deinitialized");
    return STORAGE_SUCCESS;
}

// ============================================================================
// GENERIC DATA STORAGE FUNCTIONS
// ============================================================================

storage_result_t storage_write(storage_key_t key, const void *data, size_t size, bool verify)
{
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    if (!data || size == 0) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    // Clean write - delete key first to avoid corruption
    nvs_delete(&fs, key);
    
    // Write data
    int ret = nvs_write(&fs, key, data, size);
    
    if (ret != (int)size) {
        LOG_ERR("Storage: WRITE FAILED key=0x%04X size=%zu ret=%d", key, size, ret);
        storage_update_stats_write(false);
        
        // Retry with reinitialization
        storage_result_t retry_result = storage_retry_write(key, data, size);
        if (retry_result != STORAGE_SUCCESS) {
            return retry_result;
        }
    } else {
        storage_update_stats_write(true);
    }

    // Verify data if requested
    if (verify) {
        // Allow flash to settle before verification
        k_sleep(K_MSEC(STORAGE_VERIFY_DELAY_MS));
        
        // Retry verification multiple times if it fails
        storage_result_t verify_result = STORAGE_ERROR_VERIFY_FAILED;
        for (int verify_attempt = 0; verify_attempt < STORAGE_VERIFY_RETRIES; verify_attempt++) {
            verify_result = storage_verify_data(key, data, size);
            if (verify_result == STORAGE_SUCCESS) {
                break;
            }
            
            if (verify_attempt < STORAGE_VERIFY_RETRIES - 1) {
                LOG_WRN("Storage: VERIFY FAILED key=0x%04X attempt=%d/%d, retrying write+verify", 
                        key, verify_attempt + 1, STORAGE_VERIFY_RETRIES);
                
                // Retry entire write+verify cycle
                k_sleep(K_MSEC(100)); // Brief delay before retry
                
                nvs_delete(&fs, key);
                ret = nvs_write(&fs, key, data, size);
                if (ret != (int)size) {
                    LOG_ERR("Storage: RETRY WRITE FAILED key=0x%04X ret=%d", key, ret);
                    continue;
                }
                
                k_sleep(K_MSEC(STORAGE_VERIFY_DELAY_MS));
            }
        }
        
        if (verify_result != STORAGE_SUCCESS) {
            LOG_ERR("Storage: VERIFY FAILED key=0x%04X after %d attempts", key, STORAGE_VERIFY_RETRIES);
            return verify_result;
        }
    }

    LOG_DBG("Storage: WRITE OK key=0x%04X size=%zu", key, size);
    return STORAGE_SUCCESS;
}

storage_result_t storage_read(storage_key_t key, void *data, size_t size, size_t *bytes_read)
{
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    if (!data || size == 0) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    ssize_t ret = nvs_read(&fs, key, data, size);
    
    if (ret < 0) {
        LOG_DBG("Storage: READ FAILED key=0x%04X ret=%zd", key, ret);
        storage_update_stats_read(false);
        return convert_nvs_error(ret);
    }

    if (bytes_read) {
        *bytes_read = (size_t)ret;
    }

    storage_update_stats_read(true);
    LOG_DBG("Storage: READ OK key=0x%04X size=%zd", key, ret);
    return STORAGE_SUCCESS;
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

storage_result_t storage_reinit(void)
{
    LOG_INF("Storage: REINITIALIZING");
    
    // Clear and reinitialize
    storage_deinit();
    return storage_init();
}

storage_result_t storage_erase_all(void)
{
    const struct flash_area *fa;
    int ret;

    if (!storage_initialized) {
        LOG_ERR("Storage: Cannot erase - not initialized");
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    // Deinitialize storage first
    storage_deinit();

    // Get the flash area for the storage partition
    ret = flash_area_open(FLASH_AREA_ID(storage), &fa);
    if (ret < 0) {
        LOG_ERR("Storage: FLASH AREA OPEN FAILED (%d)", ret);
        // Try to reinit even if erase failed
        storage_init();
        return STORAGE_ERROR_IO;
    }

    // Erase the entire storage partition
    ret = flash_area_erase(fa, 0, fa->fa_size);
    if (ret < 0) {
        LOG_ERR("Storage: FLASH ERASE FAILED (%d)", ret);
        flash_area_close(fa);
        // Try to reinit even if erase failed
        storage_init();
        return STORAGE_ERROR_IO;
    }

    LOG_INF("Storage: Partition erased (%d bytes)", fa->fa_size);
    flash_area_close(fa);

    // Reinitialize storage
    ret = storage_init();
    if (ret != STORAGE_SUCCESS) {
        LOG_ERR("Storage: Reinit failed after erase");
        return ret;
    }

    return STORAGE_SUCCESS;
}


// ============================================================================
// PRIVATE HELPER FUNCTIONS
// ============================================================================

static storage_result_t storage_verify_data(storage_key_t key, const void *data, size_t size)
{
    uint8_t *verify_buffer = k_malloc(size);
    if (!verify_buffer) {
        LOG_ERR("Storage: VERIFY ALLOC FAILED key=0x%04X size=%zu", key, size);
        return STORAGE_ERROR_IO;
    }

    ssize_t bytes_read = nvs_read(&fs, key, verify_buffer, size);
    if (bytes_read != (ssize_t)size) {
        LOG_ERR("Storage: VERIFY READ FAILED key=0x%04X expected=%zu got=%zd", key, size, bytes_read);
        k_free(verify_buffer);
        return STORAGE_ERROR_VERIFY_FAILED;
    }

    bool matches = (memcmp(data, verify_buffer, size) == 0);
    
    if (!matches) {
        LOG_ERR("Storage: VERIFY MISMATCH key=0x%04X size=%zu", key, size);
        // Log first few bytes for debugging (safely handle any size)
        if (size >= 1) {
            uint8_t exp1 = ((const uint8_t *)data)[0];
            uint8_t got1 = verify_buffer[0];
            uint8_t exp2 = (size >= 2) ? ((const uint8_t *)data)[1] : 0;
            uint8_t got2 = (size >= 2) ? verify_buffer[1] : 0;
            uint8_t exp3 = (size >= 3) ? ((const uint8_t *)data)[2] : 0;
            uint8_t got3 = (size >= 3) ? verify_buffer[2] : 0;
            uint8_t exp4 = (size >= 4) ? ((const uint8_t *)data)[3] : 0;
            uint8_t got4 = (size >= 4) ? verify_buffer[3] : 0;
            LOG_ERR("Storage: Expected: %02X %02X %02X %02X", exp1, exp2, exp3, exp4);
            LOG_ERR("Storage: Got:      %02X %02X %02X %02X", got1, got2, got3, got4);
        }
    }
    
    k_free(verify_buffer);
    
    return matches ? STORAGE_SUCCESS : STORAGE_ERROR_VERIFY_FAILED;
}

static storage_result_t storage_retry_write(storage_key_t key, const void *data, size_t size)
{
    for (int attempt = 0; attempt < STORAGE_MAX_RETRIES; attempt++) {
        LOG_WRN("Storage: RETRY WRITE %d/%d key=0x%04X", attempt + 1, STORAGE_MAX_RETRIES, key);
        
        storage_result_t reinit_result = storage_reinit();
        if (reinit_result != STORAGE_SUCCESS) {
            LOG_ERR("Storage: REINIT FAILED in retry, attempt %d/%d", attempt + 1, STORAGE_MAX_RETRIES);
            k_sleep(K_MSEC(100)); // Delay before next retry
            continue;
        }

        nvs_delete(&fs, key);
        int ret = nvs_write(&fs, key, data, size);
        
        if (ret == (int)size) {
            storage_update_stats_write(true);
            LOG_INF("Storage: RETRY WRITE SUCCESS key=0x%04X", key);
            return STORAGE_SUCCESS;
        }
        
        LOG_ERR("Storage: RETRY WRITE FAILED key=0x%04X ret=%d attempt=%d/%d", 
                key, ret, attempt + 1, STORAGE_MAX_RETRIES);
        k_sleep(K_MSEC(100)); // Brief delay before retry
    }

    storage_update_stats_write(false);
    LOG_ERR("Storage: ALL RETRY WRITES FAILED key=0x%04X", key);
    return STORAGE_ERROR_WRITE_FAILED;
}

static void storage_update_stats_write(bool success)
{
    storage_stats.write_count++;
    if (!success) {
        storage_stats.error_count++;
    }
}

static void storage_update_stats_read(bool success)
{
    storage_stats.read_count++;
    if (!success) {
        storage_stats.error_count++;
    }
}

static storage_result_t convert_nvs_error(int nvs_error)
{
    switch (nvs_error) {
        case -ENOENT: return STORAGE_ERROR_NOT_FOUND;
        case -ENOMEM: return STORAGE_ERROR_NO_SPACE;
        case -EIO: return STORAGE_ERROR_IO;
        case -EINVAL: return STORAGE_ERROR_INVALID_PARAM;
        default: return STORAGE_ERROR_IO;
    }
}

// ============================================================================
// LEGACY COMPATIBILITY FUNCTIONS
// ============================================================================

int storage_save_device_config(const struct device_config_storage *config)
{
    if (!config) {
        return -EINVAL;
    }
    
    storage_result_t result = storage_write(STORAGE_KEY_BASE_DEVICE_CONFIG, config, sizeof(device_config_storage_t), true);
    return (result == STORAGE_SUCCESS) ? 0 : -EIO;
}

int storage_load_device_config(struct device_config_storage *config)
{
    if (!config) {
        return -EINVAL;
    }
    
    storage_result_t result = storage_read(STORAGE_KEY_BASE_DEVICE_CONFIG, config, sizeof(device_config_storage_t), NULL);
    if (result == STORAGE_ERROR_NOT_FOUND) {
        // First boot - set defaults
        device_config_storage_t default_config = DEVICE_CONFIG_STORAGE_DEFAULT;
        memcpy(config, &default_config, sizeof(default_config));
        return storage_save_device_config(config);
    }
    
    return (result == STORAGE_SUCCESS) ? 0 : -EIO;
}
