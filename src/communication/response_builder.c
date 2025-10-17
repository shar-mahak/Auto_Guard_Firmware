
#include "communication/response_builder.h"
#include "utils/utils.h"
#include <zephyr/logging/log.h>
#include <string.h>

#define MAX_RESPONSE_LEN 32  // Reduced for RAM optimization
#define PACKET_HEADER_LEN 2
#define PACKET_TYPE_LEN 1
#define PACKET_LENGTH_LEN 1
#define CRC_LEN 2
#define STOP_BYTES_LEN 2
#define PACKET_HEADER_BYTE1 0x78
#define PACKET_HEADER_BYTE2 0x78
#define STOP_BYTE1 0x0D
#define STOP_BYTE2 0x0A

// Packet structure offsets
#define OFFSET_HEADER_BYTE1 0
#define OFFSET_HEADER_BYTE2 1
#define OFFSET_PACKET_TYPE 2
#define OFFSET_LENGTH 3
#define OFFSET_CONTENT 4
#define OFFSET_CRC_HIGH 0  // Relative to CRC position
#define OFFSET_CRC_LOW 1   // Relative to CRC position
#define OFFSET_STOP_BYTE1 2  // Relative to CRC position
#define OFFSET_STOP_BYTE2 3  // Relative to CRC position

LOG_MODULE_REGISTER(response_builder, LOG_LEVEL_INF);

// Static response buffer to avoid dynamic allocation
static uint8_t response_buffer[MAX_RESPONSE_LEN];

// CRC and endian helpers declared elsewhere
extern uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);
extern uint16_t swap_uint16_endian(uint16_t val);

/**
 * @brief Get response packet type from input packet type
 * @param packet_type Input packet type
 * @return Response packet type
 */
static uint8_t get_response_packet_type(uint8_t packet_type)
{
    switch (packet_type) {
        case 0x01: return 0x02;  // STATUS_PACKET response
        case 0x03: return 0x04;  // COMMAND_PACKET response
        default:   return packet_type;  // Pass through other types
    }
}

/**
 * @brief Build response packet using static buffer
 * @param packet_type Input packet type (0x01 or 0x03)
 * @param info_content Response content data
 * @param info_content_len Length of response content
 * @param response_len Output parameter for total response length
 * @return Pointer to response buffer or NULL on error
 */
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len)
{
    // Input validation
    if (response_len == NULL) {
        LOG_ERR("RESP: NULL response_len pointer");
        return NULL;
    }

    if (info_content_len > 0 && info_content == NULL) {
        LOG_ERR("RESP: NULL content with non-zero length");
        return NULL;
    }

    // Calculate total packet length
    *response_len = PACKET_HEADER_LEN + PACKET_TYPE_LEN + PACKET_LENGTH_LEN + 
                    info_content_len + CRC_LEN + STOP_BYTES_LEN;
    
    // Check if response fits in static buffer
    if (*response_len > MAX_RESPONSE_LEN) {
        LOG_ERR("RESP: TOO LARGE (%d > %d)", *response_len, MAX_RESPONSE_LEN);
        return NULL;
    }

    // Clear buffer
    memset(response_buffer, 0, *response_len);

    // Build packet header
    response_buffer[OFFSET_HEADER_BYTE1] = PACKET_HEADER_BYTE1;
    response_buffer[OFFSET_HEADER_BYTE2] = PACKET_HEADER_BYTE2;
    response_buffer[OFFSET_PACKET_TYPE] = get_response_packet_type(packet_type);
    response_buffer[OFFSET_LENGTH] = info_content_len + CRC_LEN;  // Length includes CRC

    // Copy content if present
    if (info_content && info_content_len > 0) {
        memcpy(&response_buffer[OFFSET_CONTENT], info_content, info_content_len);
    }

    // Calculate CRC over: packet_type + length + content
    uint16_t crc = generate_packet_CRC_16(response_buffer, OFFSET_PACKET_TYPE, info_content_len + 2);
    crc = swap_uint16_endian(crc);

    // Add CRC and stop bytes
    uint8_t crc_pos = OFFSET_CONTENT + info_content_len;
    response_buffer[crc_pos + OFFSET_CRC_HIGH] = (crc >> 8) & 0xFF;
    response_buffer[crc_pos + OFFSET_CRC_LOW] = crc & 0xFF;
    response_buffer[crc_pos + OFFSET_STOP_BYTE1] = STOP_BYTE1;
    response_buffer[crc_pos + OFFSET_STOP_BYTE2] = STOP_BYTE2;

    LOG_HEXDUMP_INF(response_buffer, *response_len, "RESP PKT");

    return response_buffer;
}

