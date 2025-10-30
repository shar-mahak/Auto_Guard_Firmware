#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Constants ---
#define MAX_CMD_LEN 32  ///< Maximum command string length

// --- Public Functions ---

/**
 * @brief Process incoming command and dispatch to appropriate handler
 * @param cmd_raw Raw command string (e.g., "CHARGEON" or "SETMAC,123456789ABC")
 * @param rsp_len Pointer to response length
 * @return Response content bytes or NULL on error
 */
uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len);

/**
 * @brief Get the current full command string
 * @return Pointer to the full command string, or NULL if not available
 * @note This is useful for handlers that need access to the original command
 */
const char *get_current_full_command(void);

/**
 * @brief Get the value part of the command as a string
 * @return Pointer to the value string, or NULL if no value part
 * @note This is useful for commands like SETMAC that need string values
 */
const char *get_current_command_value(void);

#ifdef __cplusplus
}
#endif