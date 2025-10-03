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
} peripheral_info_t;  // Removed packed attribute to prevent unaligned access

// Global instance declaration
extern peripheral_info_t peripheral_info;
