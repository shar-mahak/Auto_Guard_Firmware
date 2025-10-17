#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Initialization ---

/**
 * @brief Initialize relay command module
 * @return 0 on success, negative error code on failure
 */
int cmd_relay_init(void);

// --- Command Handlers ---

/**
 * @brief Handle RELAYON command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_relay_on(int value, uint8_t *rsp_len);

/**
 * @brief Handle RELAYOFF command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_relay_off(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif