#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "core/terminal_info.h"
#include "management/event_notify_manager.h"



// ============================================================================
// SIREN HARDWARE FUNCTIONS
// ============================================================================

/**
 * @brief Initialize siren hardware and restore state from storage
 * 
 * @return 0 on success, negative error code on failure
 */
int siren_manager_init(void);

/**
 * @brief Turn ON the siren with specified source
 * 
 * @param source The source that triggered the siren
 * @return true if successful, false if failed
 */
bool siren_manager_turn_on(event_source_t source);

/**
 * @brief Turn OFF the siren
 */
void siren_manager_turn_off(void);

/**
 * @brief Check if siren is currently on
 * 
 * @return true if siren is on, false if off
 */
bool siren_manager_is_on(void);

// ============================================================================
// AUTO SIREN LOGIC FUNCTIONS
// ============================================================================

// Note: siren_manager_turn_on() is used directly as callback (no conversion needed)

/**
 * @brief Turn off siren (callback for event_notify_manager)
 */
void siren_manager_turn_off_callback(void);

/**
 * @brief Process automatic siren logic (call from main loop)
 * 
 * This handles the 2-minute auto-off timer only
 */
void siren_manager_process_auto_logic(void);

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

// Note: Using event_source_to_string() from event_notify_manager.h instead

/**
 * @brief Reset siren manager state
 */
void siren_manager_reset_state(void);

/**
 * @brief Check if siren timer is currently active
 * 
 * @return true if siren timer is active, false otherwise
 */
bool siren_manager_is_timer_active(void);

#ifdef __cplusplus
}
#endif
