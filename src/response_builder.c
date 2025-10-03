
#include "response_builder.h"
#include "utils.h"
#include <zephyr/logging/log.h>
#include <string.h>
#include "terminal_info.h"
#include "peripheral_info.h"

#define HEADER 0x7878
#define STOPBIT 0x0D0A
#define MAX_RESPONSE_LEN 32  // Reduced for RAM optimization

LOG_MODULE_REGISTER(response_builder, LOG_LEVEL_INF);

// Static response buffer to avoid dynamic allocation
static uint8_t response_buffer[MAX_RESPONSE_LEN];

// CRC and endian helpers declared elsewhere
extern uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);
extern uint16_t swap_uint16_endian(uint16_t val);

// Build response packet using static buffer
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len)
{
    if (response_len == NULL) return NULL;

    *response_len = 2 + 1 + 1 + info_content_len + 2 + 2;
    
    // Check if response fits in static buffer
    if (*response_len > MAX_RESPONSE_LEN) {
        LOG_ERR("Response too large: %d > %d", *response_len, MAX_RESPONSE_LEN);
        return NULL;
    }

    memset(response_buffer, 0, *response_len);

    response_buffer[0] = 0x78;
    response_buffer[1] = 0x78;
    response_buffer[2] = packet_type;
    response_buffer[3] = info_content_len;

    if (info_content && info_content_len > 0)
    {
        memcpy(&response_buffer[4], info_content, info_content_len);
    }

    uint16_t crc = generate_packet_CRC_16(response_buffer, 2, info_content_len + 2);
    crc = swap_uint16_endian(crc);

    response_buffer[4 + info_content_len] = (crc >> 8) & 0xFF;
    response_buffer[5 + info_content_len] = crc & 0xFF;
    response_buffer[6 + info_content_len] = 0x0D;
    response_buffer[7 + info_content_len] = 0x0A;

    LOG_HEXDUMP_INF(response_buffer, *response_len, "Response Packet");

    return response_buffer;
}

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
