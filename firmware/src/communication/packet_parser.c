#include "communication/packet_parser.h"
#include "communication/response_builder.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include "utils/utils.h"
#include "command/cmd_handler.h"
#include "management/event_notify_manager.h"
#include "utils/input_validation.h"

#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <string.h>

// --- Protocol Constants ---
#define PACKET_TYPE_GW_HEALTH   0x01  // GW Health Packet
#define PACKET_TYPE_COMMAND     0x03  // Command Packet
#define GW_HEALTH_PACKET_LEN    14    // Expected length for GW health packet
#define MAX_COMMAND_LEN         49    // Maximum command string length
#define IMEI_LENGTH             8     // IMEI field length
#define MAC_LENGTH              6     // MAC field length (protocol specification)

// --- Protocol Offsets ---
#define OFFSET_PACKET_TYPE      2
#define OFFSET_PAYLOAD_LEN      3
#define OFFSET_IMEI             4
#define OFFSET_STATUS           12
#define OFFSET_SPEED            13
#define OFFSET_MAC              4
#define OFFSET_CMD_STRING       10 // MAC (6) + Command String (N)
#define OFFSET_CMD_WITH_IMEI_STRING       12 // IMEI (8) + Command String (N)

LOG_MODULE_REGISTER(packet_parser, LOG_LEVEL_INF);

// --- Extern declarations ---
extern peripheral_info_t peripheral_info;
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Handles incoming GW Health packets (type 0x01)
 * @param data Packet data buffer
 * @param data_len Length of packet data
 * @param response_packet Output response packet pointer
 * @param response_packet_len Output response packet length
 */
// static void handle_gw_health_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
// {
//     // Input validation
//     if (!data || !response_packet || !response_packet_len) {
//         LOG_ERR("PKT: NULL pointer in GW health handler");
//         return;
//     }

//     if (data_len < GW_HEALTH_PACKET_LEN) {
//         LOG_WRN("PKT: GW HEALTH TOO SHORT (%d < %d)", data_len, GW_HEALTH_PACKET_LEN);
//         return;
//     }

//     // Validate IMEI data before copying
//     validation_result_t validation_result = validate_imei_data(&data[OFFSET_IMEI], IMEI_LENGTH);
//     if (validation_result != VALIDATION_SUCCESS) {
//         LOG_ERR("PKT: IMEI VAL FAIL (%s)", validation_error_message(validation_result));
//         return;
//     }

//     // Update peripheral info
//     memcpy(peripheral_info.imei, &data[OFFSET_IMEI], IMEI_LENGTH);
//     peripheral_info.status = data[OFFSET_STATUS];
//     peripheral_info.speed = data[OFFSET_SPEED];
//     peripheral_info.speed_last_update_ms = k_uptime_get();  // Update speed timestamp
    
//     // Parse status byte according to protocol specification
//     // Bit 2: Tamper (Normal/Triggered)
//     // Bit 1: Charge (On/Off)
//     // Bit 0: ACC (High/Low)
//     bool tamper_status = (peripheral_info.status >> 2) & 0x01;
//     bool charge_status = (peripheral_info.status >> 1) & 0x01;
//     bool acc_status = peripheral_info.status & 0x01;
    
//     LOG_INF("PKT: GW STATUS - Tamper: %s, Charge: %s, ACC: %s",
//             tamper_status ? "TRIGGERED" : "NORMAL",
//             charge_status ? "ON" : "OFF",
//             acc_status ? "HIGH" : "LOW");
    
//     // Process implicit command based on charge status bit
//     const char *command_str = ((peripheral_info.status >> 1) & 0x01) ? "CHARGEON" : "CHARGEOFF";
//     LOG_INF("Processing implicit command from status: %s", command_str);

//     uint8_t cmd_response_len = 0;
//     process_cmd(command_str, &cmd_response_len);

//     // Build health packet response content using dedicated function
//     uint8_t health_content[17]; // Buffer for health content
//     uint8_t content_size = build_health_response_content(health_content, sizeof(health_content));
    
//     if (content_size == 0) {
//         LOG_ERR("PKT: Failed to build health response content");
//         return;
//     }

//     // Build the final response packet using common function
//     *response_packet = get_response_packet(PACKET_TYPE_GW_HEALTH, health_content, content_size, response_packet_len);
// }

static void handle_gw_health_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
{
    // Input validation
    if (!data || !response_packet || !response_packet_len) {
        LOG_ERR("PKT: NULL pointer in GW health handler");
        return;
    }

    if (data_len < GW_HEALTH_PACKET_LEN) {
        LOG_WRN("PKT: GW HEALTH TOO SHORT (%d < %d)", data_len, GW_HEALTH_PACKET_LEN);
        return;
    }

    // Validate IMEI data before copying
    validation_result_t validation_result = validate_imei_data(&data[OFFSET_IMEI], IMEI_LENGTH);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: IMEI VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }

    // Update peripheral info
    memcpy(peripheral_info.imei, &data[OFFSET_IMEI], IMEI_LENGTH);
    peripheral_info.status = data[OFFSET_STATUS];
    peripheral_info.speed = data[OFFSET_SPEED];
    peripheral_info.speed_last_update_ms = k_uptime_get_32();  // Update speed timestamp
    
    // Parse status byte according to protocol specification
    // Bit 2: Tamper (Normal/Triggered)
    // Bit 1: Charge (On/Off)
    // Bit 0: ACC (High/Low)
    bool tamper_status = (peripheral_info.status >> 2) & 0x01;
    bool charge_status = (peripheral_info.status >> 1) & 0x01;
    bool acc_status = peripheral_info.status & 0x01;
    
    LOG_INF("PKT: GW STATUS - Tamper: %s, Charge: %s, ACC: %s",
            tamper_status ? "TRIGGERED" : "NORMAL",
            charge_status ? "ON" : "OFF",
            acc_status ? "HIGH" : "LOW");
    
    // Process implicit command based on charge status bit
    const char *command_str = ((peripheral_info.status >> 1) & 0x01) ? "CHARGEON" : "CHARGEOFF";
    LOG_INF("Processing implicit command from status: %s", command_str);

    uint8_t cmd_response_len = 0;
    process_cmd(command_str, &cmd_response_len);

    // Build health packet response content using dedicated function
    uint8_t health_content[19]; // Buffer for health content
    uint8_t content_size = build_health_response_content1(health_content, sizeof(health_content));
    
    if (content_size == 0) {
        LOG_ERR("PKT: Failed to build health response content");
        return;
    }

    // Build the final response packet using common function
    *response_packet = get_response_packet(PACKET_TYPE_GW_HEALTH, health_content, content_size, response_packet_len);
}

// /**
//  * @brief Handles incoming command packets (type 0x03)
//  * @param data Packet data buffer
//  * @param data_len Length of packet data
//  * @param response_packet Output response packet pointer
//  * @param response_packet_len Output response packet length
//  */
// static void handle_command_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
// {
//     // Input validation
//     if (!data || !response_packet || !response_packet_len) {
//         LOG_ERR("PKT: NULL pointer in command handler");
//         return;
//     }

//     if (!is_imei_set(peripheral_info.imei)) {
//         LOG_WRN("PKT: IMEI NOT SET");
//         return;
//     }

//     // Extract payload length from packet
//     uint8_t packet_payload_len = data[OFFSET_PAYLOAD_LEN];
    
//     // Command string length: payload_len - mac_length - error_check_length
//     int command_str_len = packet_payload_len - MAC_LENGTH - 2; // MAC(6) + Error Check(2)
//     if (command_str_len <= 0 || command_str_len >= MAX_COMMAND_LEN) {
//         LOG_WRN("PKT: CMD LEN INVALID (%d)", command_str_len);
//         return;
//     }

//     // Ensure we don't read beyond the data buffer
//     if (OFFSET_CMD_STRING + command_str_len > data_len) {
//         LOG_WRN("PKT: CMD BUF OVERFLOW (%d,%d,%d)", OFFSET_CMD_STRING, command_str_len, data_len);
//         return;
//     }
    
//     // Extract MAC ID from command packet
//     uint8_t mac_id[MAC_LENGTH];
//     memcpy(mac_id, &data[OFFSET_MAC], MAC_LENGTH);
//     LOG_INF("PKT: COMMAND - MAC: %02X%02X%02X%02X%02X%02X, PAYLOAD %d, CMD %d",
//             mac_id[0], mac_id[1], mac_id[2], mac_id[3], mac_id[4], mac_id[5],
//             packet_payload_len, command_str_len);

//     char command_str[MAX_COMMAND_LEN + 1] = {0}; // +1 for null terminator
//     memcpy(command_str, &data[OFFSET_CMD_STRING], command_str_len);
//     LOG_INF("PKT: CMD STRING: '%s' (len: %d)", command_str, command_str_len);
    
//     // Validate command string format and content
//     validation_result_t validation_result = validate_command_string(command_str, MAX_COMMAND_LENGTH);
//     if (validation_result != VALIDATION_SUCCESS) {
//         LOG_ERR("PKT: CMD VAL FAIL (%s)", validation_error_message(validation_result));
//         return;
//     }
    
//     uint8_t cmd_response_len = 0;
//     uint8_t *cmd_response_content = process_cmd(command_str, &cmd_response_len);
    
//     if (!cmd_response_content || cmd_response_len == 0) {
//         LOG_ERR("PKT: CMD RESPONSE INVALID");
//         return;
//     }
    
//     // Build command response with device MAC prepended (per protocol specification)
//     // Format: MAC(6 bytes) + command response content
//     static uint8_t cmd_response_with_mac[30]; // MAC(6) + max response(24)
//     uint8_t cmd_response_with_mac_len = 0;
    
//     // Prepend device MAC address (not the connected device MAC)
//     memcpy(&cmd_response_with_mac[cmd_response_with_mac_len], terminal_info.runtime.macid, MAC_LENGTH);
//     cmd_response_with_mac_len += MAC_LENGTH;
    
//     // Append command response content
//     if (MAC_LENGTH + cmd_response_len <= sizeof(cmd_response_with_mac)) {
//         memcpy(&cmd_response_with_mac[cmd_response_with_mac_len], cmd_response_content, cmd_response_len);
//         cmd_response_with_mac_len += cmd_response_len;
        
//         LOG_INF("PKT: CMD RESP - DEV MAC: %02X%02X%02X%02X%02X%02X, CONTENT LEN: %d",
//                 terminal_info.runtime.macid[0], terminal_info.runtime.macid[1],
//                 terminal_info.runtime.macid[2], terminal_info.runtime.macid[3],
//                 terminal_info.runtime.macid[4], terminal_info.runtime.macid[5],
//                 cmd_response_len);
//     } else {
//         LOG_ERR("PKT: CMD RESP BUFFER OVERFLOW");
//         return;
//     }

//     *response_packet = get_response_packet(PACKET_TYPE_COMMAND, cmd_response_with_mac, cmd_response_with_mac_len, response_packet_len);
// }


/**
 * @brief Handles incoming command packets (type 0x03)
 * @param data Packet data buffer
 * @param data_len Length of packet data
 * @param response_packet Output response packet pointer
 * @param response_packet_len Output response packet length
 */
static void handle_command_packet(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len)
{
    // Input validation
    if (!data || !response_packet || !response_packet_len) {
        LOG_ERR("PKT: NULL pointer in command handler");
        return;
    }

    if (!is_imei_set(peripheral_info.imei)) {
        LOG_WRN("PKT: IMEI NOT SET");
        return;
    }

    // Extract payload length from packet
    uint8_t packet_payload_len = data[OFFSET_PAYLOAD_LEN];
    
    // Command string length: payload_len - imei_length - error_check_length
    int command_str_len = packet_payload_len - IMEI_LENGTH - 2; // IMEI(8) + Error Check(2)
    if (command_str_len <= 0 || command_str_len >= MAX_COMMAND_LEN) {
        LOG_WRN("PKT: CMD LEN INVALID (%d)", command_str_len);
        return;
    }

    // Ensure we don't read beyond the data buffer
    if (OFFSET_CMD_WITH_IMEI_STRING + command_str_len > data_len) {
        LOG_WRN("PKT: CMD BUF OVERFLOW (%d,%d,%d)", OFFSET_CMD_WITH_IMEI_STRING, command_str_len, data_len);
        return;
    }
    
    // Extract MAC ID from command packet
    uint8_t imei[IMEI_LENGTH];
    memcpy(imei, &data[OFFSET_IMEI], IMEI_LENGTH);
    LOG_INF("PKT: COMMAND - IMEI: %02X%02X%02X%02X%02X%02X%02X%02X, PAYLOAD %d, CMD %d",
            imei[0], imei[1], imei[2], imei[3], imei[4], imei[5], imei[6], imei[7],
            packet_payload_len, command_str_len);

    char command_str[MAX_COMMAND_LEN + 1] = {0}; // +1 for null terminator
    memcpy(command_str, &data[OFFSET_CMD_WITH_IMEI_STRING], command_str_len);
    LOG_INF("PKT: CMD STRING: '%s' (len: %d)", command_str, command_str_len);
    
    // Validate command string format and content
    validation_result_t validation_result = validate_command_string(command_str, MAX_COMMAND_LENGTH);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: CMD VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }
    
    uint8_t cmd_response_len = 0;
    uint8_t *cmd_response_content = process_cmd(command_str, &cmd_response_len);
    
    if (!cmd_response_content || cmd_response_len == 0) {
        LOG_ERR("PKT: CMD RESPONSE INVALID");
        return;
    }
    
    // Build command response with device MAC prepended (per protocol specification)
    // Format: MAC(6 bytes) + command response content
    static uint8_t cmd_response_with_mac[30]; // MAC(6) + max response(24)
    uint8_t cmd_response_with_mac_len = 0;
    
    // Prepend device MAC address (not the connected device MAC)
    memcpy(&cmd_response_with_mac[cmd_response_with_mac_len], terminal_info.runtime.macid, MAC_LENGTH);
    cmd_response_with_mac_len += MAC_LENGTH;
    
    // Append command response content
    if (MAC_LENGTH + cmd_response_len <= sizeof(cmd_response_with_mac)) {
        memcpy(&cmd_response_with_mac[cmd_response_with_mac_len], cmd_response_content, cmd_response_len);
        cmd_response_with_mac_len += cmd_response_len;
        
        LOG_INF("PKT: CMD RESP - DEV MAC: %02X%02X%02X%02X%02X%02X, CONTENT LEN: %d",
                terminal_info.runtime.macid[0], terminal_info.runtime.macid[1],
                terminal_info.runtime.macid[2], terminal_info.runtime.macid[3],
                terminal_info.runtime.macid[4], terminal_info.runtime.macid[5],
                cmd_response_len);
    } else {
        LOG_ERR("PKT: CMD RESP BUFFER OVERFLOW");
        return;
    }

    *response_packet = get_response_packet(PACKET_TYPE_COMMAND, cmd_response_with_mac, cmd_response_with_mac_len, response_packet_len);
}



/**
 * @brief Parse incoming packet data and generate response packet if necessary
 * @param data Pointer to incoming data buffer
 * @param data_len Length of incoming data buffer
 * @param response_packet Pointer to buffer pointer where response will be allocated and returned
 * @param response_packet_len Pointer to store length of response packet
 * @param rssi_val RSSI value of received packet
 */
void packet_parser(const uint8_t *data, uint16_t data_len, uint8_t **response_packet, uint8_t *response_packet_len, int8_t rssi_val)
{
    // Initialize outputs to safe defaults
    if (response_packet_len) {
        *response_packet_len = 0;
    }
    if (response_packet) {
        *response_packet = NULL;
    }

    // Input validation
    if (!data || !response_packet || !response_packet_len) {
        LOG_ERR("PKT: NULL pointer parameters");
        return;
    }

    // Comprehensive input validation using validation module
    validation_result_t validation_result = validate_packet_buffer(data, data_len);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: BUF VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }

    validation_result = validate_packet_header(data, data_len);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: HDR VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }

    uint8_t packet_type = data[OFFSET_PACKET_TYPE];

    // Validate packet type
    validation_result = validate_packet_type(packet_type);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: TYPE VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }

    // Validate packet payload length consistency
    validation_result = validate_packet_payload_length(data, data_len, packet_type);
    if (validation_result != VALIDATION_SUCCESS) {
        LOG_ERR("PKT: PAYLOAD VAL FAIL (%s)", validation_error_message(validation_result));
        return;
    }

    // Update RSSI value
    terminal_info.runtime.rssi_val = rssi_val;

    // Process packet based on type
    switch (packet_type) {
        case PACKET_TYPE_GW_HEALTH:
            handle_gw_health_packet(data, data_len, response_packet, response_packet_len);
            // Notify event manager about packet received (for SIM monitoring and relay restoration)
            event_notify_manager_process_event(EVENT_TYPE_PACKET_RECEIVED, NULL);
            break;

        case PACKET_TYPE_COMMAND:
            handle_command_packet(data, data_len, response_packet, response_packet_len);
            break;

        default:
            LOG_WRN("PKT: UNSUPPORTED TYPE (0x%02X)", packet_type);
            break;
    }
}
