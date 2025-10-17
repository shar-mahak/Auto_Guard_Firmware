#include <zephyr/logging/log.h>
#include <string.h>
#include <stdlib.h>

#include "command/cmd_table.h"
#include "command/cmd_handler.h"
#include "utils/input_validation.h"

LOG_MODULE_REGISTER(cmd_handler, LOG_LEVEL_INF);

// --- Constants ---
#define INVALID_CMD_RESPONSE "Invalid Command"

// --- Static Buffers ---
static char cmd_buffer[MAX_CMD_LEN];
static char value_buffer[MAX_CMD_LEN];
static const char *current_full_cmd = NULL;
static const uint8_t invalid_response[] = INVALID_CMD_RESPONSE;

// --- Static Helper Functions ---

/**
 * @brief Extract command and value from input string
 * @param input Input command string
 * @param cmd_out Output buffer for command
 * @param cmd_max_len Maximum length of command buffer
 * @param value_out Output parameter for numeric value
 * @return Validation result
 */
static validation_result_t extract_command_value(const char *input, char *cmd_out, size_t cmd_max_len, int *value_out)
{
    // Input validation
    if (!input || !cmd_out || !value_out) {
        LOG_ERR("CMD: NULL pointer in extract_command_value");
        return VALIDATION_ERROR_NULL_POINTER;
    }

    // Validate input string
    validation_result_t result = validate_string(input, MAX_CMD_LEN);
    if (result != VALIDATION_SUCCESS) {
        LOG_ERR("CMD: Input validation failed: %s", validation_error_message(result));
        return result;
    }

    const char *comma_pos = strchr(input, ',');
    if (comma_pos) {
        // Command with value
        size_t cmd_len = comma_pos - input;
        if (cmd_len >= cmd_max_len) {
            cmd_len = cmd_max_len - 1;
        }
        
        memcpy(cmd_out, input, cmd_len);
        cmd_out[cmd_len] = '\0';
        
        // Extract value part
        const char *value_start = comma_pos + 1;
        size_t value_len = strlen(value_start);
        if (value_len >= MAX_CMD_LEN) {
            value_len = MAX_CMD_LEN - 1;
        }
        
        memcpy(value_buffer, value_start, value_len);
        value_buffer[value_len] = '\0';
        
        // Validate value based on command type
        if (strcmp(cmd_out, "SETMAC") == 0) {
            result = validate_mac_address_string(value_start, MAX_CMD_LEN);
        } else {
            result = validate_command_value(value_start, MAX_CMD_LEN, 0, 999999);
        }
        
        if (result != VALIDATION_SUCCESS) {
            LOG_ERR("CMD: Value validation failed: %s", validation_error_message(result));
            return result;
        }
        
        // Convert numeric value
        *value_out = (int)strtol(value_start, NULL, 10);
    } else {
        // Command without value
        strncpy(cmd_out, input, cmd_max_len - 1);
        cmd_out[cmd_max_len - 1] = '\0';
        value_buffer[0] = '\0';
        *value_out = 0;
    }

    return VALIDATION_SUCCESS;
}

// --- Public Functions ---

/**
 * @brief Process incoming command and dispatch to appropriate handler
 * @param cmd_raw Raw command string
 * @param rsp_len Pointer to response length
 * @return Response content or NULL on error
 */
uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    if (!cmd_raw || !rsp_len) {
        LOG_ERR("CMD: NULL input to process_cmd");
        return NULL;
    }

    LOG_DBG("CMD: Processing command: %s", cmd_raw);

    // Store full command for handlers that need it
    current_full_cmd = cmd_raw;

    // Extract command and value with validation
    int value = 0;
    validation_result_t result = extract_command_value(cmd_raw, cmd_buffer, sizeof(cmd_buffer), &value);
    if (result != VALIDATION_SUCCESS) {
        LOG_ERR("CMD: Extraction failed: %s", validation_error_message(result));
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    // Find command handler
    const command_entry_t *entry = get_command_entry(cmd_buffer);
    if (!entry) {
        LOG_WRN("CMD: Unknown command: %s", cmd_buffer);
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    // Dispatch to handler
    uint8_t *response = entry->handler(value, rsp_len);
    if (!response) {
        LOG_ERR("CMD: Handler returned NULL for: %s", cmd_buffer);
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    LOG_DBG("CMD: Command processed successfully: %s", cmd_buffer);
    return response;
}

/**
 * @brief Get the current full command string
 * @return Full command string or NULL
 */
const char *get_current_full_command(void)
{
    return current_full_cmd;
}

/**
 * @brief Get the current command value string
 * @return Command value string or NULL if no value
 */
const char *get_current_command_value(void)
{
    return value_buffer[0] != '\0' ? value_buffer : NULL;
}