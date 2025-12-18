#include "communication/ble_manager.h"
#include "hardware/led_manager.h"
#include "command/cmd_mac.h"
#include "core/peripheral_info.h"
#include "core/terminal_info.h"
#include "management/event_notify_manager.h"
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/settings/settings.h>
#include <string.h>
#include <stdio.h>

#include <zephyr/mgmt/mcumgr/transport/smp_bt.h>

LOG_MODULE_REGISTER(ble_manager, LOG_LEVEL_INF);

// Static variables - now using global terminal_info configuration
static struct bt_conn *default_conn = NULL;
static ble_state_t current_state = BLE_STATE_DISCONNECTED;
static char device_name_buffer[32] = {0};
static bool ble_initialized = false;


// MTU exchange parameters
static struct bt_gatt_exchange_params mtu_params;

// Forward declarations
static void mtu_exchange_func(struct bt_conn *conn, uint8_t err, struct bt_gatt_exchange_params *params);
static void connected(struct bt_conn *conn, uint8_t err);
static void disconnected(struct bt_conn *conn, uint8_t reason);
static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err);
static void auth_passkey_display(struct bt_conn *conn, unsigned int passkey);
static void auth_cancel(struct bt_conn *conn);
static void generate_dynamic_device_name(char *name_buffer, size_t buffer_size, const char *base_name);

// Connection callbacks
static struct bt_conn_cb conn_callbacks = {
    .connected = connected,
    .disconnected = disconnected,
    .security_changed = security_changed,
};

// Authentication callbacks
static struct bt_conn_auth_cb auth_cb = {
    .passkey_display = auth_passkey_display,
    .cancel = auth_cancel,
};

static void mtu_exchange_func(struct bt_conn *conn, uint8_t err, struct bt_gatt_exchange_params *params)
{
    if (!err) {
        uint16_t negotiated = bt_gatt_get_mtu(conn);
        LOG_INF("BLE: MTU OK (%d)", negotiated);
    } else {
        LOG_WRN("BLE: MTU FAIL (%u)", err);
    }
}

static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        LOG_ERR("BLE: CONN FAIL (%u)", err);
        current_state = BLE_STATE_DISCONNECTED;
        // BLE manager is now self-contained - no external callbacks needed
        return;
    }

    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("BLE: CONNECTED");

    // Check if BLE security is enabled
    if (!terminal_info.config.ble_security_settings.ble_security_enabled) {
        // Security is disabled - allow all connections without authentication
        current_state = BLE_STATE_AUTHENTICATED;
    } else {
        // Security is enabled - check whitelist
        bool is_whitelisted = ble_manager_is_whitelisted(bt_conn_get_dst(conn));
        
        if (is_whitelisted) {
            // For whitelisted devices, don't call bt_conn_set_security at all
            // This prevents any security negotiation and allows immediate GATT access
            current_state = BLE_STATE_AUTHENTICATED;
        } else {
            // For non-whitelisted devices, set L2 security (authentication required)
            int rc = bt_conn_set_security(conn, BT_SECURITY_L2);
            if (rc) {
                LOG_ERR("BLE: SEC L2 FAIL (%d)", rc);
            } else {
                LOG_INF("BLE: SEC L2 OK");
            }
            current_state = BLE_STATE_CONNECTED;
        }
    }

    // Request MTU exchange
    mtu_params.func = mtu_exchange_func;
    int rc = bt_gatt_exchange_mtu(conn, &mtu_params);
    if (rc) {
        LOG_ERR("BLE: MTU REQ FAIL (%d)", rc);
    }

    default_conn = bt_conn_ref(conn);
    
    // Update peripheral info for auto relay manager
    extern peripheral_info_t peripheral_info;
    
    // Check if BLE security is enabled (controls both auth and whitelisting)
    if (!terminal_info.config.ble_security_settings.ble_security_enabled) {
        peripheral_info.ble_connected = 1;
        event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
        // Update Blue LED (ON when BLE is connected)
        led_update_blue(true);
    } else {
        // Security is enabled - check if whitelisted
        bool is_whitelisted = ble_manager_is_whitelisted(bt_conn_get_dst(conn));
        
        if (is_whitelisted) {
            peripheral_info.ble_connected = 1;
            event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
            // Update Blue LED (ON when BLE is connected)
            led_update_blue(true);
        } else {
            // Don't enable GATT operations yet - wait for authentication
            // peripheral_info.ble_connected will be set in security_changed
        }
    }
    
    // BLE manager is now self-contained - no external callbacks needed
}

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("BLE: DISCONNECTED (%s, 0x%02x)", addr, reason);

    if (default_conn) {
        bt_conn_unref(default_conn);
        default_conn = NULL;
    }

    current_state = BLE_STATE_DISCONNECTED;
    
    // Update peripheral info for auto relay manager
    extern peripheral_info_t peripheral_info;
    peripheral_info.ble_connected = 0;
    event_notify_manager_process_event(EVENT_TYPE_BLE_DISCONNECTED, NULL);
    
    // Update Blue LED (OFF when BLE is disconnected)
    led_update_blue(false);
    
    // BLE manager is now self-contained - no external callbacks needed
}

