#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Defines the operational modes of the device.
 */
typedef enum {
    MODE_MANUAL,    /**< Manual control mode */
    MODE_AUTOMATIC, /**< Automatic operation mode */
    MODE_SERVICE    /**< Service/maintenance mode */
} device_mode_t;

/**
 * @brief Initializes the mode manager.
 *
 * This should be called at startup after storage_init(). It loads the last
 * saved mode from non-volatile storage or sets a default if none is found.
 *
 * @return 0 on success, or a negative error code on failure.
 */
int mode_manager_init(void);

/**
 * @brief Sets the current operational mode of the device.
 *
 * @param mode The new mode to set. Must be one of enum type device_mode_t:
 *                     MODE_MANUAL, MODE_AUTOMATIC, or MODE_SERVICE.
 */
void mode_manager_set_mode(device_mode_t mode);

/**
 * @brief Gets the current operational mode of the device.
 *
 * @return The current device_mode_t.
 */
device_mode_t mode_manager_get_mode(void);

#ifdef __cplusplus
}
#endif
