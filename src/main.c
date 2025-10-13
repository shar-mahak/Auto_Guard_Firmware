#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/settings/settings.h>
#include <dk_buttons_and_leds.h>
#include <zephyr/bluetooth/gatt.h>
#include <string.h>
#include <stdio.h>

#include "command/cmd_siron.h"
#include "command/cmd_mac.h"
#include "command/cmd_relay.h"
#include "gatt_svc.h"
#include "storage.h"
#include "terminal_info.h"
#include "mode_manager.h"
#include "adc.h"
#include "pwm.h"
#include "auto_relay_manager.h"
#include "peripheral_info.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

// === CONFIG ===
static char device_name[32];
#define DEVICE_NAME_LEN         (strlen(device_name))

#define RUN_STATUS_LED          DK_LED1
#define CON_STATUS_LED          DK_LED2
#define RUN_LED_BLINK_INTERVAL  2000

#define STACKSIZE               1024
#define PRIORITY                7

// === BLE ===
static struct bt_conn *default_conn;

// Advertising parameters
static const struct bt_le_adv_param *adv_param = BT_LE_ADV_PARAM(
    BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_USE_IDENTITY,
    BT_GAP_ADV_FAST_INT_MIN_2,
    BT_GAP_ADV_FAST_INT_MAX_2,
    NULL
);

// Advertising data: flags + device name
static struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
    BT_DATA(BT_DATA_NAME_COMPLETE, device_name, 0),
};

// === BLE MTU Exchange ===
static struct bt_gatt_exchange_params mtu_params;

static void mtu_exchange_func(struct bt_conn *conn, uint8_t err, struct bt_gatt_exchange_params *params) {
    if (!err) {
        uint16_t negotiated = bt_gatt_get_mtu(conn);
        LOG_INF("MTU exchange success, new MTU = %d", negotiated);
    } else {
        LOG_WRN("MTU exchange failed (err %u)", err);
    }
}

static void connected(struct bt_conn *conn, uint8_t err) {
    if (err) {
        LOG_ERR("Connection failed (err %u)", err);
        return;
    }

    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("Connected, requesting security and MTU exchange...");

    // Check if this is a whitelisted device
    bool is_whitelisted = is_mac_whitelisted(bt_conn_get_dst(conn));
    
    if (is_whitelisted) {
        LOG_INF("*** WHITELISTED DEVICE - bypassing authentication ***");
        // For whitelisted devices, only set L1 security (no authentication required)
        int rc = bt_conn_set_security(conn, BT_SECURITY_L1);
        if (rc) {
            LOG_ERR("Failed to set security level L1 for whitelisted device: %d", rc);
        } else {
            LOG_INF("Security level L1 set successfully for whitelisted device");
        }
        
        // Immediately enable GATT operations for whitelisted devices
        LOG_INF("*** WHITELISTED DEVICE - immediately enabling GATT operations ***");
        peripheral_info.ble_connected = 1;
        auto_relay_notify_ble_status(true);
        LOG_INF("*** GATT operations enabled - peripheral_info.ble_connected = %d ***", peripheral_info.ble_connected);
    } else {
        LOG_INF("*** NON-WHITELISTED DEVICE - requiring authentication ***");
        // For non-whitelisted devices, set L2 security (authentication required)
        int rc = bt_conn_set_security(conn, BT_SECURITY_L2);
        if (rc) {
            LOG_ERR("Failed to set security level L2: %d", rc);
        } else {
            LOG_INF("Security level L2 set successfully - authentication required");
        }
    }

    mtu_params.func = mtu_exchange_func;
    int rc = bt_gatt_exchange_mtu(conn, &mtu_params);
    if (rc) {
        LOG_ERR("MTU exchange request failed: %d", rc);
    }

    default_conn = bt_conn_ref(conn);
    
    // Only set ble_connected to 0 for non-whitelisted devices
    if (!is_whitelisted) {
        peripheral_info.ble_connected = 0;
        auto_relay_notify_ble_status(false);
    }
    
    dk_set_led_on(CON_STATUS_LED);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("Disconnected: %s (reason 0x%02x)", addr, reason);

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    peripheral_info.ble_connected = 0;
    auto_relay_notify_ble_status(false);
    dk_set_led_off(CON_STATUS_LED);
}

static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    
    // Check if this is a whitelisted device first
    bool is_whitelisted = is_mac_whitelisted(bt_conn_get_dst(conn));
    
    if (err) {
        LOG_ERR("Security failed: %s level %u err %u", addr, level, err);
        
        if (is_whitelisted) {
            LOG_INF("*** WHITELISTED DEVICE - enabling GATT operations despite security error ***");
            peripheral_info.ble_connected = 1;
            auto_relay_notify_ble_status(true);
            LOG_INF("*** GATT operations enabled in security_changed - peripheral_info.ble_connected = %d ***", peripheral_info.ble_connected);
        } else {
            peripheral_info.ble_connected = 0;
            auto_relay_notify_ble_status(false);
        }
        return;
    }
    
    LOG_INF("Security changed: %s level %u", addr, level);
    
    if (level >= BT_SECURITY_L3) {
        LOG_INF("Authentication successful - enabling GATT operations");
        peripheral_info.ble_connected = 1;
        auto_relay_notify_ble_status(true);
    } else if (is_whitelisted && level >= BT_SECURITY_L1) {
        LOG_INF("Whitelisted device with L1 security - enabling GATT operations");
        peripheral_info.ble_connected = 1;
        auto_relay_notify_ble_status(true);
    } else {
        LOG_WRN("Insufficient security level %u - GATT operations disabled", level);
        peripheral_info.ble_connected = 0;
        auto_relay_notify_ble_status(false);
    }
}

static struct bt_conn_cb conn_callbacks = {
    .connected = connected,
    .disconnected = disconnected,
    .security_changed = security_changed,
};

// === BLUETOOTH AUTHENTICATION CALLBACKS ===
static void auth_passkey_display(struct bt_conn *conn, unsigned int passkey)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    
    // Check if this is a whitelisted device
    bool is_whitelisted = is_mac_whitelisted(bt_conn_get_dst(conn));
    
    if (is_whitelisted) {
        LOG_INF("*** WHITELISTED DEVICE: %s - authentication should be bypassed ***", addr);
        LOG_INF("Whitelisted device %s attempting authentication with passkey: %06u", addr, passkey);
        LOG_INF("Note: Whitelisted devices should connect without authentication");
    } else {
        LOG_INF("Non-whitelisted device %s connecting with passkey: %06u", addr, passkey);
    }
}

static void auth_cancel(struct bt_conn *conn)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("Pairing cancelled: %s", addr);
}

static struct bt_conn_auth_cb auth_cb = {
    .passkey_display = auth_passkey_display,
    .cancel = auth_cancel,
};

// Define the global terminal_info struct instance
extern terminal_info_t terminal_info;

// === Dynamic Device Name Functions ===
static void create_dynamic_device_name(void)
{
    bt_addr_le_t addr;
    size_t count = 1;
    
    bt_id_get(&addr, &count);
    if (count == 0) {
        LOG_ERR("Failed to get device MAC address, using default name");
        strcpy(device_name, "weye_ag3.0_0000");
    } else {
        LOG_INF("Device MAC address: %02x:%02x:%02x:%02x:%02x:%02x", 
                addr.a.val[5], addr.a.val[4], addr.a.val[3],
                addr.a.val[2], addr.a.val[1], addr.a.val[0]);
        
        int name_len = snprintf(device_name, sizeof(device_name), "weye_ag3.0_%02x%02x", 
                               addr.a.val[1], addr.a.val[0]);
        
        if (name_len <= 0 || name_len >= sizeof(device_name)) {
            LOG_ERR("Failed to create device name, using default");
            strcpy(device_name, "weye_ag3.0_0000");
        }
    }
    
    // Update the advertising data with the device name
    if (ARRAY_SIZE(ad) > 1) {
        ad[1].data_len = strlen(device_name);
        ad[1].data = (const uint8_t *)device_name;
    }
    
    LOG_INF("Device name set: %s (length: %d)", device_name, strlen(device_name));
}

