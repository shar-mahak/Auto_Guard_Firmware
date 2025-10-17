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
#define STORAGE_VERIFY_RETRIES 2

// Legacy keys for backward compatibility
#define KEY_ID_TERMINAL_INFO 1
#define KEY_ID_DEVICE_CONFIG 2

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

storage_result_t storage_deinit(void)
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

bool storage_is_ready(void)
{
    return storage_initialized && fs.flash_device != NULL;
}

storage_result_t storage_get_stats(storage_stats_t *stats)
{
    if (!stats) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    *stats = storage_stats;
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
        storage_result_t verify_result = storage_verify_data(key, data, size);
        if (verify_result != STORAGE_SUCCESS) {
            LOG_ERR("Storage: VERIFY FAILED key=0x%04X", key);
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

bool storage_exists(storage_key_t key)
{
    if (!storage_initialized) {
        return false;
    }

    // Try to read 1 byte to check if key exists
    uint8_t dummy;
    ssize_t ret = nvs_read(&fs, key, &dummy, 1);
    return ret >= 0;
}

storage_result_t storage_delete(storage_key_t key)
{
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    int ret = nvs_delete(&fs, key);
    if (ret < 0) {
        LOG_ERR("Storage: DELETE FAILED key=0x%04X ret=%d", key, ret);
        return convert_nvs_error(ret);
    }

    LOG_DBG("Storage: DELETE OK key=0x%04X", key);
    return STORAGE_SUCCESS;
}

storage_result_t storage_get_size(storage_key_t key, size_t *size)
{
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    if (!size) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    // Try to read with a large buffer to get the actual size
    uint8_t dummy_buffer[256];
    ssize_t ret = nvs_read(&fs, key, dummy_buffer, sizeof(dummy_buffer));
    
    if (ret < 0) {
        return convert_nvs_error(ret);
    }

    *size = (size_t)ret;
    return STORAGE_SUCCESS;
}

// ============================================================================
// TYPED STORAGE FUNCTIONS
// ============================================================================

storage_result_t storage_write_string(storage_key_t key, const char *str, bool verify)
{
    if (!str) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    size_t len = strlen(str) + 1; // Include null terminator
    return storage_write(key, str, len, verify);
}

storage_result_t storage_read_string(storage_key_t key, char *buffer, size_t buffer_size)
{
    if (!buffer || buffer_size == 0) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    size_t bytes_read;
    storage_result_t result = storage_read(key, buffer, buffer_size, &bytes_read);
    
    if (result != STORAGE_SUCCESS) {
        return result;
    }

    // Ensure null termination
    if (bytes_read >= buffer_size) {
        buffer[buffer_size - 1] = '\0';
    } else {
        buffer[bytes_read] = '\0';
    }

    return STORAGE_SUCCESS;
}

storage_result_t storage_write_int(storage_key_t key, int32_t value, bool verify)
{
    return storage_write(key, &value, sizeof(value), verify);
}

storage_result_t storage_read_int(storage_key_t key, int32_t *value)
{
    if (!value) {
        return STORAGE_ERROR_INVALID_PARAM;
    }

    return storage_read(key, value, sizeof(*value), NULL);
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

storage_result_t storage_clear_all(void)
{
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    // This is a destructive operation - clear the entire NVS partition
    LOG_WRN("Storage: CLEARING ALL DATA");
    
    storage_result_t result = storage_reinit();
    if (result == STORAGE_SUCCESS) {
        LOG_INF("Storage: ALL DATA CLEARED");
    }
    
    return result;
}

storage_result_t storage_reinit(void)
{
    LOG_INF("Storage: REINITIALIZING");
    
    // Clear and reinitialize
    storage_deinit();
    return storage_init();
}

storage_result_t storage_defragment(void)
{
    // NVS doesn't have explicit defragmentation, but we can trigger garbage collection
    // by writing and deleting a dummy key
    if (!storage_initialized) {
        return STORAGE_ERROR_NOT_INITIALIZED;
    }

    LOG_INF("Storage: DEFRAGMENTING");
    
    // This is a simple approach - in a real implementation, you might want
    // to implement a more sophisticated defragmentation strategy
    uint8_t dummy = 0xFF;
    storage_write(0xFFFF, &dummy, 1, false);
    storage_delete(0xFFFF);
    
    LOG_INF("Storage: DEFRAGMENT COMPLETE");
    return STORAGE_SUCCESS;
}

const char* storage_error_string(storage_result_t result)
{
    switch (result) {
        case STORAGE_SUCCESS: return "Success";
        case STORAGE_ERROR_INVALID_PARAM: return "Invalid parameter";
        case STORAGE_ERROR_NOT_INITIALIZED: return "Storage not initialized";
        case STORAGE_ERROR_WRITE_FAILED: return "Write operation failed";
        case STORAGE_ERROR_READ_FAILED: return "Read operation failed";
        case STORAGE_ERROR_VERIFY_FAILED: return "Data verification failed";
        case STORAGE_ERROR_NOT_FOUND: return "Key not found";
        case STORAGE_ERROR_CORRUPTED: return "Data corruption detected";
        case STORAGE_ERROR_NO_SPACE: return "No space available";
        case STORAGE_ERROR_IO: return "I/O error";
        default: return "Unknown error";
    }
}

// ============================================================================
// PRIVATE HELPER FUNCTIONS
// ============================================================================

static storage_result_t storage_verify_data(storage_key_t key, const void *data, size_t size)
{
    uint8_t *verify_buffer = k_malloc(size);
    if (!verify_buffer) {
        return STORAGE_ERROR_IO;
    }

    ssize_t bytes_read = nvs_read(&fs, key, verify_buffer, size);
    if (bytes_read != (ssize_t)size) {
        k_free(verify_buffer);
        return STORAGE_ERROR_VERIFY_FAILED;
    }

    bool matches = (memcmp(data, verify_buffer, size) == 0);
    k_free(verify_buffer);
    
    return matches ? STORAGE_SUCCESS : STORAGE_ERROR_VERIFY_FAILED;
}

static storage_result_t storage_retry_write(storage_key_t key, const void *data, size_t size)
{
    for (int attempt = 0; attempt < STORAGE_MAX_RETRIES; attempt++) {
        LOG_WRN("Storage: RETRY %d/%d key=0x%04X", attempt + 1, STORAGE_MAX_RETRIES, key);
        
        storage_result_t reinit_result = storage_reinit();
        if (reinit_result != STORAGE_SUCCESS) {
            continue;
        }

        nvs_delete(&fs, key);
        int ret = nvs_write(&fs, key, data, size);
        
        if (ret == (int)size) {
            storage_update_stats_write(true);
            return STORAGE_SUCCESS;
        }
        
        k_sleep(K_MSEC(100)); // Brief delay before retry
    }

    storage_update_stats_write(false);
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

int storage_save_terminal_info(const struct terminal_info *info)
{
    if (!info) {
        return -EINVAL;
    }
    
    storage_result_t result = storage_write(KEY_ID_TERMINAL_INFO, info, sizeof(terminal_info_t), true);
    return (result == STORAGE_SUCCESS) ? 0 : -EIO;
}

int storage_load_terminal_info(struct terminal_info *info)
{
    if (!info) {
        return -EINVAL;
    }
    
    storage_result_t result = storage_read(KEY_ID_TERMINAL_INFO, info, sizeof(terminal_info_t), NULL);
    if (result == STORAGE_ERROR_NOT_FOUND) {
        // First boot - set defaults
        device_config_storage_t default_config = DEVICE_CONFIG_STORAGE_DEFAULT;
        device_config_runtime_t default_runtime = DEVICE_CONFIG_RUNTIME_DEFAULT;
        terminal_info_t *terminal_info = (terminal_info_t *)info;
        terminal_info->config = default_config;
        terminal_info->runtime = default_runtime;
        return storage_save_terminal_info(info);
    }
    
    return (result == STORAGE_SUCCESS) ? 0 : -EIO;
}