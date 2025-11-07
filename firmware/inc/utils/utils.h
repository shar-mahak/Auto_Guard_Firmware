#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "utils/content_data.h"

#ifdef __cplusplus
extern "C" {
#endif

bool is_imei_set(const uint8_t *imei);
bool is_mac_set(const uint8_t *mac);
uint16_t swap_uint16_endian(uint16_t val);
uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);

// Generic content string to byte array conversion
const uint8_t *get_content_bytes(content_id_t content_id, uint8_t *output_len);

void reverse_array(uint8_t *start, uint8_t len);

#ifdef __cplusplus
}
#endif
