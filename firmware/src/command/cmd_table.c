#include <stddef.h>
#include <string.h>

#include "command/cmd_table.h"
#include "command/cmd_charge.h"
#include "command/cmd_relay.h"
#include "command/cmd_siron.h"
#include "command/cmd_mac.h"
#include "command/cmd_config.h"
#include "command/cmd_system.h"

#define COMMAND_TABLE_SIZE 24

static const command_entry_t command_table[] = {
    { "CHARGEON",      handle_charge_on },
    { "CHARGEOFF",     handle_charge_off },
    { "RELAYON",       handle_relay_on },
    { "RELAYOFF",      handle_relay_off },
    { "SRNON",         handle_siren_on },
    { "SRNOFF",        handle_siren_off },
    { "MAINTENANCEON", handle_mode_service },
    { "MAINTENANCEOFF", handle_mode_manual },
    { "PROTECTON",     handle_mode_automatic },
    { "PROTECTOFF",    handle_mode_manual },
    { "SETMAC",        handle_set_mac },
    { "GETMAC",        handle_get_mac },
    { "SETMODEMANUAL",    handle_mode_manual },
    { "SETMODEAUTOMATIC", handle_mode_automatic },
    { "SETMODESERVICE",   handle_mode_service },
    { "SETBLEPASSKEY", handle_ble_passkey },
    { "SETBLESEC",     handle_ble_security },
    { "SETRELAY3X", handle_auto_relay_charge_off_3x },
    { "SETRELAYBLE", handle_auto_relay_charge_ble },
    { "SETRELAYSIM", handle_auto_relay_sim_remove },
    { "FACTORYRESET", handle_factory_reset },
    { "GETINFO",       handle_get_info },
    { "RESET",         handle_reset },
    { "DEBUGDATA",      handle_add_debug_data },
    { "SMP",            handle_gatt_smp_en_dis },
    { NULL,            NULL }
};

const command_entry_t *get_command_entry(const char *cmd_str)
{
    if (!cmd_str) return NULL;
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (strcmp(cmd_str, command_table[i].name) == 0) {
            return &command_table[i];
        }
    }
    return NULL;
}

