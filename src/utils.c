#include "utils.h"
#include <stdlib.h>
#include <string.h>

// Assuming IMEI_LEN is a standard size, e.g., 8 bytes.
// It's better to define this in a common header like peripheral_info.h
#define IMEI_LEN 8 

bool is_imei_set(const uint8_t *imei) {
    if (!imei) {
        return false;
    }
    // A simple check to see if the IMEI is all zeros.
    for (int i = 0; i < IMEI_LEN; i++) {
        if (imei[i] != 0) {
            return true; // Found a non-zero byte, so IMEI is considered set.
        }
    }
    return false; // All bytes were zero.
}

// Swap endian of uint16_t
uint16_t swap_uint16_endian(uint16_t val)
{
    return (val << 8) | (val >> 8);
}

// CRC-16 (Modbus) calculation example
uint16_t generate_packet_CRC_16(const uint8_t *data, uint16_t offset, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    uint16_t i, j;

    for (i = offset; i < offset + length; i++)
    {
        crc ^= data[i];
        for (j = 0; j < 8; j++)
        {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc = (crc >> 1);
        }
    }
    return crc;
}

uint8_t *create_subarray(const uint8_t *src, size_t start, size_t end)
{
    if (src == NULL || end <= start)
        return NULL;

    size_t len = end - start;
    uint8_t *dest = malloc(len);
    if (!dest)
        return NULL;

    memcpy(dest, src + start, len);
    return dest;
}
