#include "version.h"
#include "core/version_api.h"
#include <zephyr/logging/log.h>
#include <stdint.h>

LOG_MODULE_REGISTER(version_api, LOG_LEVEL_INF);

// ============================================================================
// VERSION PARSING HELPERS (fallback if CMake definitions not available)
// ============================================================================

/**
 * @brief Parse version string to extract MAJOR, MINOR, PATCH
 * @param version_string Version string (e.g., "2.0.1")
 * @param major Output parameter for major version
 * @param minor Output parameter for minor version
 * @param patch Output parameter for patch version
 * @return 0 on success, -1 on error
 */
static int parse_version_string(const char *version_string, uint8_t *major, uint8_t *minor, uint8_t *patch)
{
    if (!version_string || !major || !minor || !patch) {
        return -1;
    }
    
    // Manual parsing: "MAJOR.MINOR.PATCH"
    const char *ptr = version_string;
    int val;
    
    // Parse MAJOR
    val = 0;
    while (*ptr >= '0' && *ptr <= '9') {
        val = val * 10 + (*ptr - '0');
        ptr++;
    }
    if (*ptr != '.' || val > 255) return -1;
    *major = (uint8_t)val;
    ptr++; // Skip '.'
    
    // Parse MINOR
    val = 0;
    while (*ptr >= '0' && *ptr <= '9') {
        val = val * 10 + (*ptr - '0');
        ptr++;
    }
    if (*ptr != '.' || val > 255) return -1;
    *minor = (uint8_t)val;
    ptr++; // Skip '.'
    
    // Parse PATCH
    val = 0;
    while (*ptr >= '0' && *ptr <= '9') {
        val = val * 10 + (*ptr - '0');
        ptr++;
    }
    if (*ptr != '\0' && *ptr != ' ') return -1; // Should be end of string or space
    if (val > 255) return -1;
    *patch = (uint8_t)val;
    
    return 0;
}

/**
 * @brief Get firmware version components (always parses from version.h)
 */
static void get_firmware_version_components(uint8_t *major, uint8_t *minor, uint8_t *patch)
{
    // Always parse from version.h string to ensure it's the source of truth
    // This avoids issues with stale CMake cache or incorrect compile definitions
    LOG_DBG("VERSION: Parsing firmware version from string: '%s'", FIRMWARE_VERSION_STRING);
    if (parse_version_string(FIRMWARE_VERSION_STRING, major, minor, patch) != 0) {
        LOG_ERR("VERSION: Failed to parse firmware version string '%s'", FIRMWARE_VERSION_STRING);
        // Fallback to CMake definitions if parsing fails
#ifdef FIRMWARE_VERSION_MAJOR
        *major = FIRMWARE_VERSION_MAJOR;
        *minor = FIRMWARE_VERSION_MINOR;
        *patch = FIRMWARE_VERSION_PATCH;
        LOG_WRN("VERSION: Using CMake fallback: %u.%u.%u", *major, *minor, *patch);
#else
        *major = 3;
        *minor = 0;
        *patch = 0;
        LOG_WRN("VERSION: Using default fallback: 3.0.0");
#endif
    } else {
        LOG_DBG("VERSION: Parsed firmware version: %u.%u.%u", *major, *minor, *patch);
    }
}

/**
 * @brief Get hardware version components (always parses from version.h)
 */
static void get_hardware_version_components(uint8_t *major, uint8_t *minor, uint8_t *patch)
{
    // Always parse from version.h string to ensure it's the source of truth
    // This avoids issues with stale CMake cache or incorrect compile definitions
    LOG_DBG("VERSION: Parsing hardware version from string: '%s'", HARDWARE_VERSION_STRING);
    if (parse_version_string(HARDWARE_VERSION_STRING, major, minor, patch) != 0) {
        LOG_ERR("VERSION: Failed to parse hardware version string '%s'", HARDWARE_VERSION_STRING);
        // Fallback to CMake definitions if parsing fails
#ifdef HARDWARE_VERSION_MAJOR
        *major = HARDWARE_VERSION_MAJOR;
        *minor = HARDWARE_VERSION_MINOR;
        *patch = HARDWARE_VERSION_PATCH;
        LOG_WRN("VERSION: Using CMake fallback: %u.%u.%u", *major, *minor, *patch);
#else
        *major = 3;
        *minor = 0;
        *patch = 0;
        LOG_WRN("VERSION: Using default fallback: 3.0.0");
#endif
    } else {
        LOG_DBG("VERSION: Parsed hardware version: %u.%u.%u", *major, *minor, *patch);
    }
}

