#pragma once
#include <stdint.h>

// Content data structures and function prototypes

#define CONTENT_R_LEN 12  // Maximum content length for byte array conversion

// Content ID enumeration for efficient string-to-byte conversion
typedef enum {
    CONTENT_ID_IGN_ON = 0,
    CONTENT_ID_IGN_OFF,
    CONTENT_ID_SRN_OFF,
    CONTENT_ID_SRN_ON,
    CONTENT_ID_PROTECT_ON,
    CONTENT_ID_PROTECT_OFF,
    CONTENT_ID_MAIN_ON,
    CONTENT_ID_MAIN_OFF,
    CONTENT_ID_SNZ_ON,
    CONTENT_ID_SNZ_OFF,
    CONTENT_ID_CNA_MAIN_ON,
    CONTENT_ID_CHARGE_ON,
    CONTENT_ID_CHARGE_OFF,
    CONTENT_ID_CNA_CHARGE_OFF,
    CONTENT_ID_CNA_RELAY_ON,
    CONTENT_ID_RELAY_ON_SO,
    CONTENT_ID_CNA_POWER,
    CONTENT_ID_IMEI_OK,
    CONTENT_ID_IMEI_ERROR,
    CONTENT_ID_MAC_OK,
    CONTENT_ID_MAC_ERROR,
    CONTENT_MODE_MANUAL,
    CONTENT_MODE_AUTOMATIC,
    CONTENT_MODE_SERVICE,
    // Configuration response messages
    CONTENT_ID_CONFIG_OK,
    CONTENT_ID_CONFIG_ERROR,
    CONTENT_ID_BLE_CONFIG_OK,
    CONTENT_ID_BLE_CONFIG_ERROR,
    CONTENT_ID_AUTO_RELAY_CONFIG_OK,
    CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
    CONTENT_ID_INFOLOG,
    CONTENT_ID_COUNT
} content_id_t;

// Content strings array declaration
extern const char *content_strings[];

// Main function to convert string content to byte array is now in utils.h
// Use get_content_bytes(content_id, &len) directly in command handlers
