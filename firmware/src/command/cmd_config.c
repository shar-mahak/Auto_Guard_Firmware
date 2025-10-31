#include <zephyr/logging/log.h>

#include "command/cmd_config.h"
#include "core/terminal_info.h"
#include "management/storage.h"
#include "management/relay_manager.h"
#include "management/siren_manager.h"
#include "utils/content_data.h"
#include "utils/utils.h"

LOG_MODULE_REGISTER(cmd_config, LOG_LEVEL_INF);

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Save configuration to storage and return appropriate response
 * @param success_content_id Content ID for successful save
 * @param error_content_id Content ID for save error
 * @param operation_name Name of operation for logging
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
static uint8_t *save_config_and_respond(content_id_t success_content_id, 
                                       content_id_t error_content_id,
                                       const char *operation_name,
                                       uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("CFG: NULL response length pointer");
        return NULL;
    }

    int err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_ERR("CFG: Failed to save %s: %d", operation_name, err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(error_content_id, rsp_len);
    }

    LOG_INF("CFG: %s saved successfully", operation_name);
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(success_content_id, rsp_len);
}

// --- Mode Configuration Handlers ---

/**
 * @brief Handle SETMODEMANUAL command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_manual(int value, uint8_t *rsp_len)
{
    LOG_INF("CFG: Setting mode to MANUAL");
    
    terminal_info.config.mode_settings.mode = MODE_MANUAL;
    
    return save_config_and_respond(CONTENT_MODE_MANUAL, CONTENT_ID_CONFIG_ERROR, 
                                  "Manual Mode configuration", rsp_len);
}

/**
 * @brief Handle SETMODEAUTOMATIC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_automatic(int value, uint8_t *rsp_len)
{
    LOG_INF("CFG: Setting mode to AUTOMATIC");
    
    terminal_info.config.mode_settings.mode = MODE_AUTOMATIC;
    
    return save_config_and_respond(CONTENT_MODE_AUTOMATIC, CONTENT_ID_CONFIG_ERROR,
                                  "Automatic Mode configuration", rsp_len);
}

/**
 * @brief Handle SETMODESERVICE command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_mode_service(int value, uint8_t *rsp_len)
{
    LOG_INF("CFG: Setting mode to SERVICE");
    
    // Turn off relay and siren when entering service/maintenance mode
    relay_turn_off();
    siren_manager_turn_off();
    
    terminal_info.config.mode_settings.mode = MODE_SERVICE;
    
    return save_config_and_respond(CONTENT_MODE_SERVICE, CONTENT_ID_CONFIG_ERROR,
                                  "Service Mode configuration", rsp_len);
}

// --- BLE Security Configuration Handlers ---

/**
 * @brief Handle SETBLEPASSKEY command
 * @param value BLE passkey value
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_ble_passkey(int value, uint8_t *rsp_len)
{
    LOG_INF("CFG: Setting BLE passkey to %d", value);
    
    terminal_info.config.ble_security_settings.ble_passkey = (uint32_t)value;
    
    return save_config_and_respond(CONTENT_ID_BLE_CONFIG_OK, CONTENT_ID_BLE_CONFIG_ERROR,
                                  "BLE passkey configuration", rsp_len);
}

/**
 * @brief Handle SETBLESEC command
 * @param value 1 to enable, 0 to disable BLE security
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_ble_security(int value, uint8_t *rsp_len)
{
    bool enable = (value != 0);
    LOG_INF("CFG: %s BLE security", enable ? "Enabling" : "Disabling");
    
    terminal_info.config.ble_security_settings.ble_security_enabled = enable;
    
    return save_config_and_respond(CONTENT_ID_BLE_CONFIG_OK, CONTENT_ID_BLE_CONFIG_ERROR,
                                  "BLE security configuration", rsp_len);
}

// --- Auto Relay Configuration Handlers ---

/**
 * @brief Handle SETRELAY3X command
 * @param value 1 to enable, 0 to disable 3x charge off relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_charge_off_3x(int value, uint8_t *rsp_len)
{
    bool enable = (value != 0);
    LOG_INF("CFG: %s auto relay charge off 3x", enable ? "Enabling" : "Disabling");
    
    terminal_info.config.auto_relay_settings.auto_relay_charge_off_3x = enable;
    
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay charge off 3x configuration", rsp_len);
}

/**
 * @brief Handle SETRELAYBLE command
 * @param value 1 to enable, 0 to disable BLE charge relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_charge_ble(int value, uint8_t *rsp_len)
{
    bool enable = (value != 0);
    LOG_INF("CFG: %s auto relay charge + BLE", enable ? "Enabling" : "Disabling");
    
    terminal_info.config.auto_relay_settings.auto_relay_charge_ble = enable;
    
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay charge + BLE configuration", rsp_len);
}

/**
 * @brief Handle SETRELAYSIM command
 * @param value 1 to enable, 0 to disable SIM remove relay
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_auto_relay_sim_remove(int value, uint8_t *rsp_len)
{
    bool enable = (value != 0);
    LOG_INF("CFG: %s auto relay SIM remove", enable ? "Enabling" : "Disabling");
    
    terminal_info.config.auto_relay_settings.auto_relay_sim_remove = enable;
    
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay SIM remove configuration", rsp_len);
}

// --- Initialization ---

/**
 * @brief Initialize configuration command module
 * @return 0 on success, negative error code on failure
 */
int cmd_config_init(void)
{
    LOG_INF("CFG: Configuration Commands initialized");
    return 0;
}
