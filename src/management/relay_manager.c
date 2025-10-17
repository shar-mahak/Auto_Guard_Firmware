#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <stdbool.h>
#include <string.h>

#include "management/relay_manager.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include "management/storage.h"
#include "hardware/pwm.h"
#include "hardware/adc.h"

LOG_MODULE_REGISTER(relay_manager, LOG_LEVEL_INF);

// ============================================================================
// CONFIGURATION
// ============================================================================

#define RELAY_STATUS_OFF 0
#define RELAY_STATUS_ON  1

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================

// This requires a devicetree alias named 'relay'.
// e.g., in app.overlay: &aliases { relay = &relay_node; };
static const struct gpio_dt_spec relay = GPIO_DT_SPEC_GET(DT_ALIAS(relay), gpios);
static const struct gpio_dt_spec boost_enable = GPIO_DT_SPEC_GET(DT_ALIAS(boostenable), gpios);
static const struct gpio_dt_spec scr_realy = GPIO_DT_SPEC_GET(DT_ALIAS(scr), gpios);

// ============================================================================
// RELAY CONFIGURATION
// ============================================================================

#define SPEED_THRESHOLD 10           // Speed threshold for relay operation (km/h)

// ============================================================================
// EXTERNAL REFERENCES
// ============================================================================

extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info;

// ============================================================================
// INTERNAL HELPER FUNCTIONS
// ============================================================================

/**
 * @brief Internal function to turn on relay with specific trigger source.
 * Handles hardware control and updates terminal_info.
 * 
 * This function performs the actual hardware control without speed checking.
 * Used by relay_manager_turn_on() (after speed check) and during initialization
 * (when restoring state from storage).
 *
 * @param source The source that caused the relay to turn on.
 * @return true if relay was successfully turned on, false otherwise.
 */
static bool relay_turn_on_internal(event_source_t source)
{
    int err;
    uint8_t dutyCycle = 5; // Initial duty cycle of 5%

    if (!device_is_ready(scr_realy.port)) {
        LOG_ERR("SCR: NOT READY");
        return false;
    }
    if (!device_is_ready(boost_enable.port)) {
        LOG_ERR("BOOST: NOT READY");
        return false;
    }

    err = pwm_set_duty_cycle(dutyCycle);
    if (err) {
        LOG_ERR("PWM: FAIL (%d)", err);
        return false;
    }

    gpio_pin_set_dt(&boost_enable, 0); // Low on boost_enable

    do {
        int32_t boost_out_mv = adc_read_channel(ADC_BOOST_OUT);
        int32_t ign_out_mv = adc_read_channel(ADC_IGN_OUT);

        if (boost_out_mv >= 15 + ign_out_mv) {
            gpio_pin_set_dt(&scr_realy, 1);
            break;
        }

        dutyCycle += 5; // Increase duty cycle 5%
        err = pwm_set_duty_cycle(dutyCycle);
        k_msleep(10);

        if (err) break;

    } while (dutyCycle <= 100);

    // Update device config with relay status and source
    extern terminal_info_t terminal_info;
    terminal_info.config.relay_settings.relay_status = RELAY_STATUS_ON;
    terminal_info.config.relay_settings.relay_triggered_mode = (relay_trigger_mode_t)source;
    
    // Save only the config (persistent data)
    storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    
    // Note: Siren manager now works independently and gets direct event notifications
    
    LOG_INF("RELAY: ON (%s)", event_source_to_string(source));
    return true;
}

// ============================================================================
// PUBLIC API FUNCTIONS
// ============================================================================

int relay_manager_init(void)
{
    // Configure GPIOs
    if (!device_is_ready(relay.port)) {
        LOG_ERR("RELAY GPIO: NOT READY");
        return -ENODEV;
    }
    int err = gpio_pin_configure_dt(&relay, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("RELAY GPIO: FAIL (%d)", err);
        return err;
    }

    if (!device_is_ready(boost_enable.port)) {
        LOG_ERR("BOOST GPIO: NOT READY");
        return -ENODEV;
    }
    err = gpio_pin_configure_dt(&boost_enable, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("BOOST GPIO: FAIL (%d)", err);
        return err;
    }

    if (!device_is_ready(scr_realy.port)) {
        LOG_ERR("SCR GPIO: NOT READY");
        return -ENODEV;
    }
    err = gpio_pin_configure_dt(&scr_realy, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("SCR GPIO: FAIL (%d)", err);
        return err;
    }

    // Restore relay state from storage
    // Use global terminal_info configuration
    if (terminal_info.config.relay_settings.relay_status == RELAY_STATUS_ON) {
        LOG_INF("RELAY: RESTORE ON");
        relay_turn_on_internal((event_source_t)terminal_info.config.relay_settings.relay_triggered_mode);
    } else {
        // Relay GPIO set to OFF state (no logging needed)
        gpio_pin_set_dt(&relay, 0);
    }

    relay_manager_reset_state();
    LOG_INF("RM: OK");
    return 0;
}

bool relay_manager_turn_on(event_source_t source)
{
    LOG_INF("RELAY: TRY ON (%s)", event_source_to_string(source));

    // Check speed first
    if (!relay_manager_speed_check()) {
        return false;
    }

    // Call internal function to perform hardware control
    return relay_turn_on_internal(source);
}

void relay_manager_turn_off(void)
{
    if (!device_is_ready(relay.port)) {
        LOG_ERR("RELAY: NOT READY");
        return;
    }

    int err = gpio_pin_set_dt(&relay, 0);
    if (err) {
        LOG_ERR("Failed to clear relay GPIO: %d", err);
        return;
    }

    // Update device config with relay status and source
    extern terminal_info_t terminal_info;
    terminal_info.config.relay_settings.relay_status = RELAY_STATUS_OFF;
    terminal_info.config.relay_settings.relay_triggered_mode = RELAY_TRIGGER_NONE;
    
    // Save only the config (persistent data)
    storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    
    // Note: Siren manager now works independently and gets direct event notifications
    
    LOG_INF("RELAY: OFF");
}

bool relay_manager_speed_check(void)
{
    if (peripheral_info.speed >= SPEED_THRESHOLD) {
        LOG_WRN("Relay operation denied. Speed is %d km/h (>= %d).", peripheral_info.speed, SPEED_THRESHOLD);
        return false;
    }
    LOG_INF("Speed is %d km/h (< %d). Relay operation allowed.", peripheral_info.speed, SPEED_THRESHOLD);
    return true;
}

bool relay_manager_is_on(void)
{
    // Use global terminal_info configuration
    return terminal_info.config.relay_settings.relay_status == RELAY_STATUS_ON;
}

void relay_manager_reset_state(void)
{
    // Relay manager state reset (no logging needed)
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

const char* relay_trigger_mode_to_string(relay_trigger_mode_t trigger_mode)
{
    switch (trigger_mode) {
        case RELAY_TRIGGER_NONE:
            return "None";
        case RELAY_TRIGGER_MANUAL_COMMAND:
            return "Manual Command";
        case RELAY_TRIGGER_AUTO_CHARGE_OFF_3X:
            return "Auto: 3x Charge Off";
        case RELAY_TRIGGER_AUTO_CHARGE_BLE:
            return "Auto: Charge Off + BLE Disconnect";
        case RELAY_TRIGGER_AUTO_SIM_REMOVE:
            return "Auto: SIM Remove + 3 Packets";
        case RELAY_TRIGGER_SERVICE_MODE:
            return "Service Mode";
        default:
            return "Unknown";
    }
}

void relay_manager_turn_off_callback(void)
{
    relay_manager_turn_off();
}
