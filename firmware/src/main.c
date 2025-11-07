#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>
#include "core/device_manager.h"
#include "core/version_api.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

/**
 * @brief Wait 10 minutes and reboot the device
 * 
 * @param failure_reason Description of what failed
 */
static void wait_and_reboot(const char* failure_reason)
{
    LOG_ERR("%s", failure_reason);
    LOG_ERR("REBOOTING IN 10 MINUTES...");
    
    // Wait 10 minutes (600,000 ms) then reboot
    k_msleep(600000);
    
    LOG_ERR("REBOOTING NOW");
    sys_reboot(SYS_REBOOT_COLD);
}

// ============================================================================
// CENTRALIZED CONFIGURATION
// ============================================================================


int main(void)
{
    
    firmware_version_print();
    LOG_INF("AG v3.0 START");
    
    // Initialize device manager (handles storage, terminal_info, and all subsystems)
    device_init_result_t result = device_manager_init();
    if (!result.success) {
        LOG_ERR("DEVICE MANAGER INIT FAIL (%s)", device_manager_get_error_message(result));
        LOG_ERR("FAILED MODULES: %s", device_manager_get_failed_modules(result));
        wait_and_reboot("DEVICE MANAGER INIT FAILED");
    }
    
    // Start the device (this starts BLE advertising)
    int err = device_manager_start();
    if (err) {
        LOG_ERR("DEVICE START FAIL (%d)", err);
        wait_and_reboot("DEVICE START FAILED");
    }
    
    LOG_INF("SYSTEM READY");
    
    // Main application loop - never exits
    while (1) {
        // Process device manager tasks (safe to call even if init failed)
        device_manager_process();
        
        // Sleep for a short time to prevent busy waiting
        k_msleep(100);
    }

    return 0;
}