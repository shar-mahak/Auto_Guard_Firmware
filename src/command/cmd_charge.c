#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>          // For k_uptime_get()

#include "command/cmd_charge.h"
#include "command/cmd_relay.h"      // For relay control functions
#include "mode_manager.h"           // For mode checking
#include "content_data.h"


#define CHARGE_OFF_TRIGGER_COUNT 3
#define CHARGE_OFF_TIME_WINDOW_MS 20000 // 20 seconds

LOG_MODULE_REGISTER(cmd_charge, LOG_LEVEL_INF);


// --- Externs for response content ---
extern const uint8_t content_r_CNA_power[CONTENT_R_LEN];
extern const uint8_t content_r_charge_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_main_on[CONTENT_R_LEN];

// --- State for the 3-strikes logic ---
static int charge_off_counter = 0;                          // Counts the number of time CHARGEOFF is received in status command
static int64_t first_charge_off_timestamp = 0;              // Keeps track of the time(ms) at which the first CHARGEOFF was detected
static bool relay_triggered_by_charge_logic = false;        // Keeps track of the reason by which the relay was turned on, charge-off packet in this case



uint8_t *handle_charge_on(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling CHARGEON command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)content_r_charge_on; // Default response
    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            //LOG_WRN("Command 'CHARGEON' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_main_on;
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is '%s', resetting charge-off logic.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            // 1. Reset the counter
            charge_off_counter = 0;

            // 2. If the relay was on due to our logic, turn it off
            if (relay_triggered_by_charge_logic) {
                LOG_INF("Relay was on due to charge-off logic. Turning it off.");
                relay_turn_off();
                relay_triggered_by_charge_logic = false; // Reset the flag
            }

            // 3. Set timer of 20 sec if charge on not detected turn siren on and trigger relay

            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_CNA_power;
            break;
    }

    return response_content;
}

uint8_t *handle_charge_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling CHARGEOFF command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)content_r_charge_off; // Default response
    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            // LOG_WRN("Command 'CHARGEOFF' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_main_on;
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            {
                LOG_INF("Mode is '%s', processing charge-off logic.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
                int64_t now = k_uptime_get();

                // If the counter is 0 or the time window has expired, start a new sequence.
                if (charge_off_counter == 0 || (now - first_charge_off_timestamp > CHARGE_OFF_TIME_WINDOW_MS)) {
                    LOG_INF("Starting new charge-off sequence.");
                    charge_off_counter = 1;
                    first_charge_off_timestamp = now;
                } else {
                    charge_off_counter++;
                }

                LOG_INF("Consecutive CHARGEOFF commands: %d in %lld ms", charge_off_counter, now - first_charge_off_timestamp);

                // Check if the trigger condition is met
                if (charge_off_counter >= CHARGE_OFF_TRIGGER_COUNT) {
                    LOG_WRN("Charge-off trigger count reached!");
                    
                    if (relay_trigger_with_speed_check()) {
                        relay_triggered_by_charge_logic = true;
                    }
                    
                    charge_off_counter = 0; // Reset counter
                }
            }
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_CNA_power;
            break;
    }

    return response_content;
}
