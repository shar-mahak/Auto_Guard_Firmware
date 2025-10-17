#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "core/terminal_info.h"  // For event_notify_config_t

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// EVENT NOTIFY MANAGER CONFIGURATION
// ============================================================================

// ============================================================================
// EVENT TYPES AND SOURCES
// ============================================================================

/**
 * @brief Event types that can trigger relay/siren
 */
typedef enum {
    EVENT_TYPE_CHARGE_OFF = 0,     ///< Charge off packet received
    EVENT_TYPE_CHARGE_ON,          ///< Charge on packet received
    EVENT_TYPE_BLE_CONNECTED,      ///< BLE connection established
    EVENT_TYPE_BLE_DISCONNECTED,   ///< BLE connection lost
    EVENT_TYPE_SIM_REMOVED,        ///< SIM card removed
    EVENT_TYPE_SIM_INSERTED,       ///< SIM card inserted
    EVENT_TYPE_PACKET_RECEIVED,    ///< Any packet received
    EVENT_TYPE_MANUAL_COMMAND,     ///< Manual command received
    EVENT_TYPE_SERVICE_MODE        ///< Service mode command
} event_type_t;

/**
 * @brief Event sources for tracking how relay/siren was triggered
 */
typedef enum {
    EVENT_SOURCE_NONE = 0,                    ///< No source
    EVENT_SOURCE_MANUAL_COMMAND,              ///< Manual command (RELAYON/SRNON)
    EVENT_SOURCE_AUTO_CHARGE_OFF_3X,         ///< Auto: 3 charge off packets
    EVENT_SOURCE_AUTO_CHARGE_BLE,             ///< Auto: charge off + BLE disconnect
    EVENT_SOURCE_AUTO_SIM_REMOVE,             ///< Auto: SIM remove + 3 packets
    EVENT_SOURCE_SERVICE_MODE                 ///< Service mode
} event_source_t;

// ============================================================================
// CALLBACK FUNCTION TYPES
// ============================================================================

/**
 * @brief Callback function type for relay notifications
 * 
 * @param source The event source that triggered the relay
 * @return true if relay was successfully turned on, false otherwise
 */
typedef bool (*relay_notify_callback_t)(event_source_t source);

/**
 * @brief Callback function type for siren notifications
 * 
 * @param source The event source that triggered the siren
 * @return true if siren was successfully turned on, false otherwise
 */
typedef bool (*siren_notify_callback_t)(event_source_t source);

/**
 * @brief Callback function type for turn off notifications
 */
typedef void (*turn_off_callback_t)(void);

// ============================================================================
// PUBLIC API FUNCTIONS
// ============================================================================

/**
 * @brief Initialize the event notify manager
 * 
 * @return int 0 on success, negative error code on failure
 */
int event_notify_manager_init(void);

/**
 * @brief Register relay manager callbacks
 * 
 * @param turn_on_cb Callback for turning relay on
 * @param turn_off_cb Callback for turning relay off
 * @return int 0 on success, negative error code on failure
 */
int event_notify_manager_register_relay_callbacks(relay_notify_callback_t turn_on_cb, turn_off_callback_t turn_off_cb);

/**
 * @brief Register siren manager callbacks
 * 
 * @param turn_on_cb Callback for turning siren on
 * @param turn_off_cb Callback for turning siren off
 * @return int 0 on success, negative error code on failure
 */
int event_notify_manager_register_siren_callbacks(siren_notify_callback_t turn_on_cb, turn_off_callback_t turn_off_cb);

/**
 * @brief Process an event (main entry point for all events)
 * 
 * @param event_type Type of event that occurred
 * @param data Optional event data (can be NULL)
 * @return int 0 on success, negative error code on failure
 */
int event_notify_manager_process_event(event_type_t event_type, const void *data);

/**
 * @brief Process automatic event logic (call from main loop)
 * 
 * This handles timeouts and automatic triggers
 */
void event_notify_manager_process_auto_logic(void);

/**
 * @brief Reset event notify manager state
 */
void event_notify_manager_reset_state(void);


// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * @brief Get human-readable string for event type
 * 
 * @param event_type The event type
 * @return const char* Human-readable description
 */
const char* event_type_to_string(event_type_t event_type);

/**
 * @brief Get human-readable string for event source
 * 
 * @param event_source The event source
 * @return const char* Human-readable description
 */
const char* event_source_to_string(event_source_t event_source);

#ifdef __cplusplus
}
#endif
