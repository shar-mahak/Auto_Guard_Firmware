#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CMD_LEN 32  // Reduced for RAM optimization


uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len);

/**
 * @brief Get the full command string for handlers that need it
 * @return Pointer to the full command string, or NULL if not available
 */
const char *get_current_full_command(void);

/**
 * @brief Get the value part of the command as a string
 * @return Pointer to the value string, or NULL if no value part
 */
const char *get_current_command_value(void);

#ifdef __cplusplus
}
#endif