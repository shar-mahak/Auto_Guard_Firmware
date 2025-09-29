#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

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
uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len);


/**
 * @brief Builds a response packet into a pre-allocated buffer.
 *
 * @param buffer The buffer to write the packet into.
 * @param buffer_size The total size of the buffer.
 * @param packet_type The type of the packet (e.g., 0x01, 0x03).
 * @param content Pointer to the response content/payload.
 * @param content_len Length of the response content.
 * @return The total length of the generated packet, or 0 on error (e.g., buffer too small).
 */
uint8_t build_response_packet(uint8_t *buffer, size_t buffer_size, uint8_t packet_type, const uint8_t *content, uint8_t content_len);


uint8_t *validate_and_process_command(const char *cmd, uint8_t *response_len);

uint8_t *get_response_packet(uint8_t packet_type, const uint8_t *info_content, uint8_t info_content_len, uint8_t *response_len);


#ifdef __cplusplus
}
#endif
