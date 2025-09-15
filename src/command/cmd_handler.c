// #include "cmd_handler.h"
// #include <zephyr/logging/log.h>
// #include <string.h>
// #include <stdlib.h> // for atoi if needed
// #include <peripheral_info.h> // for peripheral_info access

// LOG_MODULE_REGISTER(cmd_processor, LOG_LEVEL_INF);

// // Static command strings array
// static const char *command_strings[CMD_COUNT] = {
//     "CHARGEON",
//     "CHARGEOFF",
//     "RELAYON",
//     "RELAYOFF",
//     "SRNON",
//     "SRNOFF",
//     "MAINTENANCEON",
//     "MAINTENANCEOFF",
//     "PROTECTON",
//     "PROTECTOFF",
//     "INFOLOG",
//     "INVALIDCOMMAND"
// };

// // Example static response buffers (fill with actual response content)
// static uint8_t response_charge_on[] = "Charge On OK";
// static uint8_t response_invalid[] = "Invalid Command";

// static uint8_t response_buffer[64]; // generic response buffer

// // Placeholder for sensor status and peripheral_info access
// extern peripheral_info_t peripheral_info;  // from your peripheral.h

// // Extract command and optional value from input string "CMD,VALUE" or "CMD"
// static void extract_command_value(const char *input, char *cmd_out, size_t cmd_max_len, int *value_out)
// {
//     const char *comma_pos = strchr(input, ',');
//     if (comma_pos) {
//         size_t len = comma_pos - input;
//         if (len >= cmd_max_len)
//             len = cmd_max_len - 1;
//         memcpy(cmd_out, input, len);
//         cmd_out[len] = '\0';
//         *value_out = atoi(comma_pos + 1);
//     } else {
//         strncpy(cmd_out, input, cmd_max_len - 1);
//         cmd_out[cmd_max_len - 1] = '\0';
//         *value_out = 0;
//     }
// }

// // Find command enum from string, returns CMD_INVALID if not found
// static command_t get_command_enum(const char *cmd_str)
// {
//     for (int i = 0; i < CMD_COUNT - 1; i++) {
//         if (strcmp(cmd_str, command_strings[i]) == 0)
//             return (command_t)i;
//     }
//     return CMD_INVALID;
// }


// void cmd_handler_init(void)
// {
//     // Initialize if needed
// }

// uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
// {
//     static char cmd[MAX_CMD_LEN];
//     int value = 0;

//     if (!cmd_raw || !rsp_len)
//     {
//         LOG_ERR("Invalid input to process_cmd");
//         return NULL;
//     }

//     LOG_INF("Received cmd: %s", cmd_raw);

//     extract_command_value(cmd_raw, cmd, sizeof(cmd), &value);
//     LOG_INF("Extracted cmd: %s", cmd);
//     LOG_INF("Extracted value: %d", value);

//     command_t command = get_command_enum(cmd);

//     switch (command)
//     {
//     case CMD_CHARGEON:
//         LOG_INF("Processing CHARGEON");
//         *rsp_len = sizeof(response_charge_on) - 1;
//         return response_charge_on;

//     case CMD_CHARGEOFF:
//         LOG_INF("Processing CHARGEOFF");
//         *rsp_len = 0;
//         return NULL;

//     case CMD_RELAYON:
//         LOG_INF("Processing RELAYON");
//         *rsp_len = 0;
//         return NULL;

//     case CMD_INFOLOG:
//         LOG_INF("Processing INFOLOG");
//         strcpy((char *)response_buffer, "Log info here");
//         *rsp_len = strlen((char *)response_buffer);
//         return response_buffer;

//     case CMD_INVALID:
//     default:
//         LOG_WRN("Invalid command received");
//         *rsp_len = sizeof(response_invalid) - 1;
//         return response_invalid;
//     }
// }


#include <zephyr/logging/log.h>
#include <string.h> // for strchr, memcpy, strncpy, etc.
#include "command/cmd_table.h"
#include "command/cmd_handler.h"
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

uint8_t *process_cmd(const char *cmd_raw, uint8_t *rsp_len)
{
    char cmd[MAX_CMD_LEN];
    int value = 0;

    if (!cmd_raw || !rsp_len) {
        LOG_ERR("Null input to process_cmd");
        return NULL;
    }

    extract_command_value(cmd_raw, cmd, sizeof(cmd), &value);

    LOG_INF("Cmd: %s, Value: %d", cmd, value);

    const command_entry_t *entry = get_command_entry(cmd);

    if (!entry) {
        LOG_WRN("Invalid command: %s", cmd);
        static uint8_t invalid_rsp[] = "Invalid Command";
        *rsp_len = sizeof(invalid_rsp) - 1;
        return invalid_rsp;
    }

    return entry->handler(value, rsp_len);  // Dispatch to actual handler
}