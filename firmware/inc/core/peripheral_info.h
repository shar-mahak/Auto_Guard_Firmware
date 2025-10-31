#pragma once
#include <stdint.h>

typedef struct {
    uint8_t imei[8];
    uint8_t speed;
    uint8_t status;
    uint8_t chargoff_count;
    uint8_t ble_connected;
    uint8_t charger_connected;
    uint8_t ignition_status;
    uint32_t speed_last_update_ms;  /**< Timestamp (uptime in ms) when speed was last updated */
} peripheral_info_t;  // Removed packed attribute to prevent unaligned access

// ============================================================================
// DEFAULT CONFIGURATION
// ============================================================================

/**
 * @brief Default peripheral info configuration (all zeros)
 */
#define PERIPHERAL_INFO_DEFAULT { \
    .imei = {0, 0, 0, 0, 0, 0, 0, 0}, \
    .speed = 0, \
    .status = 0, \
    .chargoff_count = 0, \
    .ble_connected = 0, \
    .charger_connected = 0, \
    .ignition_status = 0, \
    .speed_last_update_ms = 0 \
}

// Global instance declaration
extern peripheral_info_t peripheral_info;

/**
 * @brief Initialize peripheral_info with defaults
 * 
 * @return int 0 on success, negative error code on failure
 */
int peripheral_info_init(void);