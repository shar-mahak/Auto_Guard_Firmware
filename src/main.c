#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/settings/settings.h>
#include <dk_buttons_and_leds.h>
#include <zephyr/bluetooth/gatt.h>
#include <string.h> // For memset

#include "command/cmd_siron.h"
#include "command/cmd_imei.h"
#include "command/cmd_relay.h"
#include "command/cmd_siron.h"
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
#define DEVICE_NAME             CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN         (sizeof(DEVICE_NAME) - 1)

#define RUN_STATUS_LED          DK_LED1
#define CON_STATUS_LED          DK_LED2
#define RUN_LED_BLINK_INTERVAL  2000  // Increased for power saving

#define STACKSIZE               1024
#define PRIORITY                7

// === BLE ===
static struct bt_conn *default_conn;

// Advertising parameters (fast advertising, connectable)
static const struct bt_le_adv_param *adv_param = BT_LE_ADV_PARAM(
    BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_USE_IDENTITY,
    BT_GAP_ADV_FAST_INT_MIN_2,
    BT_GAP_ADV_FAST_INT_MAX_2,
    NULL
);

// Advertising data: flags + device name
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
    BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),
};

// Scan response data: custom UUID
static const struct bt_data sd[] = {
    BT_DATA_BYTES(BT_DATA_UUID128_ALL,
        0x10, 0xA1, 0x58, 0x4D, 0x67, 0x19, 0x1E, 0xB1,
        0xF8, 0x42, 0x22, 0x13, 0x11, 0xD0, 0x15, 0x23), // UUID = 2315D011-1322-42F8-B1E1-19674D58A110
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

    LOG_INF("Connected, requesting MTU exchange...");

    mtu_params.func = mtu_exchange_func;

    int rc = bt_gatt_exchange_mtu(conn, &mtu_params);
    if (rc) {
        LOG_ERR("MTU exchange request failed: %d", rc);
    }

    // Save connection reference for further use (e.g., notifications)
    default_conn = bt_conn_ref(conn);

    // Update BLE connection status
    peripheral_info.ble_connected = 1;
    auto_relay_notify_ble_status(true);

    // Turn on connection status LED
    dk_set_led_on(CON_STATUS_LED);
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    LOG_INF("Disconnected (reason %u)", reason);

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    // Update BLE connection status
    peripheral_info.ble_connected = 0;
    auto_relay_notify_ble_status(false);

    dk_set_led_off(CON_STATUS_LED);
}

static struct bt_conn_cb conn_callbacks = {
    .connected = connected,
    .disconnected = disconnected,
};

// Define the global terminal_info struct instance
extern terminal_info_t terminal_info;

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
        // Settings not found (first boot), so initialize with defaults.
        LOG_WRN("Settings not found. Initializing with default values.");
        
        // Initialize all fields with default values
        memset(&terminal_info, 0, sizeof(terminal_info_t));
        terminal_info.mode = (uint8_t)MODE_AUTOMATIC;
        terminal_info.relay_status = 0; // OFF
        terminal_info.siron_status = 0; // OFF
        terminal_info.boost_out_voltage = 0; // Not connected
        terminal_info.power_in_voltage = 0; // Not connected
        terminal_info.ign_in_voltage = 0; // Not connected
        terminal_info.ign_out_voltage = 0; // Not connected
        terminal_info.ignition_status = 0; // OFF
        terminal_info.rssi_val = 0; // No signal
        
        // Set default MAC ID (you may want to use device's actual MAC)
        // terminal_info.macid[0-5] = {0}; // Already zeroed by memset
        
        // Set default IMEI (you may want to use device's actual IMEI)
        // terminal_info.whitelisted_imei[0-7] = {0}; // Already zeroed by memset

        // Save the new default settings for the next boot.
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
    }

    // Now that settings are loaded, initialize the mode manager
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
        // Note: The actual GPIO control will be handled by the relay module
        // This just ensures the state is consistent
    } else {
        LOG_INF("Relay state is OFF (from storage)");
    }

    // Initialize ADC for reading into terminal info
    err = adc_init();
    if(err) {
        LOG_ERR("Error initializing ADC");
        return err;
    }

    err = pwm_init();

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
    settings_load();
#endif

    bt_conn_cb_register(&conn_callbacks);

    err = gatt_svc_init();
    if (err) {
        LOG_ERR("GATT service init failed (err %d)", err);
        return err;
    }

    err = bt_le_adv_start(adv_param, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        LOG_ERR("Advertising failed (err %d)", err);
        return err;
    }
    LOG_INF("Advertising as '%s'", DEVICE_NAME);

    cmd_siron_init(); // Initialize siren GPIO
    
    // Initialize relay GPIO and restore state
    err = cmd_relay_init();
    if (err) {
        LOG_ERR("Relay initialization failed: %d", err);
    }
    
    // Initialize IMEI command handler
    err = cmd_imei_init();
    if (err) {
        LOG_ERR("IMEI command handler initialization failed: %d", err);
    }

    // Initialize ADC
    err = adc_init();
    if (err) {
        LOG_ERR("ADC initialization failed: %d", err);
    } else {
        LOG_INF("ADC initialized successfully");
    }

    // Main loop: Blink LED, read ADC channels, avoid busy looping with power management
    while (1) {
        dk_set_led(RUN_STATUS_LED, blink_state);
        blink_state = !blink_state;

        // Read each ADC channel individually and update terminal info
        int boost_voltage = read_from_channel(ADC_BOOST_OUT);
        int ign_in_voltage = read_from_channel(ADC_IGN_IN);
        int ign_out_voltage = read_from_channel(ADC_IGN_OUT);
        int pwr_in_voltage = read_from_channel(ADC_PWR_IN);

        // Update terminal info with valid readings only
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

        // Log ADC readings periodically (every 10th iteration to reduce log spam)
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
        
        // Check for SIM status changes
        auto_relay_check_sim_status();

        // Use longer sleep interval for power saving
        k_sleep(K_MSEC(RUN_LED_BLINK_INTERVAL));
        
        // System will automatically enter low power mode during sleep
        // due to CONFIG_TICKLESS_KERNEL=y and CONFIG_PM_DEVICE=y
    }

    return 0;
}
