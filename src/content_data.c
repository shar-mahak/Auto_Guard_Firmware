#include "content_data.h"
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
    "MODE_M",
    "MODE_A",
    "MODE_S",
    NULL                   // 23 - placeholder for INFOLOG
};
