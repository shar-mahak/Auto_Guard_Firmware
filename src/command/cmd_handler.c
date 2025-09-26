#include <zephyr/logging/log.h>
#include <string.h> // for strchr, memcpy, strncpy, etc.
#include "command/cmd_table.h"
#include "command/cmd_handler.h"
#include "command/cmd_imei.h"
#include <stdlib.h> // for atoi

LOG_MODULE_REGISTER(cmd_handler, LOG_LEVEL_INF);


// Extract command and optional value from input string "CMD,VALUE" or "CMD"
static void extract_command_value(const char *input, char *cmd_out, size_t cmd_max_len, int *value_out)
{
    const char *comma_pos = strchr(input, ',');
    if (comma_pos) {
        size_t len = comma_pos - input;
        if (len >= cmd_max_len)
            len = cmd_max_len - 1;
        memcpy(cmd_out, input, len);
        cmd_out[len] = '\0';
        *value_out = atoi(comma_pos + 1);
    } else {
        strncpy(cmd_out, input, cmd_max_len - 1);
        cmd_out[cmd_max_len - 1] = '\0';
        *value_out = 0;
    }
}

// Special handler for SETIMEI command that takes IMEI data
uint8_t *process_cmd_with_imei(const char *cmd_raw, const uint8_t *imei_data, uint8_t *rsp_len)
{
    char cmd[MAX_CMD_LEN];
    int value = 0;

    if (!cmd_raw || !rsp_len) {
        LOG_ERR("Null input to process_cmd_with_imei");
        return NULL;
    }

    extract_command_value(cmd_raw, cmd, sizeof(cmd), &value);

    LOG_INF("Cmd: %s, Value: %d", cmd, value);

    // Special handling for SETIMEI command
    if (strcmp(cmd, "SETIMEI") == 0) {
        if (!imei_data) {
            LOG_ERR("IMEI data is NULL for SETIMEI command");
            // Return a generic error response
            static uint8_t error_rsp[] = "Error: No IMEI data";
            *rsp_len = sizeof(error_rsp) - 1;
            return error_rsp;
        }
        return handle_set_imei(imei_data, rsp_len);
    }

    // For other commands, use the standard handler
    const command_entry_t *entry = get_command_entry(cmd);

    if (!entry) {
        LOG_WRN("Invalid command: %s", cmd);
        static uint8_t invalid_rsp[] = "Invalid Command";
        *rsp_len = sizeof(invalid_rsp) - 1;
        return invalid_rsp;
    }

    return entry->handler(value, rsp_len);  // Dispatch to actual handler
}

uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    return process_cmd_with_imei(cmd_raw, NULL, rsp_len);
}