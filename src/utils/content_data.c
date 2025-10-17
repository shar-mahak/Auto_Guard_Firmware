#include "utils/content_data.h"
#include <stddef.h>

// String constants stored in flash (automatically placed in .rodata section)
const char *content_strings[] = {
    "IGN ON OK",           // 0
    "IGN OFF OK",          // 1
    "SRN OFF OK",          // 2
    "SRN ON OK",           // 3
    "THEFT ON OK",         // 4
    "THEFT OFF OK",        // 5
    "MAIN ON OK",          // 6
    "MAIN OFF OK",         // 7
    "SNZ ON OK",           // 8
    "SNZ OFF OK",          // 9
    "CNA:MAIN_ON",         // 10
    "CHARGE_ON!!",         // 11
    "CHARGE_OFF!",         // 12
    "CNA:CRG_OFF",         // 13
    "CNA:RELAYON",         // 14
    "SOK:RELAYON",         // 15
    "CNA:BATTOFF",         // 16
    "IMEI OK",             // 17
    "IMEI ERR",            // 18
    "MAC OK",              // 19
    "MAC ERR",             // 20
    "MODE_MANUAL SET",
    "MODE_AUTOMATIC SET",
    "MODE_SERVICE SET",
    "CONFIG OK",           // 24 - CONTENT_ID_CONFIG_OK
    "CONFIG ERR",          // 25 - CONTENT_ID_CONFIG_ERROR
    "BLE CONFIG OK",       // 26 - CONTENT_ID_BLE_CONFIG_OK
    "BLE CONFIG ERR",      // 27 - CONTENT_ID_BLE_CONFIG_ERROR
    "AUTO RELAY OK",       // 28 - CONTENT_ID_AUTO_RELAY_CONFIG_OK
    "AUTO RELAY ERR",      // 29 - CONTENT_ID_AUTO_RELAY_CONFIG_ERROR
    NULL                   // 30 - placeholder for INFOLOG
};
