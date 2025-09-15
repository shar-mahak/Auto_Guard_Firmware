#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int cmd_siron_init(void);

/**
 * @brief Turns the siren ON.
 */
void siren_turn_on(void);

/**
 * @brief Turns the siren OFF.
 */
void siren_turn_off(void);

uint8_t *handle_siren_on(int value, uint8_t *rsp_len);
uint8_t *handle_siren_off(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif