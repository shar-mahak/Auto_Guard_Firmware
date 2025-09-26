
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