#include "core/terminal_info.h"
#include "management/storage.h"
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(terminal_info, LOG_LEVEL_INF);

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

terminal_info_t terminal_info = {0};        /**< Global terminal info configuration */

// ============================================================================
// CONFIGURATION FUNCTIONS
// ============================================================================

int terminal_info_init(void)
{
    LOG_INF("TI: INITIALIZING");
    
    // Step 1: Set defaults first
    device_config_storage_t default_config = DEVICE_CONFIG_STORAGE_DEFAULT;
    device_config_runtime_t default_runtime = DEVICE_CONFIG_RUNTIME_DEFAULT;
    
    terminal_info.config = default_config;
    terminal_info.runtime = default_runtime;
    
    // Step 2: Try to load from storage if available
    int err = storage_load_device_config((struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_WRN("TI: STORAGE LOAD FAIL (%d) - using defaults", err);
        return 0;
    }
    LOG_INF("TI: CONFIG LOADED FROM STORAGE");   
    return 0;
}

