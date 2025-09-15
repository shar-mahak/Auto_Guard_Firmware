#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

bool is_imei_set(const uint8_t *imei);
uint16_t swap_uint16_endian(uint16_t val);
uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length);
uint8_t *create_subarray(const uint8_t *src, size_t start, size_t end);

#ifdef __cplusplus
}
#endif
