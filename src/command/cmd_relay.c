#include "command/cmd_relay.h"
#include "mode_manager.h"
#include "terminal_info.h"
#include "peripheral_info.h" // For speed
#include "content_data.h"
#include "storage.h" // For saving relay state
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <stdbool.h> // For bool type
#include <string.h>

#define RELAY_STATUS_OFF 0
#define RELAY_STATUS_ON  1
#define SPEED_THRESHOLD 10

LOG_MODULE_REGISTER(cmd_relay, LOG_LEVEL_INF);

// --- Hardware Specifics ---
// This requires a devicetree alias named 'relay'.
// e.g., in app.overlay: &aliases { relay = &relay_node; };
static const struct gpio_dt_spec relay = GPIO_DT_SPEC_GET(DT_ALIAS(relay), gpios);

// --- Extern declarations ---
extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info; // For speed

// Helper function to save relay state to storage
static void save_relay_state(void)
{
    int err = storage_save_terminal_info(&terminal_info);
    if (err) {
        LOG_ERR("Failed to save relay state to storage: %d", err);
    } else {
        LOG_DBG("Relay state saved to storage");
    }
}

// Assumed response arrays from content_data.h. Adjust names if necessary.
extern const uint8_t content_r_ign_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_relay_on[CONTENT_R_LEN];
extern const uint8_t content_r_ign_on[CONTENT_R_LEN];

// Public init function to be called once at startup from main.c
int cmd_relay_init(void)
{
    if (!device_is_ready(relay.port)) {
        LOG_ERR("Relay GPIO port not ready");
        return -ENODEV;
    }
    int err = gpio_pin_configure_dt(&relay, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("Failed to configure relay GPIO: %d", err);
        return err;
    }
    
    // Restore relay state from storage
    if (terminal_info.relay_status == RELAY_STATUS_ON) {
        LOG_INF("Restoring relay GPIO to ON state from storage");
        gpio_pin_set_dt(&relay, 1);
    } else {
        LOG_INF("Relay GPIO set to OFF state");
        gpio_pin_set_dt(&relay, 0);
    }
    
    return 0;
}

bool relay_trigger_with_speed_check(void)
{
    LOG_INF("Attempting to trigger relay with speed check.");

    if (peripheral_info.speed >= SPEED_THRESHOLD) {
        LOG_WRN("Relay trigger denied. Speed is %d km/h (>= %d).", peripheral_info.speed, SPEED_THRESHOLD);
        return false;
    }

    if (!device_is_ready(relay.port)) {
        LOG_ERR("Relay device not ready for speed-checked trigger.");
        return false;
    }

    LOG_INF("Speed is %d km/h (< %d). Triggering relay ON.", peripheral_info.speed, SPEED_THRESHOLD);
    gpio_pin_set_dt(&relay, 1);
    terminal_info.relay_status = RELAY_STATUS_ON;
    save_relay_state(); // Save state to storage
    LOG_INF("Relay turned ON by speed-checked trigger.");
    return true;
}

void relay_turn_off(void)
{
    if (!device_is_ready(relay.port)) {
        LOG_ERR("Relay device not ready.");
        return;
    }
    gpio_pin_set_dt(&relay, 0);
    terminal_info.relay_status = RELAY_STATUS_OFF;
    save_relay_state(); // Save state to storage
    LOG_INF("Relay turned OFF.");
}

uint8_t *handle_relay_on(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling RELAYON command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)content_r_ign_off; // Default to OK

    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'RELAYON' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_relay_on;
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is '%s', executing RELAYON with speed check.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            
            if (!relay_trigger_with_speed_check()) {
                // The operation was blocked by the speed check or another error.
                response_content = (uint8_t *)content_r_cna_relay_on;
            }
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_cna_relay_on;
            break;
    }

    return response_content;
}

uint8_t *handle_relay_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling RELAYOFF command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)content_r_ign_on; // Default to OK

    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'RELAYOFF' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_relay_on;
            break;

        case MODE_MANUAL:
            LOG_INF("Mode is MANUAL, executing RELAYOFF.");
            relay_turn_off();
            break;

        case MODE_AUTOMATIC:
            LOG_INF("Mode is AUTOMATIC, executing RELAYOFF.");
            relay_turn_off();
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_cna_relay_on;
            break;
    }

    return response_content;
}
