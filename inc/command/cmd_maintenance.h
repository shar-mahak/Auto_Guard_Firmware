#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Handler for enabling maintenance mode.
 *
 * @param value The value associated with the command (if any).
 * @param rsp_len Pointer to store the length of the response.
 * @return uint8_t* Pointer to the response data.
 */
uint8_t *handle_maintenance_enable(int value, uint8_t *rsp_len);

/**
 * @brief Handler for disabling maintenance mode.
 *
 * @param value The value associated with the command (if any).
 * @param rsp_len Pointer to store the length of the response.
 * @return uint8_t* Pointer to the response data.
 */
uint8_t *handle_maintenance_disable(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif