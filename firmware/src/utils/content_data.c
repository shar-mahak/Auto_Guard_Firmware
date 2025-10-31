#include "utils/content_data.h"
#include <stddef.h>

const char *content_strings[] = {
    "IGN ON OK",              // enum 0
    "IGN OFF OK",             // enum 1
    "SRN OFF OK",             // enum 2
    "SRN ON OK",              // enum 3
    "THEFT ON OK",            // enum 4
    "THEFT OFF OK",           // enum 5
    "MAIN ON OK",             // enum 6
    "MAIN OFF OK",            // enum 7
    "SNZ ON OK",              // enum 8
    "SNZ OFF OK",             // enum 9
    "CNA:MAIN_ON",            // enum 10
    "CHARGE_ON!!",            // enum 11 (CONTENT_ID_CHARGE_ON - duplicate)
    "CHARGE_OFF!",            // enum 12 (CONTENT_ID_CHARGE_OFF - duplicate)
    "CNA:CRG_OFF",            // enum 13 (CONTENT_ID_CNA_CHARGE_OFF - duplicate)
    "CNA:RELAYON",            // enum 14 (CONTENT_ID_CNA_RELAY_ON - duplicate)
    "SOK:RELAYON",            // enum 15 (CONTENT_ID_RELAY_ON_SO - duplicate)
    "CNA:BATTOFF",            // enum 16 (CONTENT_ID_CNA_POWER - duplicate)
    "IMEI OK",                // enum 17 (CONTENT_ID_IMEI_OK - duplicate)
    "IMEI ERR",               // enum 18 (CONTENT_ID_IMEI_ERROR - duplicate)
    "MAC OK",                 // enum 19 (CONTENT_ID_MAC_OK - duplicate)
    "MAC ERR",                // enum 20 (CONTENT_ID_MAC_ERROR - duplicate)
    "MODE_MANUAL SET",        // enum 21 (CONTENT_MODE_MANUAL)
    "MODE_AUTOMATIC SET",     // enum 22 (CONTENT_MODE_AUTOMATIC)
    "MODE_SERVICE SET",       // enum 23 (CONTENT_MODE_SERVICE)
    "CONFIG OK",              // enum 24 (CONTENT_ID_CONFIG_OK)
    "CONFIG ERR",             // enum 25 (CONTENT_ID_CONFIG_ERROR)
    "BLE CONFIG OK",          // enum 26 (CONTENT_ID_BLE_CONFIG_OK)
    "BLE CONFIG ERR",         // enum 27 (CONTENT_ID_BLE_CONFIG_ERROR)
    "AUTO RELAY OK",          // enum 28 (CONTENT_ID_AUTO_RELAY_CONFIG_OK)
    "AUTO RELAY ERR",         // enum 29 (CONTENT_ID_AUTO_RELAY_CONFIG_ERROR)
    "FACTORY RESET OK",       // enum 30 (CONTENT_ID_FACTORY_RESET_OK)
    "RESET OK",               // enum 31 (CONTENT_ID_RESET_OK)
    NULL
};