uint16_t firmware_version_get_decimal(void)
{
    uint8_t major, minor, patch;
    get_firmware_version_components(&major, &minor, &patch);
    // Convert version to decimal: MAJOR*100 + MINOR*10 + PATCH
    // Example: 2.0.1 → 2*100 + 0*10 + 1 = 201
    // Returns as uint16_t (2 bytes): high_byte = (value >> 8) & 0xFF, low_byte = value & 0xFF
    uint16_t decimal = (major * 100) + (minor * 10) + patch;
    LOG_DBG("VERSION: Firmware decimal: %u.%u.%u -> %u (0x%02X)", major, minor, patch, decimal, decimal & 0xFF);
    return decimal;
}

uint8_t firmware_version_get_hex(void)
{
    uint8_t major, minor, patch;
    get_firmware_version_components(&major, &minor, &patch);
    LOG_DBG("Firmware Version: %d.%d.%d", major, minor, patch);

    uint8_t retvalue = (major << 6) | (minor << 3) | (patch << 0);
    LOG_DBG("Firmware version generated: %d.%d.%d", ((retvalue>>6) & 0x03), ((retvalue>>3) & 0x07), ((retvalue>>0) & 0x07));
    return retvalue;
}

uint16_t hardware_version_get_decimal(void)
{
    uint8_t major, minor, patch;
    get_hardware_version_components(&major, &minor, &patch);
    // Convert version to decimal: MAJOR*100 + MINOR*10 + PATCH
    // Example: 2.0.1 → 2*100 + 0*10 + 1 = 201
    // Returns as uint16_t (2 bytes): high_byte = (value >> 8) & 0xFF, low_byte = value & 0xFF
    uint16_t decimal = (major * 100) + (minor * 10) + patch;
    LOG_DBG("VERSION: Hardware decimal: %u.%u.%u -> %u (0x%02X)", major, minor, patch, decimal, decimal & 0xFF);
    return decimal;
}

uint8_t hardware_version_get_hex(void)
{
    uint8_t major, minor, patch;
    get_hardware_version_components(&major, &minor, &patch);
    LOG_DBG("Hardware Version: %d.%d.%d", major, minor, patch);

    uint8_t retvalue = (major << 6) | (minor << 3) | (patch << 0);
    LOG_DBG("Hardware version generated: %d.%d.%d", ((retvalue>>6) & 0x03), ((retvalue>>3) & 0x07), ((retvalue>>0) & 0x07));
    return retvalue;

    return retvalue;
}

void firmware_version_print(void)
{
    uint8_t fw_major, fw_minor, fw_patch;
    uint8_t hw_major, hw_minor, hw_patch;
    
    get_firmware_version_components(&fw_major, &fw_minor, &fw_patch);
    get_hardware_version_components(&hw_major, &hw_minor, &hw_patch);
    
    // Calculate MCUboot version: (MAJOR<<24) | (MINOR<<16) | (PATCH<<8)
    uint32_t mcuboot_version = ((fw_major << 24) | 
                                (fw_minor << 16) | 
                                (fw_patch << 8));
    
    LOG_INF("Firmware Version: %s", FIRMWARE_VERSION_STRING);
    LOG_INF("Hardware Version: %s", HARDWARE_VERSION_STRING);
    LOG_INF("MCUboot Image Version: 0x%08X", mcuboot_version);
}
