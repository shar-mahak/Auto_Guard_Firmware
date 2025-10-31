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

bool watchdog_is_supported(void);

#ifdef __cplusplus
}
#endif
