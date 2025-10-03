#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>          // For k_uptime_get()

#include "command/cmd_charge.h"
#include "command/cmd_relay.h"      // For relay control functions
#include "mode_manager.h"           // For mode checking
#include "content_data.h"
#include "utils.h"
#include "auto_relay_manager.h"     // For automatic relay logic

LOG_MODULE_REGISTER(cmd_charge, LOG_LEVEL_INF);

// --- State for relay tracking ---
static bool relay_triggered_by_charge_logic = false;        // Keeps track of the reason by which the relay was turned on, charge-off packet in this case



uint8_t *handle_charge_on(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling CHARGEON command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CHARGE_ON, rsp_len); // Default response

    switch (current_mode) {
        case MODE_SERVICE:
            //LOG_WRN("Command 'CHARGEON' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is '%s', resetting charge-off logic.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            
            // If the relay was on due to our logic, turn it off
            if (relay_triggered_by_charge_logic) {
                LOG_INF("Relay was on due to charge-off logic. Turning it off.");
                relay_turn_off();
                relay_triggered_by_charge_logic = false; // Reset the flag
            }

            // Notify auto relay manager about charge on (cancels any pending timers)
            auto_relay_notify_charge_on();

            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_POWER, rsp_len);
            break;
    }

    return response_content;
}

uint8_t *handle_charge_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling CHARGEOFF command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CHARGE_OFF, rsp_len); // Default response

    switch (current_mode) {
        case MODE_SERVICE:
            // LOG_WRN("Command 'CHARGEOFF' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is '%s', processing charge-off logic.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            
            // Notify auto relay manager about charge off
            // The manager handles all scenarios (3-strikes, BLE disconnect, etc.)
            auto_relay_notify_charge_off();
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_POWER, rsp_len);
            break;
    }

    return response_content;
}
