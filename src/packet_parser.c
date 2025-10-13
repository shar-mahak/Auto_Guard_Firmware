#include "packet_parser.h"
#include "response_builder.h"
#include "terminal_info.h"
#include "peripheral_info.h"
#include "utils.h"
#include "command/cmd_handler.h"
#include "auto_relay_manager.h"

#include <zephyr/logging/log.h>
#include <string.h>                 // for memcpy, strncmp
#include <stdint.h>                 // for uintptr_t

// --- Protocol Constants ---
#define HEADER_BYTE         0x78
#define STOP_BYTE_HIGH      0x0D
#define STOP_BYTE_LOW       0x0A

// Total length of non-payload fields: Header(2) + Type(1) + Len(1) + Stop(2)
#define PACKET_OVERHEAD_LEN 6

#define PACKET_TYPE_STATUS  0x01
#define PACKET_TYPE_COMMAND 0x03

#define MIN_PACKET_LEN      10 // Smallest possible packet
#define STATUS_PACKET_LEN   14 // Expected length for a status packet

// --- Protocol Offsets ---
#define OFFSET_PACKET_TYPE  2
#define OFFSET_PAYLOAD_LEN  3
#define OFFSET_IMEI         4
#define OFFSET_MAC          4
#define OFFSET_STATUS       12
#define OFFSET_SPEED        13
#define OFFSET_CMD_STRING   12

// Fast header validation
#define HEADER_MASK         0x7878

LOG_MODULE_REGISTER(packet_parser, LOG_LEVEL_INF);

// --- Extern declarations ---
extern peripheral_info_t peripheral_info;
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Handles incoming status packets (type 0x01).
 */
static void handle_status_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
{
    if (data_len < STATUS_PACKET_LEN) {
        LOG_WRN("Status packet too short: %d", data_len);
        return;
    }

    memcpy(peripheral_info.imei, &data[OFFSET_IMEI], 8);
    peripheral_info.status = data[OFFSET_STATUS];
    peripheral_info.speed  = data[OFFSET_SPEED];
    LOG_INF("Peripheral status: 0x%02X, speed: %d", peripheral_info.status, peripheral_info.speed);

    // Notify auto relay manager about packet received (for SIM monitoring)
    auto_relay_notify_packet_received();

    // Process implicit command based on charge status bit
    const char *command_str = ((peripheral_info.status >> 1) & 0x01) ? "CHARGEON" : "CHARGEOFF";
    LOG_INF("Processing implicit command from status: %s", command_str);

    uint8_t cmd_response_len = 0;
    uint8_t *cmd_response_content = process_cmd(command_str, &cmd_response_len);

    // Build the final response packet using malloc
    *response_packet = get_response_packet(PACKET_TYPE_STATUS, cmd_response_content, cmd_response_len, response_packet_len);
}

/**
 * @brief Handles incoming command packets (type 0x03).
 */
static void handle_command_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
{
    if (!is_imei_set(peripheral_info.imei)) {
        LOG_WRN("IMEI not set, ignoring command packet");
        return;
    }

    // Extract payload length from packet
    uint8_t packet_payload_len = data[OFFSET_PAYLOAD_LEN];
    
    // Command string length: payload_len - imei(8) = payload_len - 8
    int command_str_len = packet_payload_len - 8;
    if (command_str_len <= 0 || command_str_len >= 50) {
        LOG_WRN("Invalid command string length: %d", command_str_len);
        return;
    }

    // Ensure we don't read beyond the data buffer
    if (OFFSET_CMD_STRING + command_str_len > data_len) {
        LOG_WRN("Command string would read beyond buffer: offset=%d, len=%d, total=%d", 
                OFFSET_CMD_STRING, command_str_len, data_len);
        return;
    }
    
    LOG_INF("Packet payload length: %d, Command string length: %d", packet_payload_len, command_str_len);

    char command_str[50] = {0};
    memcpy(command_str, &data[OFFSET_CMD_STRING], command_str_len);
    LOG_INF("Received command: %s (length: %d)", command_str, command_str_len);
    LOG_INF("Raw command bytes: ");
    for (int i = 0; i < command_str_len; i++) {
        LOG_INF("  [%d]: 0x%02X ('%c')", i, command_str[i], command_str[i]);
    }

    uint8_t cmd_response_len = 0;
    uint8_t *cmd_response_content;
    
    // Process command using standard handler
    LOG_INF("About to process command: %s", command_str);
    cmd_response_content = process_cmd(command_str, &cmd_response_len);
    LOG_INF("Command processed, response length: %d", cmd_response_len);

    *response_packet = get_response_packet(PACKET_TYPE_COMMAND, cmd_response_content, cmd_response_len, response_packet_len);
}


// --- Public API Function ---

void packet_parser(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len, int8_t rssi_val)
{
    // Initialize outputs to safe defaults
    if (response_packet_len) {
        *response_packet_len = 0;
    }
    if (response_packet) {
        *response_packet = NULL;
    }

    // Validate all input parameters
    if (data == NULL || response_packet == NULL || response_packet_len == NULL) {
        LOG_ERR("Invalid null pointer argument");
        return;
    }

    if (data_len < MIN_PACKET_LEN) {
        LOG_WRN("Data length too short: %d (min: %d)", data_len, MIN_PACKET_LEN);
        return;
    }

    // Ensure data pointer is not null and has reasonable alignment
    if ((uintptr_t)data & 0x1) {
        LOG_WRN("Data pointer is not properly aligned: %p", data);
        return;
    }
    
    // Additional safety check - ensure we can safely access the first few bytes
    if (data_len < 4) {
        LOG_WRN("Data length too short for header validation: %d", data_len);
        return;
    }

    if (data_len > 512) {  // Reasonable upper limit
        LOG_WRN("Data length too large: %d", data_len);
        return;
    }

    // Header validation using byte-by-byte comparison (safe for unaligned access)
    if (data[0] != 0x78 || data[1] != 0x78) {
        LOG_WRN("Invalid packet header: 0x%02X 0x%02X", data[0], data[1]);
        return;
    }

    uint8_t packet_type = data[OFFSET_PACKET_TYPE];
    uint8_t packet_payload_len = data[OFFSET_PAYLOAD_LEN];

    // Validate that the received data length is at least as long as the length declared in the packet.
    if ((uint16_t)(packet_payload_len + PACKET_OVERHEAD_LEN) > data_len) {
        LOG_WRN("Packet length mismatch: declared total %d, actual data %d",
                (packet_payload_len + PACKET_OVERHEAD_LEN), data_len);
        return;
    }

    terminal_info.rssi_val = rssi_val;

    switch (packet_type) {
        case PACKET_TYPE_STATUS:
            handle_status_packet(data, data_len, response_packet, response_packet_len);
            break;

        case PACKET_TYPE_COMMAND:
            handle_command_packet(data, data_len, response_packet, response_packet_len);
            break;

        default:
            LOG_WRN("Unsupported packet type: 0x%02X", packet_type);
            break;
    }
}
