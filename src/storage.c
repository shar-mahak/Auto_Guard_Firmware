#include "storage.h"
#include <zephyr/fs/nvs.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/logging/log.h>
#include <errno.h>

LOG_MODULE_REGISTER(storage, LOG_LEVEL_INF);

// A single, unique ID for storing the main application settings struct.
#define KEY_ID_TERMINAL_INFO 1

// The NVS filesystem instance.
static struct nvs_fs fs;

int storage_init(void)
{
    int ret;
    const struct flash_area *fa;

    // Get the flash area for the storage partition from the devicetree.
    ret = flash_area_open(FLASH_AREA_ID(storage), &fa);
    if (ret < 0) {
        LOG_ERR("Failed to open flash area for storage (err %d)", ret);
        return ret;
    }

    // Initialize the NVS filesystem struct.
    fs.flash_device = fa->fa_dev;
    if (!device_is_ready(fs.flash_device)) {
        LOG_ERR("Flash device is not ready");
        return -ENODEV;
    }
    fs.offset = fa->fa_off;

    struct flash_pages_info info;
    ret = flash_get_page_info_by_offs(fs.flash_device, fs.offset, &info);
    if (ret) {
        LOG_ERR("Unable to get page info (err %d)", ret);
        return ret;
    }
    fs.sector_size = info.size;
    fs.sector_count = fa->fa_size / fs.sector_size;

    // Mount the NVS filesystem.
    ret = nvs_mount(&fs);
    if (ret < 0) {
        LOG_ERR("NVS mount failed (err %d)", ret);
        return ret;
    }

    LOG_INF("NVS storage initialized successfully.");
    return 0;
}

int storage_save_terminal_info(const terminal_info_t *info)
{
    if (!info) {
        LOG_ERR("Invalid terminal_info pointer");
        return -EINVAL;
    }

    // Force delete first to ensure clean overwrite
    nvs_delete(&fs, KEY_ID_TERMINAL_INFO);
    
    int ret = nvs_write(&fs, KEY_ID_TERMINAL_INFO, info, sizeof(terminal_info_t));
    if (ret < 0) {
        LOG_ERR("NVS write failed for terminal_info: %d", ret);
        if (ret == -ENOSPC) {
            LOG_ERR("NVS storage is full - try clearing old data");
        }
        return ret;
    }

    if (ret != sizeof(terminal_info_t)) {
        LOG_ERR("NVS write size mismatch: expected %zu, got %d", sizeof(terminal_info_t), ret);
        return -EIO;
    }

    LOG_INF("Saved terminal_info struct (%d bytes) to NVS storage", ret);
    LOG_INF("Saved MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            info->whitelisted_mac[0], info->whitelisted_mac[1], 
            info->whitelisted_mac[2], info->whitelisted_mac[3], 
            info->whitelisted_mac[4], info->whitelisted_mac[5]);
    
    return 0;
}

int storage_load_terminal_info(terminal_info_t *info)
{
    if (!info) {
        LOG_ERR("Invalid terminal_info pointer");
        return -EINVAL;
    }

    ssize_t bytes_read = nvs_read(&fs, KEY_ID_TERMINAL_INFO, info, sizeof(terminal_info_t));
    if (bytes_read < 0) {
        // This is an expected error if the key has never been written.
        if (bytes_read == -ENOENT) {
             LOG_WRN("terminal_info not found in storage. Using defaults.");
        } else {
             LOG_ERR("NVS read failed for terminal_info: %d", bytes_read);
        }
        return bytes_read;
    }

    if (bytes_read == 26) {
        // Old format (26 bytes) - migrate to new format
        LOG_INF("Found old format (26 bytes), migrating to new format (%zu bytes)", sizeof(terminal_info_t));
        
        // The old format didn't have save_counter, so initialize it to 0
        info->save_counter = 0;
        
        // Save the migrated data back to storage
        int err = storage_save_terminal_info(info);
        if (err) {
            LOG_ERR("Failed to save migrated terminal_info: %d", err);
            return err;
        }
        
        LOG_INF("Successfully migrated terminal_info from old format");
    } else if (bytes_read == 32) {
        // Old format (32 bytes) - migrate to new format
        LOG_INF("Found old format (32 bytes), migrating to new format (%zu bytes)", sizeof(terminal_info_t));
        
        // The data should be compatible, just save it back in the new format
        int err = storage_save_terminal_info(info);
        if (err) {
            LOG_ERR("Failed to save migrated terminal_info: %d", err);
            return err;
        }
        
        LOG_INF("Successfully migrated terminal_info from 32-byte format");
    } else if (bytes_read != sizeof(terminal_info_t)) {
        LOG_ERR("NVS read size mismatch. Expected %zu, got %zd", sizeof(terminal_info_t), bytes_read);
        return -EINVAL;
    }

    LOG_INF("Loaded terminal_info struct (%zd bytes) from NVS storage", bytes_read);
    LOG_INF("Loaded MAC: %02X:%02X:%02X:%02X:%02X:%02X (save counter: %u)",
            info->whitelisted_mac[0], info->whitelisted_mac[1], 
            info->whitelisted_mac[2], info->whitelisted_mac[3], 
            info->whitelisted_mac[4], info->whitelisted_mac[5],
            info->save_counter);
    
    return 0;
}