static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    
    // Check if this is a whitelisted device first
    bool is_whitelisted = ble_manager_is_whitelisted(bt_conn_get_dst(conn));
    
    if (err) {
        LOG_ERR("BLE: SEC FAIL (%s, %u, %u)", addr, level, err);
        
        if (is_whitelisted) {
            LOG_INF("*** WHITELISTED DEVICE - enabling GATT operations despite security error ***");
            current_state = BLE_STATE_AUTHENTICATED;
        } else {
            current_state = BLE_STATE_CONNECTED;
        }
    } else {
        LOG_INF("BLE: SEC CHG (%s, %u)", addr, level);
        
        if (level >= BT_SECURITY_L3) {
            LOG_INF("BLE: AUTH OK");
            current_state = BLE_STATE_AUTHENTICATED;
        } else if (is_whitelisted && level >= BT_SECURITY_L1) {
            LOG_INF("BLE: WHITELIST OK");
            current_state = BLE_STATE_AUTHENTICATED;
        } else {
            LOG_WRN("BLE: SEC INSUFF (%u)", level);
            current_state = BLE_STATE_CONNECTED;
        }
    }
    
    // Update peripheral info based on authentication result
    extern peripheral_info_t peripheral_info;
    
    // If security is disabled, this callback shouldn't be called, but handle it gracefully
    if (!terminal_info.config.ble_security_settings.ble_security_enabled) {
        LOG_INF("BLE: SEC DISABLED");
        peripheral_info.ble_connected = 1;
        event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
    } else {
        // Check if this is a whitelisted device
        bool is_whitelisted = ble_manager_is_whitelisted(bt_conn_get_dst(conn));
        LOG_INF("BLE: SEC CB (%s)", is_whitelisted ? "YES" : "NO");
        
        if (err == 0) {
            // Authentication successful
            if (level >= BT_SECURITY_L3) {
                LOG_INF("BLE: AUTH OK");
                peripheral_info.ble_connected = 1;
                event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
                // Update Blue LED (ON when BLE is connected)
                led_update_blue(true);
            } else if (is_whitelisted && level >= BT_SECURITY_L1) {
                LOG_INF("BLE: WHITELIST OK");
                peripheral_info.ble_connected = 1;
                event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
                LOG_INF("BLE: CONN SET (%d)", peripheral_info.ble_connected);
                // Update Blue LED (ON when BLE is connected)
                led_update_blue(true);
            } else {
                LOG_WRN("BLE: SEC INSUFF (%u)", level);
                peripheral_info.ble_connected = 0;
                event_notify_manager_process_event(EVENT_TYPE_BLE_DISCONNECTED, NULL);
                // Update Blue LED (OFF when BLE is not connected)
                led_update_blue(false);
            }
        } else {
            // Authentication failed
            if (is_whitelisted) {
                LOG_INF("BLE: WHITELIST ERR OK");
                peripheral_info.ble_connected = 1;
                event_notify_manager_process_event(EVENT_TYPE_BLE_CONNECTED, NULL);
                LOG_INF("BLE: CONN SET (%d) ERR", peripheral_info.ble_connected);
            } else {
                LOG_ERR("BLE: AUTH FAIL");
                peripheral_info.ble_connected = 0;
                event_notify_manager_process_event(EVENT_TYPE_BLE_DISCONNECTED, NULL);
            }
        }
    }
    
    // BLE manager is now self-contained - no external callbacks needed
}

static void auth_passkey_display(struct bt_conn *conn, unsigned int passkey)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    
    // Check if this is a whitelisted device
    bool is_whitelisted = ble_manager_is_whitelisted(bt_conn_get_dst(conn));
    
    if (is_whitelisted) {
        LOG_INF("BLE: WHITELIST %s", addr);
        LOG_INF("BLE: WHITELIST AUTH %s", addr);
        LOG_INF("BLE: WHITELIST NOTE");
    } else {
        LOG_INF("BLE: NON-WHITELIST %s", addr);
    }
}

static void auth_cancel(struct bt_conn *conn)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
    LOG_INF("Pairing cancelled: %s", addr);
}

// Function to get device MAC address
static int get_device_mac(uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("BLE: MAC PTR NULL");
        return -EINVAL;
    }
    
    bt_addr_le_t addrs[CONFIG_BT_ID_MAX];
    size_t count = CONFIG_BT_ID_MAX;
    
    // Get all Bluetooth identities
    bt_id_get(addrs, &count);
    LOG_DBG("bt_id_get returned: count=%zu", count);
    
    if (count == 0) {
        LOG_ERR("No Bluetooth identities found");
        return -ENODEV;
    }
    
    // Use the first identity (default)
    bt_addr_le_t *addr = &addrs[0];
    
    LOG_DBG("Got identity: %02X:%02X:%02X:%02X:%02X:%02X (type: %d)",
            addr->a.val[0], addr->a.val[1], addr->a.val[2],
            addr->a.val[3], addr->a.val[4], addr->a.val[5], addr->type);
    
    memcpy(mac_bytes, addr->a.val, 6);
    
    LOG_DBG("Device MAC address: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2],
            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
    
    return 0;
}

// Function to generate dynamic device name based on MAC address
static void generate_dynamic_device_name(char *name_buffer, size_t buffer_size, const char *base_name)
{
    uint8_t mac_bytes[6];
    int err = get_device_mac(mac_bytes);
    
    if (err == 0) {
        // Debug: Print all MAC bytes to understand the order
        LOG_INF("BLE: MAC %02X:%02X:%02X:%02X:%02X:%02X",
                mac_bytes[0], mac_bytes[1], mac_bytes[2],
                mac_bytes[3], mac_bytes[4], mac_bytes[5]);
        
        // Generate name like "weware_ag3.0_85BE" using last 4 hex digits of MAC
        // MAC bytes are stored in reverse order: BE:85:D9:8F:4:C8
        // To get 85BE (last 4 digits), use first two bytes: mac_bytes[0]=BE, mac_bytes[1]=85
        snprintf(name_buffer, buffer_size, "%s_%02X%02X", base_name, 
                mac_bytes[1], mac_bytes[0]);
        LOG_INF("BLE: NAME %s", name_buffer);
    } else {
        // Fallback to base name if MAC retrieval fails
        strncpy(name_buffer, base_name, buffer_size - 1);
        name_buffer[buffer_size - 1] = '\0';
        LOG_WRN("BLE: MAC FAIL, BASE %s", name_buffer);
    }
}

int ble_manager_init(void)
{
    if (ble_initialized) {
        LOG_WRN("BLE: ALREADY INIT");
        return -EALREADY;
    }

    // Configuration is now managed through terminal_info.runtime.ble_settings
    LOG_INF("BLE: USING GLOBAL CONFIG");
    
    // Initialize Bluetooth first
    int err = bt_enable(NULL);
    if (err) {
        LOG_ERR("BLE: BT INIT FAILED (%d: %s)", err,
                err == -EALREADY ? "ALREADY ENABLED" :
                err == -EIO ? "IO ERROR" :
                err == -ENOMEM ? "NO MEMORY" : "UNKNOWN");
        return err;
    }

    // Load settings first (this loads the Bluetooth identity)
    #if IS_ENABLED(CONFIG_SETTINGS)
    err = settings_load();
    if (err) {
        LOG_ERR("BLE: SETTINGS LOAD FAILED (%d: %s)", err,
                err == -ENOENT ? "NOT FOUND" :
                err == -EINVAL ? "INVALID" :
                err == -ENOMEM ? "NO MEMORY" : "UNKNOWN");
    }
    #endif

    // Set device MAC address to global terminal_info.macid variable
    bt_addr_le_t addrs[CONFIG_BT_ID_MAX];
    size_t count = CONFIG_BT_ID_MAX;
    bt_id_get(addrs, &count);
    if (count > 0) {
        // Use the first identity (default)
        bt_addr_le_t *addr = &addrs[0];
        memcpy(terminal_info.runtime.macid, addr->a.val, 6);
        LOG_INF("BLE: DEVICE MAC SET: %02X:%02X:%02X:%02X:%02X:%02X",
                terminal_info.runtime.macid[0],
                terminal_info.runtime.macid[1],
                terminal_info.runtime.macid[2],
                terminal_info.runtime.macid[3],
                terminal_info.runtime.macid[4],
                terminal_info.runtime.macid[5]);
    } else {
        LOG_WRN("BLE: FAILED TO GET DEVICE MAC (count=%zu)", count);
    }

    // Generate dynamic device name based on MAC address (after settings are loaded)
    generate_dynamic_device_name(device_name_buffer, sizeof(device_name_buffer), terminal_info.runtime.ble_settings.device_name);

    // Register connection callbacks
    bt_conn_cb_register(&conn_callbacks);

    // Register authentication callbacks
    #ifdef CONFIG_BT_SMP
    err = bt_conn_auth_cb_register(&auth_cb);
    if (err) {
        LOG_ERR("BLE: AUTH CALLBACKS FAILED (%d: %s)", err,
                err == -EALREADY ? "ALREADY REGISTERED" :
                err == -EINVAL ? "INVALID" : "UNKNOWN");
        return err;
    }

    err = bt_passkey_set(terminal_info.config.ble_security_settings.ble_passkey);
    if (err) {
        LOG_ERR("BLE: PASSKEY SET FAILED (%d: %s)", err,
                err == -EINVAL ? "INVALID PASSKEY" :
                err == -ENOTSUP ? "NOT SUPPORTED" : "UNKNOWN");
        return err;
    }
    #endif

    int ret = smp_bt_unregister();
    LOG_DBG("SMP Gatt service unregistered ret:%d", ret);

    ble_initialized = true;
    LOG_INF("BLE: OK");
    return 0;
}

int ble_manager_start_advertising(void)
{
    if (!ble_initialized) {
        LOG_ERR("BLE: NOT INIT");
        return -ENOTSUP;
    }

    // Advertising data: flags + device name
    struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
        BT_DATA(BT_DATA_NAME_COMPLETE, device_name_buffer, strlen(device_name_buffer)),
    };

    // Advertising parameters
    const struct bt_le_adv_param adv_param = {
        .options = BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_USE_IDENTITY,
        .interval_min = BT_GAP_ADV_FAST_INT_MIN_2,
        .interval_max = BT_GAP_ADV_FAST_INT_MAX_2,
        .peer = NULL
    };

    int err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        LOG_ERR("BLE: ADVERTISING FAILED (%d: %s)", err,
                err == -EALREADY ? "ALREADY ADVERTISING" :
                err == -EINVAL ? "INVALID PARAMS" :
                err == -ENOMEM ? "NO MEMORY" : "UNKNOWN");
        return err;
    }
    LOG_INF("BLE: ADV '%s'", device_name_buffer);
    return 0;
}

int ble_manager_stop_advertising(void)
{
    if (!ble_initialized) {
        LOG_ERR("BLE: NOT INIT");
        return -ENOTSUP;
    }

    int err = bt_le_adv_stop();
    if (err) {
        LOG_ERR("Stop advertising failed (err %d)", err);
        return err;
    }
    LOG_INF("BLE: ADV STOP");
    return 0;
}

ble_state_t ble_manager_get_state(void)
{
    return current_state;
}

bool ble_manager_is_authenticated(void)
{
    return (current_state == BLE_STATE_AUTHENTICATED);
}

struct bt_conn* ble_manager_get_connection(void)
{
    return default_conn;
}

bool ble_manager_is_whitelisted(const bt_addr_le_t *addr)
{
    if (!addr) {
        return false;
    }
    return is_mac_whitelisted(addr);
}

int ble_manager_set_device_name(const char *name)
{
    if (!name) {
        LOG_ERR("BLE: NAME NULL");
        return -EINVAL;
    }

    if (strlen(name) >= sizeof(device_name_buffer)) {
        LOG_ERR("BLE: NAME TOO LONG");
        return -EINVAL;
    }

    strncpy(device_name_buffer, name, sizeof(device_name_buffer) - 1);
    device_name_buffer[sizeof(device_name_buffer) - 1] = '\0';

    LOG_INF("Device name updated to: %s", device_name_buffer);
    return 0;
}

const char* ble_manager_get_device_name(void)
{
    return device_name_buffer;
}

int ble_manager_exchange_mtu(struct bt_conn *conn)
{
    if (!conn) {
        LOG_ERR("Connection is NULL");
        return -EINVAL;
    }

    mtu_params.func = mtu_exchange_func;
    int err = bt_gatt_exchange_mtu(conn, &mtu_params);
    if (err) {
        LOG_ERR("MTU exchange request failed: %d", err);
        return err;
    }
    return 0;
}

uint16_t ble_manager_get_mtu(struct bt_conn *conn)
{
    if (!conn) {
        return 0;
    }
    return bt_gatt_get_mtu(conn);
}

