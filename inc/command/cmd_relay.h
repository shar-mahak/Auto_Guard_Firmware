#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

int cmd_relay_init(void);

bool relay_trigger_with_speed_check(void);

/**
 * @brief Turns the relay OFF.
 */
void relay_turn_off(void);

uint8_t *handle_relay_on(int value, uint8_t *rsp_len);
uint8_t *handle_relay_off(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif