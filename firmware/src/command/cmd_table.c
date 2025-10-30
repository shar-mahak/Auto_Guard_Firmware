#include <stddef.h>
#include <string.h>

#include "command/cmd_table.h"
#include "command/cmd_charge.h"
#include "command/cmd_relay.h"
#include "command/cmd_siron.h"
#include "command/cmd_mac.h"
#include "command/cmd_config.h"

// --- Constants ---
#define COMMAND_TABLE_SIZE 21  // Total number of commands (excluding sentinel)

// --- Command Table ---
// Organized by category for better maintainability
static const command_entry_t command_table[] = {
    // Device Control Commands
    { "CHARGEON",      handle_charge_on },
    { "CHARGEOFF",     handle_charge_off },
    { "RELAYON",       handle_relay_on },
    { "RELAYOFF",      handle_relay_off },
    { "SRNON",         handle_siren_on },
    { "SRNOFF",        handle_siren_off },
    
    // Legacy Mode Commands (for backward compatibility)
    { "MAINTENANCEON", handle_mode_service },      
    { "MAINTENANCEOFF", handle_mode_manual },       
    { "PROTECTON",     handle_mode_automatic },    
    { "PROTECTOFF",    handle_mode_manual },       
    
    // MAC Address Commands
    { "SETMAC",        handle_set_mac },
    { "GETMAC",        handle_get_mac },
    
    // Mode Configuration Commands
    { "SETMODEMANUAL",    handle_mode_manual },
    { "SETMODEAUTOMATIC", handle_mode_automatic },
    { "SETMODESERVICE",   handle_mode_service },
    
    // BLE Security Configuration Commands
    { "SETBLEPASSKEY", handle_ble_passkey },
    { "SETBLESEC",     handle_ble_security },
    
    // Auto Relay Configuration Commands
    { "SETRELAY3X", handle_auto_relay_charge_off_3x },
    { "SETRELAYBLE", handle_auto_relay_charge_ble },
    { "SETRELAYSIM", handle_auto_relay_sim_remove },
    
    // Sentinel to mark end
    { NULL,            NULL }
};

// --- Public Functions ---

/**
 * @brief Find command entry by name
 * @param cmd_str Command string to search for
 * @return Pointer to command entry or NULL if not found
 */
const command_entry_t *get_command_entry(const char *cmd_str)
{
    if (!cmd_str) {
        return NULL;
    }
    
    // Linear search through command table
    for (int i = 0; i < COMMAND_TABLE_SIZE; i++) {
        if (strcmp(cmd_str, command_table[i].name) == 0) {
            return &command_table[i];
        }
    }
    
    return NULL;
}

/**
 * @brief Get total number of registered commands
 * @return Number of commands in the table
 */
size_t get_command_count(void)
{
    return COMMAND_TABLE_SIZE;
}
