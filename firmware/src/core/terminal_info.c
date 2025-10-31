#include "core/terminal_info.h"
#include "management/storage.h"
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(terminal_info, LOG_LEVEL_INF);

terminal_info_t terminal_info = {0};

int terminal_info_init(void)
{
    device_config_storage_t default_config = DEVICE_CONFIG_STORAGE_DEFAULT;
    device_config_runtime_t default_runtime = DEVICE_CONFIG_RUNTIME_DEFAULT;
    
    memcpy(&terminal_info.config, &default_config, sizeof(device_config_storage_t));
    memcpy(&terminal_info.runtime, &default_runtime, sizeof(device_config_runtime_t));
    
    int err = storage_load_device_config((struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_DBG("TI: Using defaults");
    }
    return 0;
}

