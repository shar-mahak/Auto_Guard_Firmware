#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <stdbool.h>
#include <string.h>

#include "management/relay_manager.h"
#include "hardware/led_manager.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include "management/storage.h"

LOG_MODULE_REGISTER(relay_manager, LOG_LEVEL_INF);

// ============================================================================
// CONFIGURATION
// ============================================================================
#define RELAY_STATUS_OFF 0
#define RELAY_STATUS_ON  1

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================
static const struct gpio_dt_spec boost_enable = GPIO_DT_SPEC_GET(DT_ALIAS(boostenable), gpios);
static const struct gpio_dt_spec scr_realy = GPIO_DT_SPEC_GET(DT_ALIAS(scr), gpios);

// ============================================================================
// RELAY CONFIGURATION
// ============================================================================
#define SPEED_THRESHOLD 10           // Speed threshold for relay operation (km/h)
#define SPEED_VALIDITY_WINDOW_MS 20000  // Speed must be within 20 seconds to be valid

// ============================================================================
// SYNCHRONIZATION
// ============================================================================
// Mutex to prevent race conditions when multiple auto scenarios trigger simultaneously
static struct k_mutex relay_operation_mutex;

// ============================================================================
// EXTERNAL REFERENCES
// ============================================================================
extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info;

// ============================================================================
// PUBLIC API FUNCTIONS
// ============================================================================
int relay_init(void)
{
    // Configure GPIOs
    if (!device_is_ready(boost_enable.port)) {
        LOG_ERR("BOOST GPIO: NOT READY");
        return -ENODEV;
    }

    int err = gpio_pin_configure_dt(&boost_enable, GPIO_OUTPUT_INACTIVE);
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

    // Initialize mutex for relay operations synchronization
    k_mutex_init(&relay_operation_mutex);

    //Make relay off by default
    err = gpio_pin_set_dt(&scr_realy, 0);
    if (err) {
         LOG_ERR("Failed to clear scr_realy GPIO: %d", err);
         return err;
    }

    // Post reboot: Hardware defaults to OFF state (default safe state)
    // Check if relay was ON in storage - set pending flag but keep hardware OFF
    if (terminal_info.config.relay_settings.relay_status == RELAY_STATUS_ON) {
        LOG_INF("RELAY: PENDING RESTORE (trigger: %s)",
                relay_trigger_mode_to_string((relay_trigger_mode_t)terminal_info.config.relay_settings.relay_triggered_mode));
        terminal_info.config.relay_settings.relay_status = RELAY_STATUS_OFF;
        terminal_info.config.relay_settings.relay_on_pending = true;
        storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    }

    LOG_INF("RM: OK");
    return 0;
}

bool relay_turn_on(event_source_t source)
{
    LOG_INF("RELAY: TRY ON (%s)", event_source_to_string(source));

    // Acquire mutex to prevent race conditions with simultaneous auto scenarios
    if (k_mutex_lock(&relay_operation_mutex, K_NO_WAIT) != 0) {
        LOG_WRN("RELAY: Operation in progress, skipping duplicate turn-on request");
        return false;
    }

    // Check if relay is already ON (idempotent operation)
    // If already ON, the first trigger source "wins" - don't overwrite it
    if (terminal_info.config.relay_settings.relay_status == RELAY_STATUS_ON) {
        LOG_INF("RELAY: Already ON (trigger: %s), ignoring duplicate request",
                relay_trigger_mode_to_string((relay_trigger_mode_t)terminal_info.config.relay_settings.relay_triggered_mode));
        k_mutex_unlock(&relay_operation_mutex);
        return true; // Return true since relay is already in desired state
    }

    // Check if speed is valid (time window and threshold)
    if (!relay_is_speed_valid()) {
        LOG_WRN("RELAY: Cannot turn on - speed check failed");
        k_mutex_unlock(&relay_operation_mutex);
        return false;
    }

    // Hardware GPIO control
    if (!device_is_ready(scr_realy.port)) {
        LOG_ERR("SCR: NOT READY");
        k_mutex_unlock(&relay_operation_mutex);
        return false;
    }
    if (!device_is_ready(boost_enable.port)) {
        LOG_ERR("BOOST: NOT READY");
        k_mutex_unlock(&relay_operation_mutex);
        return false;
    }

    gpio_pin_set_dt(&scr_realy, 1);
    gpio_pin_set_dt(&boost_enable, 1);
    k_msleep(1000);
    gpio_pin_set_dt(&boost_enable, 0);

    // Update device config with relay status and source
    terminal_info.config.relay_settings.relay_status = RELAY_STATUS_ON;
    terminal_info.config.relay_settings.relay_triggered_mode = (relay_trigger_mode_t)source;
    terminal_info.config.relay_settings.relay_on_pending = false;
    
    // Save only the config (persistent data)
    storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    
    k_mutex_unlock(&relay_operation_mutex);
    
    // Update Green LED (OFF when relay is ON)
    led_update_green(false);
    
    LOG_INF("RELAY: ON (%s)", event_source_to_string(source));
    return true;
}


