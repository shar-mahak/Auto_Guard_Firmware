#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "terminal_info.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// DEVICE MANAGER CONFIGURATION
// ============================================================================


/**
 * @brief Module initialization status
 */
typedef struct {
    bool storage_init_failed;
    bool terminal_info_init_failed;
    bool peripheral_info_init_failed;
    bool watchdog_init_failed;
    bool pwm_init_failed;
    bool adc_init_failed;
    bool led_init_failed;
    bool event_notify_init_failed;
    bool relay_manager_init_failed;
    bool siren_manager_init_failed;
    bool relay_callbacks_failed;
    bool siren_callbacks_failed;
    bool ble_manager_init_failed;
    bool gatt_service_init_failed;
    bool relay_commands_init_failed;
    bool mac_commands_init_failed;
} device_init_status_t;

/**
 * @brief Device initialization result
 */
typedef struct {
    bool success;                           /**< Overall initialization success */
    device_init_status_t failed_modules;    /**< List of failed modules */
    int total_failures;                     /**< Total number of failed modules */
} device_init_result_t;

/**
 * @brief Device state enumeration
 */
typedef enum {
    DEVICE_STATE_INITIALIZING = 0,
    DEVICE_STATE_READY,
    DEVICE_STATE_RUNNING,
    DEVICE_STATE_ERROR,
    DEVICE_STATE_SHUTDOWN
} device_state_t;


/**
 * @brief Initialize the device manager and all subsystems
 * 
 * @return device_init_result_t Initialization result with list of failed modules
 */
device_init_result_t device_manager_init(void);

/**
 * @brief Start the device (begin main operation)
 * 
 * @return int 0 on success, negative error code on failure
 */
int device_manager_start(void);

/**
 * @brief Stop the device (shutdown gracefully)
 * 
 * @return int 0 on success, negative error code on failure
 */
int device_manager_stop(void);

/**
 * @brief Get current device state
 * 
 * @return device_state_t Current device state
 */
device_state_t device_manager_get_state(void);

/**
 * @brief Process device main loop (call from main loop)
 * 
 * This function handles the main device operation including:
 * - ADC monitoring
 * - Auto relay processing
 * - Watchdog feeding
 * - System health monitoring
 */
void device_manager_process(void);

/**
 * @brief Get device uptime in milliseconds
 * 
 * @return uint32_t Device uptime in milliseconds
 */
uint32_t device_manager_get_uptime_ms(void);

/**
 * @brief Check if device is ready for operation
 * 
 * @return bool true if device is ready, false otherwise
 */
bool device_manager_is_ready(void);

/**
 * @brief Get device initialization error message
 * 
 * @param result Initialization result code
 * @return const char* Human-readable error message
 */
const char* device_manager_get_error_message(device_init_result_t result);

/**
 * @brief Get list of failed modules as a string
 * 
 * @param result The initialization result
 * @return const char* Comma-separated list of failed modules
 */
const char* device_manager_get_failed_modules(device_init_result_t result);

// Removed unused device_manager_update_device_name function

/**
 * @brief Print comprehensive device status information
 * 
 * This function prints all terminal info with current values including:
 * - Device information (name, uptime, state)
 * - MAC addresses (device and whitelisted)
 * - Device mode (manual/automatic/service)
 * - Relay and siren status with mode indication (auto/manual)
 * - Voltage readings
 * - Connection status
 * - Auto mode status
 * - Storage and watchdog information
 */
void device_manager_print_status(void);


#ifdef __cplusplus
}
#endif
