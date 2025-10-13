#include <stddef.h>         // For NULL
#include <string.h>         // For strcmp

#include "command/cmd_table.h"
#include "command/cmd_charge.h"
#include "command/cmd_relay.h"
#include "command/cmd_siron.h"
#include "command/cmd_maintenance.h"
#include "command/cmd_protect.h"
#include "command/cmd_mac.h"
#include "command/cmd_modex.h"
// Add other handler headers as needed

static const command_entry_t command_table[] = {
    { "CHARGEON",      handle_charge_on },
    { "CHARGEOFF",     handle_charge_off },
    { "RELAYON",       handle_relay_on },
    { "RELAYOFF",      handle_relay_off },
    { "SRNON",         handle_siren_on },
    { "SRNOFF",        handle_siren_off },
    { "MAINTENANCEON", handle_maintenance_enable },
    { "MAINTENANCEOFF",handle_maintenance_disable },
    { "PROTECTON",     handle_protect_enable },
    { "PROTECTOFF",    handle_protect_disable },
    { "SETMAC",        handle_set_mac },
    { "GETMAC",        handle_get_mac },
    { "MODE_0",        handle_mode0},
    { "MODE_1",        handle_mode1},
    { "MODE_2",        handle_mode2},
    { "INFOLOG",       NULL },           // TODO: Add actual handler for INFOLOG
    { NULL,            NULL }            // Sentinel to mark end
};

const command_entry_t *get_command_entry(const char *cmd_str)
{
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (strcmp(cmd_str, command_table[i].name) == 0) {
            return &command_table[i];
        }
    }
    return NULL;
}