void relay_turn_off(void)
{
    // Acquire mutex to prevent race conditions with simultaneous operations
    if (k_mutex_lock(&relay_operation_mutex, K_NO_WAIT) != 0) {
        LOG_WRN("RELAY: Operation in progress, skipping turn-off request");
        return;
    }

    if (!device_is_ready(scr_realy.port)) {
        LOG_ERR("SCR: NOT READY");
        k_mutex_unlock(&relay_operation_mutex);
        return;
    }

    int err = gpio_pin_set_dt(&scr_realy, 0);
    if (err) {
        LOG_ERR("Failed to clear scr_realy GPIO: %d", err);
        k_mutex_unlock(&relay_operation_mutex);
        return;
    }

    // Clear pending restore flag - user explicitly turned off relay
    terminal_info.config.relay_settings.relay_on_pending = false;

    // Update device config with relay status and source
    terminal_info.config.relay_settings.relay_status = RELAY_STATUS_OFF;
    terminal_info.config.relay_settings.relay_triggered_mode = RELAY_TRIGGER_NONE;
    
    // Save only the config (persistent data)
    storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    
    k_mutex_unlock(&relay_operation_mutex);
    
    // Update Green LED (ON when relay is OFF)
    led_update_green(true);
    
    LOG_INF("RELAY: OFF");
}

bool relay_restore_if_valid(void)
{
    // Check if there's a pending restoration
    if (!terminal_info.config.relay_settings.relay_on_pending) {
        return false;
    }
    
    // Speed is valid - restore relay state
    // relay_turn_on() handles storage save and clears relay_on_pending
    LOG_INF("RELAY: TRYING RESTORE ON");
    
    // Note: Speed check will be done again in relay_turn_on(), which is redundant but harmless
    return relay_turn_on((event_source_t)terminal_info.config.relay_settings.relay_triggered_mode);
}

bool relay_is_speed_valid(void)
{
    // Check if speed was ever received
    if (peripheral_info.speed_last_update_ms == 0) {
        return false;
    }
    
    // Check if speed is within time validity window (20 seconds)
    uint32_t current_time = k_uptime_get();
    uint32_t time_since_update = current_time - peripheral_info.speed_last_update_ms;
    
    if (time_since_update > SPEED_VALIDITY_WINDOW_MS) {
        LOG_WRN("RELAY: Speed too old (%lu ms)", (unsigned long)time_since_update);
        return false;
    }
    
    // Check if speed is below threshold (< 10 km/h)
    if (peripheral_info.speed >= SPEED_THRESHOLD) {
        LOG_WRN("RELAY: Speed too high (%d km/h)", peripheral_info.speed);
        return false;
    }
    
    return true;
}

bool relay_is_on(void)
{
    // Use global terminal_info configuration
    return terminal_info.config.relay_settings.relay_status == RELAY_STATUS_ON;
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

