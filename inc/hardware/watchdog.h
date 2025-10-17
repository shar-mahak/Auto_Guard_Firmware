#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief Watchdog status enumeration
 */
typedef enum {
    WATCHDOG_STATUS_DISABLED = 0,
    WATCHDOG_STATUS_ENABLED,
    WATCHDOG_STATUS_ERROR
} watchdog_status_t;

/**
 * @brief Initialize the hardware watchdog timer
 * 
 * @return int 0 on success, negative error code on failure
 */
int watchdog_init(void);

/**
 * @brief Enable the watchdog timer
 * 
 * @return int 0 on success, negative error code on failure
 */
int watchdog_enable(void);

/**
 * @brief Disable the watchdog timer
 * 
 * @return int 0 on success, negative error code on failure
 */
int watchdog_disable(void);

/**
 * @brief Feed the watchdog (reset the timer)
 * 
 * This function must be called periodically to prevent the watchdog from
 * timing out and resetting the system.
 * 
 * @return int 0 on success, negative error code on failure
 */
int watchdog_feed(void);

/**
 * @brief Get the current watchdog status
 * 
 * @return watchdog_status_t Current watchdog status
 */
watchdog_status_t watchdog_get_status(void);

/**
 * @brief Get the remaining time until watchdog timeout
 * 
 * @return uint32_t Remaining time in milliseconds, 0 if not available
 */
uint32_t watchdog_get_remaining_time(void);

/**
 * @brief Set watchdog timeout
 * 
 * @param timeout_ms New timeout value in milliseconds
 * @return int 0 on success, negative error code on failure
 */
int watchdog_set_timeout(uint32_t timeout_ms);

/**
 * @brief Check if watchdog is supported on this platform
 * 
 * @return bool true if watchdog is supported, false otherwise
 */
bool watchdog_is_supported(void);

/**
 * @brief Get watchdog information
 * 
 * @param min_timeout_ms Minimum supported timeout in milliseconds
 * @param max_timeout_ms Maximum supported timeout in milliseconds
 * @return int 0 on success, negative error code on failure
 */
int watchdog_get_info(uint32_t *min_timeout_ms, uint32_t *max_timeout_ms);

#ifdef __cplusplus
}
#endif
