#include <zephyr/logging/log.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/kernel.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>

#include "command/cmd_system.h"
#include "core/terminal_info.h"
#include "core/device_manager.h"
#include "core/peripheral_info.h"
#include "core/version_api.h"
#include "management/storage.h"
#include "management/relay_manager.h"
#include "management/siren_manager.h"
#include "communication/ble_manager.h"
#include "utils/content_data.h"
#include "utils/utils.h"
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>

LOG_MODULE_REGISTER(cmd_system, LOG_LEVEL_INF);

extern terminal_info_t terminal_info;
extern peripheral_info_t peripheral_info;

/**
 * @brief Handle FACTORYRESET command
 */
uint8_t *handle_factory_reset(int value, uint8_t *rsp_len)
{
    LOG_INF("SYS: Processing FACTORYRESET command");

    if (!rsp_len) {
        LOG_ERR("SYS: NULL rsp_len");
        return NULL;
    }

    // Turn off relay and siren before reset
    relay_turn_off();
    siren_manager_turn_off();

    // Save device MAC address before factory reset (should not be cleared)
    uint8_t saved_macid[6];
    memcpy(saved_macid, terminal_info.runtime.macid, sizeof(saved_macid));

    // Erase all storage
    storage_result_t result = storage_erase_all();
    if (result != STORAGE_SUCCESS) {
        LOG_ERR("SYS: Factory reset failed: %d", result);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_CONFIG_ERROR, rsp_len);
    }

    // Restore default configuration to terminal_info (storage)
    device_config_storage_t default_config = DEVICE_CONFIG_STORAGE_DEFAULT;
    memcpy(&terminal_info.config, &default_config, sizeof(device_config_storage_t));

    // Restore default runtime configuration to terminal_info
    device_config_runtime_t default_runtime = DEVICE_CONFIG_RUNTIME_DEFAULT;
    memcpy(&terminal_info.runtime, &default_runtime, sizeof(device_config_runtime_t));

    // Restore device MAC address (hardware MAC should not be cleared)
    memcpy(terminal_info.runtime.macid, saved_macid, sizeof(saved_macid));
    LOG_INF("SYS: Preserved device MAC address during factory reset");

    // Reset peripheral_info to defaults
    peripheral_info_t default_peripheral = PERIPHERAL_INFO_DEFAULT;
    memcpy(&peripheral_info, &default_peripheral, sizeof(peripheral_info_t));

    // Save default configuration to storage
    int err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_ERR("SYS: Failed to save defaults after factory reset");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_CONFIG_ERROR, rsp_len);
    }

    // Update BLE passkey in the BLE stack to match new default configuration
    // Also disconnect any existing connections so they reconnect with new security settings
    #ifdef CONFIG_BT_SMP
    err = bt_passkey_set(terminal_info.config.ble_security_settings.ble_passkey);
    if (err) {
        LOG_WRN("SYS: Failed to update BLE passkey after factory reset (%d)", err);
        // Non-fatal error - continue with factory reset
    } else {
        LOG_INF("SYS: Updated BLE passkey to default (%u)", terminal_info.config.ble_security_settings.ble_passkey);
    }
    
    // Disconnect any existing BLE connections so they reconnect with new (default) security settings
    // This ensures that if security was previously enabled, connections will reconnect without auth requirement
    struct bt_conn *conn = ble_manager_get_connection();
    if (conn) {
        LOG_INF("SYS: Disconnecting existing BLE connection to apply new security settings");
        bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
    }
    #endif

    LOG_INF("SYS: Factory reset completed successfully");
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_FACTORY_RESET_OK, rsp_len);
}

/**
 * @brief Handle GETINFO command - returns formatted device status
 */
uint8_t *handle_get_info(int value, uint8_t *rsp_len)
{
    LOG_DBG("SYS: Processing GETINFO command");

    if (!rsp_len) {
        LOG_ERR("SYS: NULL rsp_len");
        return NULL;
    }

    // Use a static buffer for the status string
    static char status_buffer[CONTENT_R_LEN];
    memset(status_buffer, 0, sizeof(status_buffer));

    // Format device status information (very compact format to fit in 24 bytes)
    // Format: "M<mode>R<relay>S<siren>I<ign>P<voltage>SP<speed>U<uptime>V<version>"
    // Uses minimal format: single char prefix + value, no separators except between fields
    // Example: "M1R0S0I0P1234SP0U12345V30" (~23 bytes)
    
    uint8_t mode_val = terminal_info.config.mode_settings.mode;  // 0=MAN, 1=AUTO, 2=SVC
    uint8_t relay_status = terminal_info.config.relay_settings.relay_status ? 1 : 0;
    uint8_t siren_status = terminal_info.runtime.siren_settings.siren_status ? 1 : 0;
    uint8_t ignition_status = terminal_info.runtime.ignition_status ? 1 : 0;
    
    // Truncate large values to fit in 24 bytes:
    // - Voltage: 2 digits (0-99 = 0-0.099V) - scaled representation
    // - Speed: 2 digits (0-99) - scaled representation  
    // - Uptime: 4 digits (0-9999 ms = 0-9.999s) - scaled representation
    uint16_t voltage = (terminal_info.runtime.power_in_voltage / 100) % 100;  // Scale to 2 digits (divide by 100)
    uint8_t speed = peripheral_info.speed % 100;  // Limit to 2 digits
    uint32_t uptime = (device_manager_get_uptime_ms() / 100) % 10000;  // Scale to 4 digits (divide by 100, convert ms to 0.1s)

    // Use very compact format with minimal separators
    // Format: "M<mode>R<relay>S<siren>I<ign>P<voltage>SP<speed>U<uptime>V<version>"
    // Version: decimal number (e.g., 3.0.0 → 300) as 2-byte value
    uint16_t fw_ver_decimal = firmware_version_get_decimal();
    int len = snprintf(status_buffer, sizeof(status_buffer),
                       "M%uR%uS%uI%uP%uSP%uU%uV%u",
                       mode_val,
                       relay_status,
                       siren_status,
                       ignition_status,
                       voltage,
                       speed,
                       (unsigned int)uptime,
                       fw_ver_decimal);

    if (len < 0 || len >= (int)sizeof(status_buffer)) {
        LOG_ERR("SYS: Status string too long");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_CONFIG_ERROR, rsp_len);
    }

    *rsp_len = len;
    return (uint8_t *)status_buffer;
}

/**
 * @brief Handle RESET command
 */
uint8_t *handle_reset(int value, uint8_t *rsp_len)
{
    LOG_INF("SYS: Processing RESET command - rebooting system");

    if (!rsp_len) {
        LOG_ERR("SYS: NULL rsp_len");
        return NULL;
    }

    // Use content string for consistency
    *rsp_len = CONTENT_R_LEN;
    uint8_t *response = (uint8_t *)get_content_bytes(CONTENT_ID_RESET_OK, rsp_len);
    
    // Give a small delay to allow response to be sent before reboot
    k_msleep(100);

    // Reboot the system
    LOG_INF("SYS: Rebooting now...");
    sys_reboot(SYS_REBOOT_COLD);

    // This should never be reached, but return response buffer just in case
    return response;
}

