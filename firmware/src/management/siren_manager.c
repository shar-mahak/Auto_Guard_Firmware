#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <stdbool.h>
#include <string.h>

#include "management/siren_manager.h"
#include "core/terminal_info.h"
#include "management/storage.h"

LOG_MODULE_REGISTER(siren_manager, LOG_LEVEL_INF);

// ============================================================================
// SIREN CONFIGURATION
// ============================================================================

#define SIRON_STATUS_OFF 0
#define SIRON_STATUS_ON  1

// Hardware GPIO definitions
static const struct gpio_dt_spec siren = GPIO_DT_SPEC_GET(DT_ALIAS(siren), gpios);

// ============================================================================
// AUTO SIREN CONFIGURATION
// ============================================================================

#define SIREN_AUTO_OFF_TIMEOUT_MS 120000  // 2 minutes (120 seconds)

// Auto siren logic: siren works independently from relay
// Siren triggers on same events as relay but operates independently
// Siren automatically turns off after 2 minutes in all scenarios

// ============================================================================
// AUTO SIREN STATE VARIABLES
// ============================================================================

// auto_siren_enabled removed - not used in current implementation

// Siren timer state variables
static bool siren_timer_active = false;  // Is the 2-minute timer running?
static int64_t siren_timer_start_time = 0;  // When did the timer start?

// Mutex for synchronizing siren operations (prevent race conditions)
static struct k_mutex siren_operation_mutex;

// ============================================================================
// EXTERNAL REFERENCES
// ============================================================================

extern terminal_info_t terminal_info;

// ============================================================================
// PUBLIC API FUNCTIONS
// ============================================================================

int siren_manager_init(void)
{
    // Configure GPIO
    if (!device_is_ready(siren.port)) {
        LOG_ERR("Siren GPIO port not ready");
        return -ENODEV;
    }
    
    int err = gpio_pin_configure_dt(&siren, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("Failed to configure siren GPIO: %d", err);
        return err;
    }
    
    // Restore siren state from storage
    extern terminal_info_t terminal_info;
    if (terminal_info.runtime.siron_status == SIRON_STATUS_ON) {
        // Restoring siren GPIO to ON state from storage (no logging needed)
        gpio_pin_set_dt(&siren, 1);
        // Start the 2-minute timer
        siren_timer_active = true;
        siren_timer_start_time = k_uptime_get();
    } else {
        // Siren GPIO set to OFF state (no logging needed)
        gpio_pin_set_dt(&siren, 0);
    }
    
    siren_manager_reset_state();
    
    // Initialize mutex for siren operations synchronization
    k_mutex_init(&siren_operation_mutex);
    
    LOG_INF("Siren Manager: OK");
    return 0;
}

bool siren_manager_turn_on(event_source_t source)
{
    LOG_INF("SIREN: TRY ON (%s)", event_source_to_string(source));

    // Acquire mutex to prevent race conditions with simultaneous operations
    if (k_mutex_lock(&siren_operation_mutex, K_NO_WAIT) != 0) {
        LOG_WRN("SIREN: Operation in progress, skipping duplicate turn-on request");
        return false;
    }

    // Check if siren is already ON (idempotent operation)
    extern terminal_info_t terminal_info;
    if (terminal_info.runtime.siron_status == SIRON_STATUS_ON) {
        LOG_INF("SIREN: Already ON, ignoring duplicate request");
        k_mutex_unlock(&siren_operation_mutex);
        return true; // Return true since siren is already in desired state
    }

    if (!device_is_ready(siren.port)) {
        LOG_ERR("SIREN: Device not ready");
        k_mutex_unlock(&siren_operation_mutex);
        return false;
    }

    int err = gpio_pin_set_dt(&siren, 1);
    if (err) {
        LOG_ERR("SIREN: Failed to set GPIO: %d", err);
        k_mutex_unlock(&siren_operation_mutex);
        return false;
    }

    // Update device runtime with siren status and source
    terminal_info.runtime.siron_status = SIRON_STATUS_ON;
    // Note: We could add a siren_triggered_mode field to terminal_info if needed
    
    // Start the 2-minute auto-off timer
    siren_timer_active = true;
    siren_timer_start_time = k_uptime_get();
    
    k_mutex_unlock(&siren_operation_mutex);
    
    LOG_INF("SIREN: ON (%s)", event_source_to_string(source));
    return true;
}

