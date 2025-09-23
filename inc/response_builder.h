#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif
