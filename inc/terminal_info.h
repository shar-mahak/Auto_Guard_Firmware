#pragma once
#include <stdint.h>

#define MAC_LEN 6
#define IMEI_LEN 8

typedef struct {
    uint8_t macid[MAC_LEN];
    uint8_t whitelisted_mac[MAC_LEN];
    uint8_t rssi_val;
    uint8_t mode; // Device mode (MANUAL, AUTOMATIC, SERVICE)
    uint8_t ignition_status;
    uint8_t siron_status;
    uint8_t relay_status;
    uint16_t power_in_voltage;      // ADC_PWR_IN
    uint16_t ign_in_voltage;        // ADC_IGN_IN  
    uint16_t ign_out_voltage;       // ADC_IGN_OUT
    uint16_t boost_out_voltage;     // ADC_BOOST_OUT
    uint32_t save_counter;          // Debug: Track how many times this was saved
} __attribute__((packed)) terminal_info_t;

extern terminal_info_t terminal_info;