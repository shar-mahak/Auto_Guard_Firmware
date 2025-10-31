#include <zephyr/logging/log.h>
#include <string.h>
#include <stdlib.h>

#include "command/cmd_table.h"
#include "command/cmd_handler.h"
#include "utils/input_validation.h"

LOG_MODULE_REGISTER(cmd_handler, LOG_LEVEL_INF);

#define INVALID_CMD_RESPONSE "Invalid Command"

static char cmd_buffer[MAX_CMD_LEN];
static char value_buffer[MAX_CMD_LEN];
static const char *current_full_cmd = NULL;
static const uint8_t invalid_response[] = INVALID_CMD_RESPONSE;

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

uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    if (!cmd_raw || !rsp_len) {
        LOG_ERR("CMD: NULL input");
        return NULL;
    }

    current_full_cmd = cmd_raw;

    int value = 0;
    validation_result_t result = extract_command_value(cmd_raw, cmd_buffer, sizeof(cmd_buffer), &value);
    if (result != VALIDATION_SUCCESS) {
        LOG_DBG("CMD: Extraction failed");
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    const command_entry_t *entry = get_command_entry(cmd_buffer);
    if (!entry) {
        LOG_DBG("CMD: Unknown: %s", cmd_buffer);
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    uint8_t *response = entry->handler(value, rsp_len);
    if (!response) {
        LOG_ERR("CMD: Handler NULL");
        *rsp_len = sizeof(invalid_response) - 1;
        return (uint8_t *)invalid_response;
    }

    return response;
}

const char *get_current_full_command(void)
{
    return current_full_cmd;
}

const char *get_current_command_value(void)
{
    return value_buffer[0] != '\0' ? value_buffer : NULL;
}