// === Main ===
int main(void)
{
    int err;
    int blink_state = 0;

    LOG_INF("Starting WeWare AG v2.0 Application");

    // Initialize storage first
    err = storage_init();
    if (err) {
        LOG_ERR("Storage initialization failed: %d", err);
    }

    // Load settings from flash
    err = storage_load_terminal_info(&terminal_info);
    if (err == -ENOENT) {
        // Settings not found (first boot), initialize with defaults
        LOG_WRN("Settings not found. Initializing with default values.");
        memset(&terminal_info, 0, sizeof(terminal_info_t));
        terminal_info.mode = (uint8_t)MODE_AUTOMATIC;
        terminal_info.relay_status = 0;
        terminal_info.siron_status = 0;
        terminal_info.boost_out_voltage = 0;
        terminal_info.power_in_voltage = 0;
        terminal_info.ign_in_voltage = 0;
        terminal_info.ign_out_voltage = 0;
        terminal_info.ignition_status = 0;
        terminal_info.rssi_val = 0;
        terminal_info.save_counter = 0;
        
        err = storage_save_terminal_info(&terminal_info);
        if (err) {
            LOG_ERR("Failed to save default settings: %d", err);
        } else {
            LOG_INF("Default settings saved successfully");
        }
    } else if (err) {
        LOG_ERR("Failed to load terminal info: %d", err);
    } else {
        LOG_INF("Terminal info loaded successfully from storage");
        
        // Check if whitelisted MAC is set
        bool mac_is_set = (terminal_info.whitelisted_mac[0] != 0 || 
                          terminal_info.whitelisted_mac[1] != 0 || 
                          terminal_info.whitelisted_mac[2] != 0 || 
                          terminal_info.whitelisted_mac[3] != 0 || 
                          terminal_info.whitelisted_mac[4] != 0 || 
                          terminal_info.whitelisted_mac[5] != 0);
        
        if (mac_is_set) {
            LOG_INF("Whitelisted MAC loaded: %02X:%02X:%02X:%02X:%02X:%02X",
                    terminal_info.whitelisted_mac[0], terminal_info.whitelisted_mac[1], 
                    terminal_info.whitelisted_mac[2], terminal_info.whitelisted_mac[3], 
                    terminal_info.whitelisted_mac[4], terminal_info.whitelisted_mac[5]);
        } else {
            LOG_INF("No whitelisted MAC set - use SETMAC command to whitelist a device");
        }
    }

    // Initialize mode manager
    err = mode_manager_init();
    if (err) {
        LOG_ERR("Mode manager initialization failed: %d", err);
    }
    
    // Initialize automatic relay manager
    err = auto_relay_manager_init();
    if (err) {
        LOG_ERR("Auto relay manager initialization failed: %d", err);
    }
    
    // Restore relay state from storage
    if (terminal_info.relay_status == 1) {
        LOG_INF("Restoring relay state to ON from storage");
    } else {
        LOG_INF("Relay state is OFF (from storage)");
    }

    // Initialize ADC
    err = adc_init();
    if(err) {
        LOG_ERR("Error initializing ADC");
        return err;
    }

    err = pwm_init();
    if (err) {
        LOG_ERR("PWM initialization failed: %d", err);
    }

    err = dk_leds_init();
    if (err) {
        LOG_ERR("LED init failed (err %d)", err);
        return err;
    }

    err = bt_enable(NULL);
    if (err) {
        LOG_ERR("Bluetooth init failed (err %d)", err);
        return err;
    }
    LOG_INF("Bluetooth enabled");

    #if IS_ENABLED(CONFIG_SETTINGS)
    err = settings_load();
    if (err) {
        LOG_ERR("Settings load failed: %d", err);
    } else {
        LOG_INF("Settings loaded successfully");
    }
    #endif

    // Register connection callbacks
    bt_conn_cb_register(&conn_callbacks);

    // Register authentication callbacks
    #ifdef CONFIG_BT_SMP
    err = bt_conn_auth_cb_register(&auth_cb);
    if (err) {
        LOG_ERR("Failed to register auth callbacks (err %d)", err);
        return err;
    }
    LOG_INF("Authentication callbacks registered");

    err = bt_passkey_set(876563);
    if (err) {
        LOG_ERR("Failed to set static passkey (err %d)", err);
        return err;
    }
    LOG_INF("Static passkey set to: 123456");
    #endif

    err = gatt_svc_init();
    if (err) {
        LOG_ERR("GATT service init failed (err %d)", err);
        return err;
    }

    // Create device name before advertising
    create_dynamic_device_name();

    err = bt_le_adv_start(adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        LOG_ERR("Advertising failed (err %d)", err);
        return err;
    }
    LOG_INF("Advertising as '%s'", device_name);

    // Initialize command handlers
    cmd_siron_init();
    
    err = cmd_relay_init();
    if (err) {
        LOG_ERR("Relay initialization failed: %d", err);
    }
    
    err = cmd_mac_init();
    if (err) {
        LOG_ERR("MAC command handler initialization failed: %d", err);
    }

    // Main loop: Blink LED, read ADC channels, process automatic relay logic
    while (1) {
        dk_set_led(RUN_STATUS_LED, blink_state);
        blink_state = !blink_state;

        // Read ADC channels and update terminal info
        int boost_voltage = read_from_channel(ADC_BOOST_OUT);
        int ign_in_voltage = read_from_channel(ADC_IGN_IN);
        int ign_out_voltage = read_from_channel(ADC_IGN_OUT);
        int pwr_in_voltage = read_from_channel(ADC_PWR_IN);

        if (boost_voltage >= 0) {
            terminal_info.boost_out_voltage = (uint16_t)boost_voltage;
        }
        if (ign_in_voltage >= 0) {
            terminal_info.ign_in_voltage = (uint16_t)ign_in_voltage;
        }
        if (ign_out_voltage >= 0) {
            terminal_info.ign_out_voltage = (uint16_t)ign_out_voltage;
        }
        if (pwr_in_voltage >= 0) {
            terminal_info.power_in_voltage = (uint16_t)pwr_in_voltage;
        }

        // Log ADC readings periodically (every 10th iteration)
        static int log_counter = 0;
        if (++log_counter >= 10) {
            log_counter = 0;
            LOG_INF("ADC Readings - Boost: %d mV, IGN_IN: %d mV, IGN_OUT: %d mV, PWR_IN: %d mV",
                terminal_info.boost_out_voltage,
                terminal_info.ign_in_voltage,
                terminal_info.ign_out_voltage,
                terminal_info.power_in_voltage);
        }

        // Process automatic relay logic
        auto_relay_process();
        auto_relay_check_sim_status();

        k_sleep(K_MSEC(RUN_LED_BLINK_INTERVAL));
    }

    return 0;
}