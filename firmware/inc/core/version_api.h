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
 * @brief 
 * 
 * @return uint8_t 
 */
uint8_t firmware_version_1byte(void);

/**
 * @brief Get hardware version as decimal number (e.g., 2.0.1 → 201)
 * Returns version as uint16_t: MAJOR*100 + MINOR*10 + PATCH
 * Can be converted to 2-byte array: [high_byte, low_byte]
 */
uint16_t hardware_version_get_decimal(void);

/**
 * @brief 
 * 
 */
 uint8_t hardware_version_1byte(void);

/**
 * @brief Print version information to log
 */
void firmware_version_print(void);

#ifdef __cplusplus
}
#endif

