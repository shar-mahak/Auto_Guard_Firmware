#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Constructs a response packet buffer with specified content and metadata.
 *
 * This function builds a response packet using a static buffer according to a predefined
 * format. The packet includes header bytes, packet type, content length,
 * the actual info content, CRC checksum, and termination bytes.
 *
 * @param[in] packet_type           The packet type identifier byte. STATUS_PACKET(0x01) or COMMAND_PACKET(0x03)
 * @param[in] info_content          Pointer to the response content bytes to include in the packet
 * @param[in] info_content_len      Length of the info_content data in bytes
 * @param[out] response_len         Pointer to a uint8_t variable where the function
 *                                  will store the length of the response buffer
 *
 * @return Pointer to a static buffer containing the complete response packet.
 *         Returns NULL on error (invalid parameters, buffer too small).
 *
 * @note The response format is as follows:
 *       - 2 bytes: header (0x78 0x78)
 *       - 1 byte: response packet type (0x02 for status, 0x04 for command)
 *       - 1 byte: length of info content + CRC (info_content_len + 2)
 *       - n bytes: info content (n = info_content_len)
 *       - 2 bytes: CRC16 checksum (big-endian, calculated over type + length + content)
 *       - 2 bytes: packet terminator (0x0D 0x0A)
 *
 * @note Packet type conversion:
 *       - Input 0x01 (STATUS_PACKET) → Output 0x02
 *       - Input 0x03 (COMMAND_PACKET) → Output 0x04
 *       - Other types pass through unchanged
 */
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len);

#ifdef __cplusplus
}
#endif
