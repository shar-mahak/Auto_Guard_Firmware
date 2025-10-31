#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- System Command Handlers ---

/**
 * @brief Handle FACTORYRESET command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_factory_reset(int value, uint8_t *rsp_len);

/**
 * @brief Handle GETINFO command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes (device status information)
 */
uint8_t *handle_get_info(int value, uint8_t *rsp_len);

/**
 * @brief Handle RESET command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes (may not return if reset happens immediately)
 */
uint8_t *handle_reset(int value, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif

