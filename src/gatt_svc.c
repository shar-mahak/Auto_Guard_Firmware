#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <string.h>

#include "gatt_svc.h"
#include "packet_parser.h"
#include "terminal_info.h"
#include "peripheral_info.h"

LOG_MODULE_REGISTER(gatt_svc, LOG_LEVEL_DBG);

extern terminal_info_t terminal_info;

/* Static values for Device Info Service - optimized for flash */
static const char manufacturer_name[] = "Wheelseye";
static const char model_number[] = "AG_2.0";
static const char fw_version[] = "FW_2.0";
static const char hw_version[] = "HW_2.0";

/* Notification enabled flag */
static bool cmd_notify_enabled;

// Removed unused dynamic buffer code - using static buffers now

/* Forward declarations */
static ssize_t read_device_info(struct bt_conn *conn,
                                const struct bt_gatt_attr *attr,
                                void *buf, uint16_t len,
                                uint16_t offset);

static ssize_t cmd_data_write_cb(struct bt_conn *conn,
                                 const struct bt_gatt_attr *attr,
                                 const void *buf, uint16_t len,
                                 uint16_t offset, uint8_t flags);

static void notify_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value);

/* Device Info Service Declaration */
BT_GATT_SERVICE_DEFINE(device_info_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_16(GATT_DEVICE_INFO_UUID)),

    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_16(GATT_MANUFACTURER_NAME_UUID),
                           BT_GATT_CHRC_READ,
                           BT_GATT_PERM_READ,
                           read_device_info, NULL, (void *)manufacturer_name),

    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_16(GATT_MODEL_NUMBER_UUID),
                           BT_GATT_CHRC_READ,
                           BT_GATT_PERM_READ,
                           read_device_info, NULL, (void *)model_number),

    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_16(GATT_MODEL_FWNAME_UUID),
                           BT_GATT_CHRC_READ,
                           BT_GATT_PERM_READ,
                           read_device_info, NULL, (void *)fw_version),

    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_16(GATT_MODEL_HWNAME_UUID),
                           BT_GATT_CHRC_READ,
                           BT_GATT_PERM_READ,
                           read_device_info, NULL, (void *)hw_version),
);

/* Command Service Declaration */
BT_GATT_SERVICE_DEFINE(command_svc,
    BT_GATT_PRIMARY_SERVICE(COMMAND_SERVICE_UUID),

    BT_GATT_CHARACTERISTIC(COMMAND_DATA_CHAR_UUID,
                           BT_GATT_CHRC_READ | BT_GATT_CHRC_WRITE | BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_READ | BT_GATT_PERM_WRITE,
                           NULL, cmd_data_write_cb, NULL),

    BT_GATT_CCC(notify_ccc_cfg_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

/* Read callback for Device Info characteristics */
static ssize_t read_device_info(struct bt_conn *conn,
                                const struct bt_gatt_attr *attr,
                                void *buf, uint16_t len,
                                uint16_t offset)
{
    const char *value = attr->user_data;
    return bt_gatt_attr_read(conn, attr, buf, len, offset, value, strlen(value));
}

/* Notification CCC configuration changed callback */
static void notify_ccc_cfg_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    cmd_notify_enabled = (value == BT_GATT_CCC_NOTIFY);
    LOG_INF("Command Data Notification %s", cmd_notify_enabled ? "enabled" : "disabled");
}

/* Send notification helper */
int gatt_svc_notify_command(const uint8_t *data, uint16_t len)
{
    if (!cmd_notify_enabled) {
        LOG_WRN("Notification attempt while not enabled");
        return -EACCES;
    }

    return bt_gatt_notify(NULL, &command_svc.attrs[1], data, len);
}

/**
 * @brief Callback function for Command service 
 */
static ssize_t cmd_data_write_cb(struct bt_conn *conn,
                                 const struct bt_gatt_attr *attr,
                                 const void *buf, uint16_t len,
                                 uint16_t offset, uint8_t flags)
{
    LOG_INF("cmd_data_write_cb: len=%d", len);

    // Check if device is authenticated before processing commands
    if (peripheral_info.ble_connected == 0) {
        LOG_WRN("Command write rejected - device not authenticated");
        return BT_GATT_ERR(BT_ATT_ERR_AUTHENTICATION);
    }

    // Directly process the received command data buffer
    uint8_t *response_packet = NULL;
    uint8_t response_len = 0;

    // Cast buf to const uint8_t* to match packet_parser signature
    const uint8_t *cmd_data = (const uint8_t *)buf;

    // get rssi
    int8_t rssi = 0; //bt_le_read_rssi(conn);

    // Call packet_parser on this single chunk as the full packet
    packet_parser(cmd_data, len, &response_packet, &response_len, rssi);

    if (response_packet && response_len > 0) {
        LOG_HEXDUMP_INF(response_packet, response_len, "Sending response packet");

        int err = gatt_svc_notify_command(response_packet, response_len);
        if (err) {
            LOG_ERR("Failed to notify response: %d", err);
        }
        // No need to free - using static buffer now
    } else {
        LOG_WRN("No valid response packet generated");
    }

    // printing required terminal infor for testing only
    LOG_INF("MODE:%d REALY:%d SIRON:%d", terminal_info.mode, terminal_info.relay_status, terminal_info.siron_status);
    return len;
}


// Removed large commented-out code block - was causing flash bloat

/* Initialize the GATT service */
int gatt_svc_init(void)
{
    LOG_INF("GATT Services initialized");
    return 0;
}
