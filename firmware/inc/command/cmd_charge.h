#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Charge Command Handlers ---

/**
 * @brief Handle CHARGEON command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_charge_on(int value, uint8_t *rsp_len);

/**
 * @brief Handle CHARGEOFF command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_charge_off(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif