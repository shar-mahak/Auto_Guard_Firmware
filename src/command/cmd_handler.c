#include <zephyr/logging/log.h>
#include <string.h> // for strchr, memcpy, strncpy, etc.

#include "command/cmd_table.h"
#include "command/cmd_handler.h"
#include "command/cmd_imei.h"

LOG_MODULE_REGISTER(cmd_handler, LOG_LEVEL_INF);

// Static buffers to avoid dynamic allocation
static char cmd_buffer[MAX_CMD_LEN];
static uint8_t error_response[] = "Error: No IMEI data";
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
        // Simple atoi replacement to avoid stdlib dependency
        *value_out = 0;
        const char *num_start = comma_pos + 1;
        while (*num_start >= '0' && *num_start <= '9') {
            *value_out = *value_out * 10 + (*num_start - '0');
            num_start++;
        }
    } else {
        strncpy(cmd_out, input, cmd_max_len - 1);
        cmd_out[cmd_max_len - 1] = '\0';
        *value_out = 0;
    }
}

// Special handler for SETIMEI command that takes IMEI data
uint8_t *process_cmd_with_imei(const char *cmd_raw, const uint8_t *imei_data, uint8_t *rsp_len)
{
    int value = 0;

    if (!cmd_raw || !rsp_len) {
        LOG_ERR("Null input to process_cmd_with_imei");
        return NULL;
    }

    extract_command_value(cmd_raw, cmd_buffer, sizeof(cmd_buffer), &value);

    LOG_INF("Cmd: %s, Value: %d", cmd_buffer, value);

    // Special handling for SETIMEI command
    if (strcmp(cmd_buffer, "SETIMEI") == 0) {
        if (!imei_data) {
            LOG_ERR("IMEI data is NULL for SETIMEI command");
            *rsp_len = sizeof(error_response) - 1;
            return error_response;
        }
        return handle_set_imei(imei_data, rsp_len);
    }

    // For other commands, use the standard handler
    const command_entry_t *entry = get_command_entry(cmd_buffer);

    if (!entry) {
        LOG_WRN("Invalid command: %s", cmd_buffer);
        *rsp_len = sizeof(invalid_response) - 1;
        return invalid_response;
    }

    return entry->handler(value, rsp_len);  // Dispatch to actual handler
}

uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    return process_cmd_with_imei(cmd_raw, NULL, rsp_len);
}