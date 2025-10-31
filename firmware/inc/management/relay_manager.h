#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "core/terminal_info.h"
#include "management/event_notify_manager.h"

// ============================================================================
// RELAY HARDWARE FUNCTIONS
// ============================================================================

/**
 * @brief Initialize relay hardware and restore state from storage
 * 
 * @return 0 on success, negative error code on failure
 */
int relay_init(void);

/**
 * @brief Turn ON the relay with specified source
 * 
 * @param source The source that triggered the relay
 * @return true if successful, false if failed (e.g., speed check)
 */
bool relay_turn_on(event_source_t source);

/**
 * @brief Turn OFF the relay
 */
void relay_turn_off(void);

/**
 * @brief Check if speed is valid for relay operation
 * Checks both time validity (within 20 seconds) and speed threshold (< 10 km/h)
 * 
 * @return true if speed is valid (recent update and below threshold), false otherwise
 */
bool relay_is_speed_valid(void);

/**
 * @brief Attempt to restore relay state from storage if speed is valid
 * This is called after speed information is received from connected device.
 * 
 * @return true if relay was restored, false otherwise
 */
bool relay_restore_if_valid(void);



// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

// Note: Using event_source_to_string() from event_notify_manager.h instead

/**
 * @brief Check if auto relay logic is currently active
 * 
 * @return true if any auto relay timer is active, false otherwise
 */
bool relay_is_auto_active(void);

/**
 * @brief Cancel any pending auto relay timers
 */
void relay_cancel_auto_timers(void);

/**
 * @brief Reset all relay manager state
 */
void relay_reset_state(void);

/**
 * @brief Get human-readable string for relay trigger mode
 * 
 * @param trigger_mode The trigger mode
 * @return const char* Human-readable description
 */
const char* relay_trigger_mode_to_string(relay_trigger_mode_t trigger_mode);

#ifdef __cplusplus
}
#endif
