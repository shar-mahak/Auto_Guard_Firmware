#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Handler for enabling protection mode.
 *
 * @param value The value associated with the command (if any).
 * @param rsp_len Pointer to store the length of the response.
 * @return uint8_t* Pointer to the response data.
 */
uint8_t *handle_protect_enable(int value, uint8_t *rsp_len);

/**
 * @brief Handler for disabling protection mode.
 *
 * @param value The value associated with the command (if any).
 * @param rsp_len Pointer to store the length of the response.
 * @return uint8_t* Pointer to the response data.
 */
uint8_t *handle_protect_disable(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif