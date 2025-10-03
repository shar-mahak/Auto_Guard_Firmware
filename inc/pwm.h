#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief PWM_PERIOD sets the frequency of the pwm wave
 * it is defined here in us, Frequency = 1/PWM_PERIOD
 */
#define PWM_PERIOD   PWM_USEC(20)

/**
 * @brief Initialize the pwm library 
 * Checks if the device tree pointer is ready or not
 * 
 * @return -1 if not ready 0 otherwise
 */
int pwm_init();

/**
 * @brief Changes the duty cycle of the pwm wave.
 * @param[in] duty_cycle Duty cycle of the pwm wave range from 0 to 100.
 * @return -1 If Invalid duty cycle is passed,
 * zephyr err if error in pwm_set_dt, 0 Otherwise 
 */
int set_pwm_dutycycle(uint8_t duty_cycle);

#ifdef __cplusplus
}
#endif