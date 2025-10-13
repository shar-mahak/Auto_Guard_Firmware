#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <stdbool.h> // For bool type
#include <string.h>
#include <zephyr/kernel.h> // For k_msleep

#include "command/cmd_relay.h"
#include "mode_manager.h"
#include "terminal_info.h"
#include "peripheral_info.h" // For speed
#include "content_data.h"
#include "utils.h"
#include "storage.h" // For saving relay state
#include "pwm.h"
#include "adc.h"

#define RELAY_STATUS_OFF 0
#define RELAY_STATUS_ON  1
#define SPEED_THRESHOLD 10

LOG_MODULE_REGISTER(cmd_relay, LOG_LEVEL_INF);

// --- Hardware Specifics ---
// This requires a devicetree alias named 'relay'.
// e.g., in app.overlay: &aliases { relay = &relay_node; };
static const struct gpio_dt_spec relay = GPIO_DT_SPEC_GET(DT_ALIAS(relay), gpios);
static const struct gpio_dt_spec boost_enable = GPIO_DT_SPEC_GET(DT_ALIAS(boostenable), gpios);
static const struct gpio_dt_spec scr_realy = GPIO_DT_SPEC_GET(DT_ALIAS(scr), gpios);

// --- Extern declarations ---
extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info; // For speed

// Helper function to save relay state to storage
static void save_relay_state(void)
{
    LOG_INF("Saving relay state - MAC before save: %02X:%02X:%02X:%02X:%02X:%02X",
            terminal_info.whitelisted_mac[0], terminal_info.whitelisted_mac[1], 
            terminal_info.whitelisted_mac[2], terminal_info.whitelisted_mac[3], 
            terminal_info.whitelisted_mac[4], terminal_info.whitelisted_mac[5]);
    
    int err = storage_save_terminal_info(&terminal_info);
    if (err) {
        LOG_ERR("Failed to save relay state to storage: %d", err);
    } else {
        LOG_DBG("Relay state saved to storage");
    }
}

// Using generic get_content_bytes function from utils.h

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

        // Later Feature: Implemet feature to turn realy on whenever the speed comes under SPEED_THRESHOLD
    }
    LOG_INF("Speed is %d km/h (< %d). Triggering relay ON.", peripheral_info.speed, SPEED_THRESHOLD);

    relay_turn_on();

    return true;
}

void relay_turn_on(void)
{
    int err;
    uint8_t dutyCycle = 5; // Initial duty cucle of 5%

    if (!device_is_ready(scr_realy.port)) {
        LOG_ERR("scr_realy device not ready.");
        return ;
    }
    if(!device_is_ready(boost_enable.port)) {
        LOG_ERR("boost_enable device not ready.");
        return ;
    }

    err = set_pwm_dutycycle(dutyCycle);
    if(err) {
        LOG_ERR("error: set_pwm_dutycycle");
        return ;
    }

    gpio_pin_set_dt(&boost_enable, 0); // Low on boost_enable
    
    do
    {
        int32_t boost_out_mv = read_from_channel(ADC_BOOST_OUT);
        int32_t ign_out_mv = read_from_channel(ADC_IGN_OUT);

        if (boost_out_mv >= 15 + ign_out_mv) {
            gpio_pin_set_dt(&scr_realy, 1);
            break;
        }

        dutyCycle += 5; // Increase duty cycle 5%
        err = set_pwm_dutycycle(dutyCycle);
        k_msleep(10);

        if(err) break;

    } while (dutyCycle <= 100);
    
    terminal_info.relay_status = RELAY_STATUS_ON;
    save_relay_state(); // Save state to storage
    LOG_INF("Relay turned ON by speed-checked trigger");
}

void relay_turn_off(void)
{
    if (!device_is_ready(relay.port)) {
        LOG_ERR("Relay device not ready");
        return;
    }

    int err = gpio_pin_set_dt(&relay, 0);
    if (err) {
        LOG_ERR("Failed to clear relay GPIO: %d", err);
        return;
    }

    terminal_info.relay_status = RELAY_STATUS_OFF;
    save_relay_state(); // Save state to storage
    LOG_INF("Relay turned OFF");
}

uint8_t *handle_relay_on(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling RELAYON command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)get_content_bytes(CONTENT_ID_IGN_OFF, rsp_len); // Default to REALY ON


    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'RELAYON' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is '%s', executing RELAYON with speed check.", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            
            if (!relay_trigger_with_speed_check()) {
                // The operation was blocked by the speed check or another error.
                response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_RELAY_ON, rsp_len); // Send CNA:RELAYON
                return response_content;
            }
            // if the relay was turned ON
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_IGN_OFF, rsp_len); // Since realy is on so we can send IGN OFF OK
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_RELAY_ON, rsp_len);
            break;
    }

    return response_content;
}

uint8_t *handle_relay_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling RELAYOFF command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)get_content_bytes(CONTENT_ID_IGN_ON, rsp_len); // Default to OK


    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'RELAYOFF' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
            break;

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            LOG_INF("Mode is %s, executing RELAYOFF.", current_mode==MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
            relay_turn_off();
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)get_content_bytes(CONTENT_ID_CNA_RELAY_ON, rsp_len);
            break;
    }

    return response_content;
}
