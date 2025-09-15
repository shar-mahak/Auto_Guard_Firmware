#pragma once
#include <stdint.h>

#define MAC_LEN 6
#define IMEI_LEN 8

typedef struct {
    uint8_t macid[MAC_LEN];
    uint8_t whitelisted_imei[IMEI_LEN];
    uint8_t rssi_val;
    uint8_t mode; // Add mode field to track device mode (MANUAL, AUTOMATIC, SERVICE)
    uint8_t battery_level;
    uint8_t charger_connected;
    uint8_t ignition_status;
    uint8_t siron_status;
    uint8_t relay_status;
} terminal_info_t;
