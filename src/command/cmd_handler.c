#include <zephyr/logging/log.h>
#include <string.h> // for strchr, memcpy, strncpy, etc.

#include "command/cmd_table.h"
#include "command/cmd_handler.h"
#include "command/cmd_mac.h"

LOG_MODULE_REGISTER(cmd_handler, LOG_LEVEL_INF);

// Static buffers to avoid dynamic allocation
static char cmd_buffer[MAX_CMD_LEN];
static char value_buffer[MAX_CMD_LEN]; // Buffer for string values
static const char *current_full_cmd = NULL; // Store full command for handlers that need it
static uint8_t invalid_response[] = "Invalid Command";

static void extract_command_value(const char *input, char *cmd_out, size_t cmd_max_len, int *value_out)
{
    const char *comma_pos = strchr(input, ',');
    if (comma_pos) {
        size_t len = comma_pos - input;
        if (len >= cmd_max_len)
            len = cmd_max_len - 1;
        memcpy(cmd_out, input, len);
        cmd_out[len] = '\0';
        
        // Copy the value part to value_buffer for string access
        const char *value_start = comma_pos + 1;
        size_t value_len = strlen(value_start);
        LOG_INF("Value start: %s, length: %zu", value_start, value_len);
        if (value_len >= MAX_CMD_LEN)
            value_len = MAX_CMD_LEN - 1;
        memcpy(value_buffer, value_start, value_len);
        value_buffer[value_len] = '\0';
        LOG_INF("Value buffer: %s, length: %zu", value_buffer, value_len);
        
        // Try to convert to integer, but don't fail if it's not a number
        *value_out = 0;
        const char *num_start = value_start;
        while (*num_start >= '0' && *num_start <= '9') {
            *value_out = *value_out * 10 + (*num_start - '0');
            num_start++;
        }
    } else {
        strncpy(cmd_out, input, cmd_max_len - 1);
        cmd_out[cmd_max_len - 1] = '\0';
        value_buffer[0] = '\0'; // No value part
        *value_out = 0;
    }
}

uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    int value = 0;

    if (!cmd_raw || !rsp_len) {
        LOG_ERR("Null input to process_cmd");
        return NULL;
    }

    // Store full command for handlers that need it
    current_full_cmd = cmd_raw;

    extract_command_value(cmd_raw, cmd_buffer, sizeof(cmd_buffer), &value);

    LOG_INF("Cmd: %s, Value: %d, Full: %s", cmd_buffer, value, cmd_raw);

    // Get command entry from table
    const command_entry_t *entry = get_command_entry(cmd_buffer);

    if (!entry) {
        LOG_WRN("Invalid command: %s", cmd_buffer);
        *rsp_len = sizeof(invalid_response) - 1;
        return invalid_response;
    }

    return entry->handler(value, rsp_len);  // Dispatch to actual handler
}

const char *get_current_full_command(void)
{
    return current_full_cmd;
}

const char *get_current_command_value(void)
{
    return value_buffer[0] != '\0' ? value_buffer : NULL;
}