#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CMD_LEN 50

/**
 * @brief Extract command string and an optional integer value from input string.
 *
 * This function parses the input string to extract a command substring and an
 * associated integer value if present. The input string format is expected to be
 * either:
 *    "<command>"
 * or
 *    "<command>,<value>"
 *
 * The command substring will be copied into the provided buffer, truncated if necessary
 * to fit within `cmd_max_len` (including null terminator). If a comma is found, the
 * integer value following it will be parsed and stored in `value_out`.
 *
 * @param input Pointer to null-terminated input string containing the command optionally
 *              followed by a comma and an integer value.
 * @param cmd_out[out] Pointer to buffer where the extracted command will be stored as a null-
 *                terminated string.
 * @param cmd_max_len Size of the `cmd_out` buffer in bytes, including space for null terminator.
 * @param value_out[out] Pointer to integer where the parsed value will be stored. If no value is
 *                  present, 0 will be assigned.
 *
 * @note If the command substring length is longer than `cmd_max_len - 1`, it will be truncated.
 * @note The function does not validate the format of the command or value beyond searching for a comma.
 *
 * Example:
 *   Input: "RELAYON,10"
 *   Output: cmd_out = "RELAYON", value_out = 10
 *
 *   Input: "STATUS"
 *   Output: cmd_out = "STATUS", value_out = 0
 */
// static void extract_command_value(const char *input, char *cmd_out, size_t cmd_max_len, int *value_out);


/**
 * @brief Processes a raw command string and executes the associated command handler.
 *
 * This function parses the input raw command string to extract the command and its
 * optional value. It looks up the command in the command table and calls the
 * corresponding handler function with the parsed value.
 *
 * @param cmd_raw Pointer to a null-terminated raw command string.
 * @param rsp_len[out] Pointer to a uint8_t variable where the length of the response will be stored.
 *
 * @return
 *   - Pointer to a buffer containing the response data.
 *   - If the command is invalid, returns a static buffer containing the "Invalid Command" message.
 *   - Returns NULL and logs an error if input pointers are NULL.
 *
 * @note The caller is responsible for freeing the response buffer except when the returned
 *       pointer is the static "Invalid Command" buffer.
 * 
 * @note The maximum command length is defined by MAX_CMD_LEN.
 *
 * Example usage:
 * @code
 *   uint8_t response_length;
 *   uint8_t *response = process_cmd("RELAYON,10", &response_length);
 *   // use response and response_length
 *   free(response);  // if response is not the static invalid response buffer
 * @endcode
 */
uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len);

/**
 * @brief 
 */
uint8_t *process_cmd_with_imei(const char *cmd_str, const uint8_t *imei_data, uint8_t *rsp_len);

#ifdef __cplusplus
}
#endif