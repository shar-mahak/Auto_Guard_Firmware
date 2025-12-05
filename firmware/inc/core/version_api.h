#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// VERSION API FUNCTIONS
// ============================================================================

/**
 * @brief Get firmware version as decimal number (e.g., 2.0.1 → 201)
 * Returns version as uint16_t: MAJOR*100 + MINOR*10 + PATCH
 * Can be converted to 2-byte array: [high_byte, low_byte]
 */
uint16_t firmware_version_get_decimal(void);

/**
 * @brief Get firmware version as Hex value of 1 byte
 * 
 * Bits:
 *   7     6     5     4     3     2     1    0
 * [ma1] [ma0] [mi2] [mi1] [mi0] [pa2] [pa1] [pa0]
 *   |------|    |-----------|     |-----------|
 *     major         minor              patch
 * 
 * Range: 0.0.0 to 3.7.7
 * 
 * @return firmware version (1 byte)
 */
uint8_t firmware_version_get_hex(void);

/**
 * @brief Get hardware version as decimal number (e.g., 2.0.1 → 201)
 * Returns version as uint16_t: MAJOR*100 + MINOR*10 + PATCH
 * Can be converted to 2-byte array: [high_byte, low_byte]
 */
uint16_t hardware_version_get_decimal(void);

/**
 * @brief Get hardware version as Hex value of 1 byte
 * 
 * Bits:
 *   7     6     5     4     3     2     1    0
 * [ma1] [ma0] [mi2] [mi1] [mi0] [pa2] [pa1] [pa0]
 *   |------|    |-----------|     |-----------|
 *    major          minor              patch
 * 
 * Range: 0.0.0 to 3.7.7
 * @return hardware version (1 byte)
 */
 uint8_t hardware_version_get_hex(void);

/**
 * @brief Print version information to log
 */
void firmware_version_print(void);

#ifdef __cplusplus
}
#endif

