#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Auto relay trigger scenarios (for reference only)
 */
typedef enum {
    AUTO_RELAY_SCENARIO_CHARGE_OFF_3X,     // 3 continuous charge off packets
    AUTO_RELAY_SCENARIO_CHARGE_OFF_BLE,    // 1 charge off + BLE disconnect + 20s timer
    AUTO_RELAY_SCENARIO_SIM_REMOVE_3X      // SIM remove + 3 continuous packets
} auto_relay_scenario_t;

/**
 * @brief Initializes the automatic relay manager.
 * 
 * This should be called once at startup after mode_manager_init().
 * 
 * @return 0 on success, negative error code on failure.
 */
int auto_relay_manager_init(void);

/**
 * @brief Notifies the manager about a charge off packet received.
 * 
 * This handles scenarios a) and b) based on current state.
 */
void auto_relay_notify_charge_off(void);

/**
 * @brief Notifies the manager about a charge on packet received.
 * 
 * This cancels any pending automatic relay activation.
 */
void auto_relay_notify_charge_on(void);

/**
 * @brief Notifies the manager about BLE connection status change.
 * 
 * @param connected true if BLE is connected, false if disconnected
 */
void auto_relay_notify_ble_status(bool connected);

/**
 * @brief Notifies the manager about SIM card status change.
 * 
 * @param sim_present true if SIM is present, false if removed
 */
void auto_relay_notify_sim_status(bool sim_present);

/**
 * @brief Notifies the manager about any packet received (for SIM monitoring).
 * 
 * This is used for scenario c) to monitor 3 continuous packets after SIM remove.
 */
void auto_relay_notify_packet_received(void);

/**
 * @brief Processes the automatic relay logic.
 * 
 * This should be called periodically from the main loop to check
 * if timers have expired and trigger relay if needed.
 */
void auto_relay_process(void);

/**
 * @brief Checks if automatic relay is currently active (any timer running).
 * 
 * @return true if any automatic relay timer is active, false otherwise
 */
bool auto_relay_is_active(void);

/**
 * @brief Gets the current active scenario (for debugging).
 * 
 * @return The currently active auto relay scenario
 */
auto_relay_scenario_t auto_relay_get_active_scenario(void);

/**
 * @brief Cancels any pending automatic relay timer.
 * 
 * This should be called when relay is triggered by other means
 * to prevent double triggering.
 */
void auto_relay_cancel_timer(void);

/**
 * @brief Resets all auto relay state.
 * 
 * This should be called when mode changes or system resets.
 */
void auto_relay_reset_state(void);

/**
 * @brief Checks for SIM status changes and updates accordingly.
 * 
 * This should be called periodically to detect SIM insert/remove events.
 * The function analyzes the peripheral status field to determine SIM presence.
 */
void auto_relay_check_sim_status(void);

#ifdef __cplusplus
}
#endif