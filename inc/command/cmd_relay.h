#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

int cmd_relay_init(void);

/**
 * @brief Checks if the relay should be turned off or not based on the current speed.
 * 
 * @return returns false if speed is greater than @ref SPEED_THRESHOLD, turns relay ON and returns true otherwise.
 */
bool relay_trigger_with_speed_check(void);

/**
 * @brief Turns ON the GPIO designated for realy pin.
 * 
 * Operation steps:
 * 1) Verify required GPIO devices (scr_realy, boost_enable) are ready.
 * 2) Initialize PWM at a low duty cycle (e.g., 5%).
 * 3) Assert boost_enable low to allow boost stage control.
 * 4) Loop:
 *    - Read boost and ignition voltages via ADC.
 *    - If boost >= ign + margin, set SCR relay and exit.
 *    - Otherwise increase duty by 5%, apply via PWM, wait to settle.
 *    - Stop once duty reaches 100% or on error.
 * 5) Save and log relay status.
 */
void relay_turn_on(void);

/**
 * @brief Turns OFF the GPIO designated for realy pin.
 */
void relay_turn_off(void);

uint8_t *handle_relay_on(int value, uint8_t *rsp_len);
uint8_t *handle_relay_off(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif