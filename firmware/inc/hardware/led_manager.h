#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// LED CONFIGURATION CONSTANTS
// ============================================================================

/* LED error codes */
#define LED_ERROR_NOT_INITIALIZED -1
#define LED_ERROR_INVALID_LED -2
#define LED_ERROR_GPIO_FAILED -3

// ============================================================================
// LED DEFINITIONS
// ============================================================================

/**
 * @brief LED enumeration
 */
typedef enum {
    LED_RED = 0,    /**< Red LED - Power input voltage indicator (P0.19) */
    LED_GREEN = 1,  /**< Green LED - Relay OFF indicator (P0.11) */
    LED_BLUE = 2,   /**< Blue LED - BLE connection indicator (P0.12) */
    LED_COUNT = 3   /**< Total number of LEDs */
} led_id_t;

// ============================================================================
// LED FUNCTION DECLARATIONS
// ============================================================================

/**
 * @brief Initialize LED hardware and configure all GPIO pins
 * 
 * @return 0 on success, negative error code on failure
 * @retval LED_ERROR_NOT_INITIALIZED if GPIO devices not ready
 * @retval LED_ERROR_GPIO_FAILED if GPIO configuration fails
 */
int led_manager_init(void);

/**
 * @brief Turn on a specific LED
 * 
 * @param led_id LED identifier (LED_RED, LED_GREEN, or LED_BLUE)
 * @return 0 on success, negative error code on failure
 */
int led_on(led_id_t led_id);

/**
 * @brief Turn off a specific LED
 * 
 * @param led_id LED identifier (LED_RED, LED_GREEN, or LED_BLUE)
 * @return 0 on success, negative error code on failure
 */
int led_off(led_id_t led_id);

/**
 * @brief Update LED states based on system conditions
 * 
 * This function should be called periodically to update:
 * - Red LED: Based on ADC_PWR_IN voltage (> 1500mV)
 * - Green LED: Based on relay status (ON when relay is OFF)
 * - Blue LED: Based on BLE connection status
 * 
 * @return 0 on success, negative error code on failure
 */
int led_manager_update(void);

/**
 * @brief Update red LED based on power input voltage
 * 
 * @param voltage_mv Power input voltage in millivolts
 * @return 0 on success, negative error code on failure
 */
int led_update_red(uint32_t voltage_mv);

/**
 * @brief Update green LED based on relay status
 * 
 * @param relay_off true if relay is OFF, false if relay is ON
 * @return 0 on success, negative error code on failure
 */
int led_update_green(bool relay_off);

/**
 * @brief Update blue LED based on BLE connection status
 * 
 * @param ble_connected true if BLE is connected, false otherwise
 * @return 0 on success, negative error code on failure
 */
int led_update_blue(bool ble_connected);

#ifdef __cplusplus
}
#endif

