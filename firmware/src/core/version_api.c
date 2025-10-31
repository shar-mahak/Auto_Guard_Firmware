#include "version.h"
#include "core/version_api.h"
#include <zephyr/logging/log.h>
#include <stdio.h>
#include <stdint.h>

LOG_MODULE_REGISTER(version_api, LOG_LEVEL_INF);

const char* firmware_version_get_string(void)
{
    return FIRMWARE_VERSION_STRING;
}

const char* hardware_version_get_string(void)
{
    return HARDWARE_VERSION_STRING;
}

const char* firmware_version_get_string_prefixed(void)
{
    static char version_string[16];
    snprintf(version_string, sizeof(version_string), "FW_%s", FIRMWARE_VERSION_STRING);
    return version_string;
}

const char* hardware_version_get_string_prefixed(void)
{
    static char version_string[16];
    snprintf(version_string, sizeof(version_string), "HW_%s", HARDWARE_VERSION_STRING);
    return version_string;
}

uint8_t firmware_version_get_compact(void)
{
    // Compact format: (MAJOR & 0x0F) << 4 | (MINOR & 0x0F)
    return ((FIRMWARE_VERSION_MAJOR & 0x0F) << 4) | (FIRMWARE_VERSION_MINOR & 0x0F);
}

uint8_t hardware_version_get_compact(void)
{
    // Compact format: (MAJOR & 0x0F) << 4 | (MINOR & 0x0F)
    return ((HARDWARE_VERSION_MAJOR & 0x0F) << 4) | (HARDWARE_VERSION_MINOR & 0x0F);
}

void firmware_version_print(void)
{
    // Calculate MCUboot version: (MAJOR<<24) | (MINOR<<16) | (PATCH<<8)
    uint32_t mcuboot_version = ((FIRMWARE_VERSION_MAJOR << 24) | 
                                (FIRMWARE_VERSION_MINOR << 16) | 
                                (FIRMWARE_VERSION_PATCH << 8));
    
    LOG_INF("Firmware Version: %s", FIRMWARE_VERSION_STRING);
    LOG_INF("Hardware Version: %s", HARDWARE_VERSION_STRING);
    LOG_INF("MCUboot Image Version: 0x%08X", mcuboot_version);
}
