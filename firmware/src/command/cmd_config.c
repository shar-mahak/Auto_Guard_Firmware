#include <zephyr/logging/log.h>
#include <zephyr/mgmt/mcumgr/transport/smp_bt.h> // for smp_bt_register(), smp_bt_unregister()

#include "command/cmd_config.h"
#include "core/terminal_info.h"
#include "management/storage.h"
#include "management/relay_manager.h"
#include "management/siren_manager.h"
#include "management/event_notify_manager.h"
#include "utils/content_data.h"
#include "utils/utils.h"

LOG_MODULE_REGISTER(cmd_config, LOG_LEVEL_INF);

extern terminal_info_t terminal_info;

static uint8_t *save_config_and_respond(content_id_t success_content_id, 
                                       content_id_t error_content_id,
                                       const char *operation_name,
                                       uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("CFG: NULL rsp_len");
        return NULL;
    }

    int err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_ERR("CFG: Save failed: %d", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(error_content_id, rsp_len);
    }

    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(success_content_id, rsp_len);
}

uint8_t *handle_mode_manual(int value, uint8_t *rsp_len)
{
    // Only turn off relay/siren if they were triggered by auto logic
    // Preserve manual-triggered states
    relay_trigger_mode_t relay_trigger = terminal_info.config.relay_settings.relay_triggered_mode;
    
    if (relay_trigger == RELAY_TRIGGER_AUTO_CHARGE_OFF_3X ||
        relay_trigger == RELAY_TRIGGER_AUTO_CHARGE_BLE ||
        relay_trigger == RELAY_TRIGGER_AUTO_SIM_REMOVE) {
        // Relay was auto-triggered, turn it off
        relay_turn_off();
        
        // If siren is on and relay was auto-triggered, likely siren was also auto-triggered
        // Turn off siren as well
        if (terminal_info.runtime.siren_settings.siren_status) {
            siren_manager_turn_off();
        }
    }
    
    // Reset all auto relay/siren triggers (disable ongoing auto logic)
    event_notify_manager_reset_state();
    
    terminal_info.config.mode_settings.mode = MODE_MANUAL;
    return save_config_and_respond(CONTENT_MODE_MANUAL, CONTENT_ID_CONFIG_ERROR, 
                                  "Manual Mode", rsp_len);
}

uint8_t *handle_mode_automatic(int value, uint8_t *rsp_len)
{
    terminal_info.config.mode_settings.mode = MODE_AUTOMATIC;
    return save_config_and_respond(CONTENT_MODE_AUTOMATIC, CONTENT_ID_CONFIG_ERROR,
                                  "Automatic Mode", rsp_len);
}

uint8_t *handle_mode_service(int value, uint8_t *rsp_len)
{
    // Turn off relay and siren when switching to service mode
    relay_turn_off();
    siren_manager_turn_off();
    
    // Reset all auto relay/siren triggers
    event_notify_manager_reset_state();
    
    terminal_info.config.mode_settings.mode = MODE_SERVICE;
    return save_config_and_respond(CONTENT_MODE_SERVICE, CONTENT_ID_CONFIG_ERROR,
                                  "Service Mode", rsp_len);
}

uint8_t *handle_ble_passkey(int value, uint8_t *rsp_len)
{
    terminal_info.config.ble_security_settings.ble_passkey = (uint32_t)value;
    return save_config_and_respond(CONTENT_ID_BLE_CONFIG_OK, CONTENT_ID_BLE_CONFIG_ERROR,
                                  "BLE passkey", rsp_len);
}

uint8_t *handle_ble_security(int value, uint8_t *rsp_len)
{
    terminal_info.config.ble_security_settings.ble_security_enabled = (value != 0);
    return save_config_and_respond(CONTENT_ID_BLE_CONFIG_OK, CONTENT_ID_BLE_CONFIG_ERROR,
                                  "BLE security", rsp_len);
}

uint8_t *handle_auto_relay_charge_off_3x(int value, uint8_t *rsp_len)
{
    terminal_info.config.auto_relay_settings.auto_relay_charge_off_3x = (value != 0);
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay 3x", rsp_len);
}

uint8_t *handle_auto_relay_charge_ble(int value, uint8_t *rsp_len)
{
    terminal_info.config.auto_relay_settings.auto_relay_charge_ble = (value != 0);
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay BLE", rsp_len);
}

uint8_t *handle_auto_relay_sim_remove(int value, uint8_t *rsp_len)
{
    terminal_info.config.auto_relay_settings.auto_relay_sim_remove = (value != 0);
    return save_config_and_respond(CONTENT_ID_AUTO_RELAY_CONFIG_OK, CONTENT_ID_AUTO_RELAY_CONFIG_ERROR,
                                  "Auto relay SIM", rsp_len);
}

uint8_t *handle_add_debug_data(int value, uint8_t *rsp_len)
{
    terminal_info.config.debug_data_enabled = (value != 0);
    return save_config_and_respond(CONTENT_ID_CONFIG_OK, CONTENT_ID_CONFIG_ERROR,
                                  "En/dis debug bytes", rsp_len);
}

uint8_t *handle_gatt_smp_en_dis(int value, uint8_t *rsp_len)
{
    const bool enable = (value == 1);
    int ret;

    if ((value != 0) && (value != 1)) {
        LOG_ERR("Invalid value %d", value);
        return save_config_and_respond(CONTENT_ID_CONFIG_ERROR,
                                       CONTENT_ID_CONFIG_ERROR,
                                       "Invalid SMP enable/disable",
                                       rsp_len);
    }

    ret = enable ? smp_bt_register() : smp_bt_unregister();

    if (ret == 0) {
        terminal_info.runtime.ble_settings.enable_dfu = enable ? true : false;
        LOG_DBG("SMP service %s successfully", enable ? "registered" : "unregistered");
    } else {
        LOG_DBG("SMP service %s failed (err %d)",
                enable ? "register" : "unregister", ret);
    }

    return save_config_and_respond((ret == 0) ? CONTENT_ID_CONFIG_OK : CONTENT_ID_CONFIG_ERROR,
                                   CONTENT_ID_CONFIG_ERROR,
                                   enable ? "Enable GATT SMP" : "Disable GATT SMP",
                                   rsp_len);
}

int cmd_config_init(void)
{
    return 0;
}
