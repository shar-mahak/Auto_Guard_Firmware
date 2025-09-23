#include "mode_manager.h"
#include "storage.h"
#include "terminal_info.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(mode_manager, LOG_LEVEL_INF);

static device_mode_t current_mode; // why can't current mode be fetched from terminal_info.mode ?
extern terminal_info_t terminal_info;


int mode_manager_init(void)
{
    // The main function is now responsible for loading settings.
    // We just need to initialize our internal state from the global struct.
    current_mode = terminal_info.mode;
    LOG_INF("Mode manager initialized with mode: %d", current_mode);
    return 0;
}

void mode_manager_set_mode(device_mode_t new_mode)
{
    // Validate the new mode
    switch (new_mode) {
        case MODE_MANUAL:
        case MODE_AUTOMATIC:
        case MODE_SERVICE:
            break; // Valid mode
        default:
            LOG_WRN("Attempted to set an invalid device mode: %d", new_mode);
            return;
    }

    if (new_mode == current_mode) {
        return; // No change
    }

    LOG_INF("Device mode changed from %d to %d", current_mode, new_mode);
    current_mode = new_mode;
    terminal_info.mode = new_mode;

    // Save the entire settings struct to persist the change.
    int err = storage_save_terminal_info(&terminal_info);
    if (err) {
        LOG_ERR("Failed to save terminal info to storage: %d", err);
    }
}

device_mode_t mode_manager_get_mode(void)
{
    return current_mode;
}