void siren_manager_turn_off(void)
{
    // Acquire mutex to prevent race conditions with simultaneous operations
    if (k_mutex_lock(&siren_operation_mutex, K_NO_WAIT) != 0) {
        LOG_WRN("SIREN: Operation in progress, skipping turn-off request");
        return;
    }

    // Check if siren is already OFF (idempotent operation)
    extern terminal_info_t terminal_info;
    if (terminal_info.runtime.siron_status == SIRON_STATUS_OFF) {
        LOG_INF("SIREN: Already OFF, ignoring duplicate request");
        k_mutex_unlock(&siren_operation_mutex);
        return;
    }

    if (!device_is_ready(siren.port)) {
        LOG_ERR("SIREN: Device not ready");
        k_mutex_unlock(&siren_operation_mutex);
        return;
    }

    int err = gpio_pin_set_dt(&siren, 0);
    if (err) {
        LOG_ERR("SIREN: Failed to clear GPIO: %d", err);
        k_mutex_unlock(&siren_operation_mutex);
        return;
    }

    terminal_info.runtime.siron_status = SIRON_STATUS_OFF;
    
    // Stop the 2-minute auto-off timer
    siren_timer_active = false;
    
    k_mutex_unlock(&siren_operation_mutex);
    
    LOG_INF("SIREN: OFF");
}

bool siren_manager_is_on(void)
{
    extern terminal_info_t terminal_info;
    return terminal_info.runtime.siron_status == SIRON_STATUS_ON;
}

// ============================================================================
// AUTO SIREN LOGIC FUNCTIONS
// ============================================================================

void siren_manager_reset_state(void)
{
    // Reset timer state
    siren_timer_active = false;
    siren_timer_start_time = 0;
    
    // Siren manager state reset (no logging needed)
}

void siren_manager_process_auto_logic(void)
{
    // Use global terminal_info configuration
    device_mode_t current_mode = (device_mode_t)terminal_info.config.mode_settings.mode;
    
    if (current_mode != MODE_AUTOMATIC) {
        return; // Only process in automatic mode
    }
    
    // Try to acquire mutex (non-blocking) to check timer state
    if (k_mutex_lock(&siren_operation_mutex, K_NO_WAIT) != 0) {
        // Operation in progress, skip timer check this iteration
        return;
    }
    
    // Check timer state while holding mutex (read timer_start_time atomically)
    bool timer_expired = false;
    if (siren_timer_active) {
        extern terminal_info_t terminal_info;
        if (terminal_info.runtime.siron_status == SIRON_STATUS_ON) {
            int64_t now = k_uptime_get();
            int64_t elapsed = now - siren_timer_start_time; // Read while holding mutex
            
            if (elapsed >= SIREN_AUTO_OFF_TIMEOUT_MS) {
                timer_expired = true;
            }
        }
    }
    
    k_mutex_unlock(&siren_operation_mutex);
    
    // If timer expired, call turn_off (which will acquire mutex internally)
    if (timer_expired) {
        LOG_INF("SIREN: 2-minute timer expired - turning off automatically");
        siren_manager_turn_off();
    }
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

bool siren_manager_is_timer_active(void)
{
    return siren_timer_active;
}

// Note: Using event_source_to_string() from event_notify_manager.h
// Note: siren_manager_turn_on() is used directly as callback (no conversion needed)

void siren_manager_turn_off_callback(void)
{
    siren_manager_turn_off();
}
