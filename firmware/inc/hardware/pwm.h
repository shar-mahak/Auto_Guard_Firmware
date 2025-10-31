#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// PWM CONFIGURATION CONSTANTS
// ============================================================================

/**
 * @brief PWM period in microseconds (20us = 50kHz frequency)
 * Frequency = 1 / PWM_PERIOD
 */
#define PWM_PERIOD_US 20
#define PWM_PERIOD PWM_USEC(PWM_PERIOD_US)

/* PWM duty cycle limits */
#define PWM_DUTY_CYCLE_MIN 0
#define PWM_DUTY_CYCLE_MAX 100

/* PWM error codes */
#define PWM_ERROR_NOT_INITIALIZED -1
#define PWM_ERROR_INVALID_DUTY_CYCLE -2
#define PWM_ERROR_SET_FAILED -3

// ============================================================================
// PWM FUNCTION DECLARATIONS
// ============================================================================

/**
 * @brief Initialize PWM hardware
 * 
 * @return 0 on success, negative error code on failure
 * @retval PWM_ERROR_NOT_INITIALIZED if PWM device not ready
 */
int pwm_init(void);

/**
 * @brief Set PWM duty cycle
 * 
 * @param[in] duty_cycle Duty cycle percentage (0-100)
 * @return 0 on success, negative error code on failure
 * @retval PWM_ERROR_NOT_INITIALIZED if PWM not initialized
 * @retval PWM_ERROR_INVALID_DUTY_CYCLE if duty cycle is out of range
 * @retval PWM_ERROR_SET_FAILED if PWM set operation fails
 */
int pwm_set_duty_cycle(uint8_t duty_cycle);

#ifdef __cplusplus
}
#endif