// #include "response_builder.h"
// #include "utils.h"
// #include <zephyr/logging/log.h>
// #include <stdlib.h>
// #include <string.h>
// #include <ctype.h>
// #include <strings.h>    // for strcasecmp
// #include "terminal_info.h"
// #include "peripheral_info.h"

// #define HEADER 0x7878
// #define STOPBIT 0x0D0A

// LOG_MODULE_REGISTER(response_builder, LOG_LEVEL_INF);

// // CRC and endian helpers declared elsewhere
// extern uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);
// extern uint16_t swap_uint16_endian(uint16_t val);

// // Global terminal_info and peripheral_info declared elsewhere
// extern terminal_info_t terminal_info;
// extern peripheral_info_t peripheral_info;

// // Command strings (add more as needed)
// static const char *command_strings[] =
// {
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
// };

// // Helper: trim leading/trailing whitespace **in-place**
// static void trim_whitespace(char *str)
// {
//     if (!str) return;

//     // Trim leading whitespace by shifting the string left
//     char *start = str;
//     while (isspace((unsigned char)*start)) start++;

//     if (start != str)
//         memmove(str, start, strlen(start) + 1);

//     // Trim trailing whitespace
//     char *end = str + strlen(str) - 1;
//     while (end >= str && isspace((unsigned char)*end))
//         *end-- = '\0';
// }

// // Helper: extract command and optional integer parameter
// static void extract_command_and_value(const char *cmd, char **cmd_out, int *value_out)
// {
//     if (!cmd || !cmd_out || !value_out) return;

//     const char *comma = strchr(cmd, ',');
//     if (comma)
//     {
//         size_t len = comma - cmd;
//         *cmd_out = malloc(len + 1);
//         if (*cmd_out)
//         {
//             strncpy(*cmd_out, cmd, len);
//             (*cmd_out)[len] = '\0';
//             trim_whitespace(*cmd_out);
//         }
//         *value_out = atoi(comma + 1);
//     }
//     else
//     {
//         *cmd_out = malloc(strlen(cmd) + 1);
//         if (*cmd_out)
//         {
//             strcpy(*cmd_out, cmd);
//             trim_whitespace(*cmd_out);
//         }
//         *value_out = 0;
//     }
// }

// // Build response packet
// uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len)
// {
//     if (response_len == NULL) return NULL;

//     *response_len = 2 + 1 + 1 + info_content_len + 2 + 2;

//     uint8_t *response = malloc(*response_len);
//     if (!response)
//     {
//         LOG_ERR("Failed to allocate response buffer");
//         return NULL;
//     }

//     memset(response, 0, *response_len);

//     response[0] = 0x78;
//     response[1] = 0x78;

//     response[2] = packet_type;
//     response[3] = info_content_len;

//     if (info_content && info_content_len > 0)
//     {
//         memcpy(&response[4], info_content, info_content_len);
//     }

//     uint16_t crc = generate_packet_CRC_16(response, 2, info_content_len + 2);
//     crc = swap_uint16_endian(crc);

//     response[4 + info_content_len] = (crc >> 8) & 0xFF;
//     response[5 + info_content_len] = crc & 0xFF;

//     response[6 + info_content_len] = 0x0D;
//     response[7 + info_content_len] = 0x0A;

//     LOG_HEXDUMP_INF(response, *response_len, "Response Packet");

//     return response;
// }

// // Process command string and build response
// uint8_t *validate_and_process_command(const char *cmd, uint8_t *response_len)
// {
//     if (cmd == NULL || response_len == NULL)
//         return NULL;

//     // Removed log_strdup usage
//     LOG_INF("Validating command: %s", cmd);

//     char *cmd_to_process = NULL;
//     int value = 0;

//     extract_command_and_value(cmd, &cmd_to_process, &value);

//     if (!cmd_to_process)
//     {
//         LOG_ERR("Failed to extract command");
//         return NULL;
//     }

//     LOG_INF("Extracted command: %s, value: %d", cmd_to_process, value);

//     size_t num_commands = sizeof(command_strings) / sizeof(command_strings[0]);

//     const char *response_ok = "OK";
//     const char *response_error = "ERROR";

//     for (size_t i = 0; i < num_commands; i++)
//     {
//         if (strcasecmp(cmd_to_process, command_strings[i]) == 0)
//         {
//             LOG_INF("Command matched: %s", command_strings[i]);

