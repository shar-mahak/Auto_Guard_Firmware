#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// VERSION API FUNCTIONS
// ============================================================================

/**
 * @brief Get firmware version string (e.g., "3.0.0")
 */
const char* firmware_version_get_string(void);

/**
 * @brief Get hardware version string (e.g., "3.0.0")
 */
const char* hardware_version_get_string(void);

/**
 * @brief Get firmware version as prefixed string (e.g., "FW_3.0.0")
 */
const char* firmware_version_get_string_prefixed(void);

/**
 * @brief Get hardware version as prefixed string (e.g., "HW_3.0.0")
 */
const char* hardware_version_get_string_prefixed(void);

/**
 * @brief Get firmware version as compact byte (MAJOR<<4 | MINOR)
 * Used in binary protocols (health packets)
 */
uint8_t firmware_version_get_compact(void);

/**
 * @brief Get hardware version as compact byte (MAJOR<<4 | MINOR)
 * Used in binary protocols (health packets)
 */
uint8_t hardware_version_get_compact(void);

/**
 * @brief Print version information to log
 */
void firmware_version_print(void);

#ifdef __cplusplus
}
#endif