//             // TODO: Implement actual command behavior here

//             free(cmd_to_process);
//             return get_response_packet(0x03, (const uint8_t *)response_ok, (uint8_t)strlen(response_ok), response_len);
//         }
//     }

//     LOG_WRN("Unknown command: %s", cmd_to_process);
//     free(cmd_to_process);
//     return get_response_packet(0x03, (const uint8_t *)response_error, (uint8_t)strlen(response_error), response_len);
// }

#include "response_builder.h"
#include "utils.h"
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>    // for strcasecmp
#include "terminal_info.h"
#include "peripheral_info.h"

#define HEADER 0x7878
#define STOPBIT 0x0D0A

LOG_MODULE_REGISTER(response_builder, LOG_LEVEL_INF);

// CRC and endian helpers declared elsewhere
extern uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);
extern uint16_t swap_uint16_endian(uint16_t val);

// Build response packet
/**
 * @brief Constructs a response packet buffer with specified content and metadata.
 *
 * This function allocates and builds a response packet according to a predefined
 * format. The packet includes header bytes, packet type, content length,
 * the actual info content, CRC checksum, and termination bytes.
 *
 * The caller is responsible for freeing the allocated buffer.
 *
 * @param[in] packet_type           The packet type identifier byte. STATUS_PACKET(0x01) or COMMAND_PACKET(0x03)
 * @param[in] cmd_rsp_content       Pointer to the command response bytes to include in the packet
 * @param[in] cmd_rsp_content_len   Length of the cmd_rsp_content data in bytes.
 * @param[out] response_len         Pointer to a uint8_t variable where the function
 *                                  will store the length of the response buffer.
 *
 * @return Pointer to a dynamically allocated buffer containing the complete
 *         response packet. Returns NULL if memory allocation fails or if
 *         response_len is NULL.
 *
 * @note The response format is as follows:
 *       - 2 bytes: header (0x78 0x78)
 *       - 1 byte: packet type
 *       - 1 byte: length of info content
 *       - n bytes: info content (n = info_content_len)
 *       - 2 bytes: CRC16 checksum (big-endian) // CRC is calculated of how much data ?
 *       - 2 bytes: packet terminator (0x0D 0x0A)
 *
 * @note Logs an error if memory allocation fails.
 */
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *cmd_rsp_content, uint8_t cmd_rsp_content_len, uint8_t *response_len)
{
    if (response_len == NULL) return NULL;

    *response_len = 2 + 1 + 1 + cmd_rsp_content_len + 2 + 2;

    uint8_t *response = malloc(*response_len);
    if (!response)
    {
        LOG_ERR("Failed to allocate response buffer");
        return NULL;
    }

    memset(response, 0, *response_len);

    response[0] = 0x78;
    response[1] = 0x78;

    response[2] = packet_type;
    response[3] = cmd_rsp_content_len;

    if (cmd_rsp_content && cmd_rsp_content_len > 0)
    {
        memcpy(&response[4], cmd_rsp_content, cmd_rsp_content_len);
    }

    uint16_t crc = generate_packet_CRC_16(response, 2, cmd_rsp_content_len + 2);
    crc = swap_uint16_endian(crc);

    response[4 + cmd_rsp_content_len] = (crc >> 8) & 0xFF;
    response[5 + cmd_rsp_content_len] = crc & 0xFF;

    response[6 + cmd_rsp_content_len] = 0x0D;
    response[7 + cmd_rsp_content_len] = 0x0A;

    LOG_HEXDUMP_INF(response, *response_len, "Response Packet");

    return response;
}

/**
 * @brief 
 */
uint8_t build_response_packet(uint8_t *buffer, size_t buffer_size, uint8_t packet_type, const uint8_t *content, uint8_t content_len)
{
    // Total packet length: Header(2) + Type(1) + Len(1) + Content(content_len) + Stop(2)
    uint8_t total_len = 6 + content_len;

    if (buffer_size < total_len) {
        LOG_ERR("Response buffer too small. Needed %d, have %zu", total_len, buffer_size);
        return 0;
    }

    buffer[0] = 0x78; // Header
    buffer[1] = 0x78;
    buffer[2] = packet_type;
    buffer[3] = content_len;

    if (content && content_len > 0) {
        memcpy(&buffer[4], content, content_len);
    }

    buffer[4 + content_len] = 0x0D; // Stop
    buffer[5 + content_len] = 0x0A;

    return total_len;
}