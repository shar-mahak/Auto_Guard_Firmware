#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
// #include <string.h>
#include <stdlib.h>      // For free

#include "gatt_svc.h"
#include "packet_parser.h"  // Include your packet parser
#include "terminal_info.h"  // For print_temrinal_info

LOG_MODULE_REGISTER(gatt_svc, LOG_LEVEL_DBG);

extern terminal_info_t terminal_info;

/* Static values for Device Info Service */
static const char manufacturer_name[] = "Wheelseye";
static const char model_number[] = "AG_2.0";
static const char fw_version[] = "FW_2.0";
static const char hw_version[] = "HW_2.0";

/* Notification enabled flag */
static bool cmd_notify_enabled;

/* Command data characteristic dynamic buffer */
#define CMD_DATA_MAX_LEN 512  // increase buffer if needed

// static uint8_t *cmd_data_buf = NULL;
// static uint16_t cmd_data_len = 0;   // how many bytes accumulated so far
// static uint16_t cmd_data_alloc = 0; // total allocated buffer size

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
        if (response_packet != NULL) {
            free(response_packet);
            response_packet = NULL;  // Good practice to avoid dangling pointer
        }
    } else {
        LOG_WRN("No valid response packet generated");
    }

    // printing required terminal infor for testing only
    LOG_INF("MODE:%d REALY:%d SIRON:%d", terminal_info.mode, terminal_info.relay_status, terminal_info.siron_status);
    LOG_INF("batt:%d ign_in:%d ign_out:%d pwr_in:%d", terminal_info.internal_batt_voltage, terminal_info.ingnition_in_voltag, terminal_info.ignition_out_voltage, terminal_info.power_in_voltag);
    return len;
}


// /* Command data write callback - main BLE to parser bridge */
// static ssize_t cmd_data_write_cb(struct bt_conn *conn,
//                                  const struct bt_gatt_attr *attr,
//                                  const void *buf, uint16_t len,
//                                  uint16_t offset, uint8_t flags)
// {
//     LOG_INF("cmd_data_write_cb: len=%d offset=%d", len, offset);
//     // Allocate or resize buffer if needed
//     if (!cmd_data_buf) {
//         cmd_data_alloc = CMD_DATA_MAX_LEN;
//         cmd_data_buf = malloc(cmd_data_alloc);
//         if (!cmd_data_buf) {
//             LOG_ERR("Failed to allocate buffer");
//             return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
//         }
//         cmd_data_len = 0;
//     }

//     // If offset is zero but we already have data, reset buffer for new packet
//     if (offset == 0 && cmd_data_len != 0) {
//         cmd_data_len = 0;
//     }

//     // Ensure buffer large enough
//     if (offset + len > cmd_data_alloc) {
//         uint16_t new_alloc = cmd_data_alloc * 2;
//         while (new_alloc < offset + len) {
//             new_alloc *= 2;
//         }
//         uint8_t *new_buf = realloc(cmd_data_buf, new_alloc);
//         if (!new_buf) {
//             LOG_ERR("Failed to reallocate buffer");
//             free(cmd_data_buf);
//             cmd_data_buf = NULL;
//             cmd_data_len = 0;
//             cmd_data_alloc = 0;
//             return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
//         }
//         cmd_data_buf = new_buf;
//         cmd_data_alloc = new_alloc;
//     }

//     // Copy incoming data at correct offset
//     memcpy(cmd_data_buf + offset, buf, len);

//     // Update total length if needed
//     if (offset + len > cmd_data_len) {
//         cmd_data_len = offset + len;
//     }

//     LOG_INF("Write received: len=%d offset=%d total_len=%d", len, offset, cmd_data_len);
//     LOG_HEXDUMP_INF(cmd_data_buf, cmd_data_len, "Accumulated command data");

//     // Check if we have minimum header bytes to determine full packet length
//     if (cmd_data_len >= 4) {
//         uint8_t packet_length = cmd_data_buf[3];
//         uint16_t expected_packet_len = 2 + 1 + 1 + packet_length + 2; // header(2) + type(1) + length(1) + payload + tail(2)

//         LOG_INF("Expected packet length from header: %d", expected_packet_len);

//         if (cmd_data_len >= expected_packet_len) {
//             // We got full packet, call parser
//             uint8_t *response_packet = NULL;
//             uint8_t response_len = 0;

//             packet_parser(cmd_data_buf, expected_packet_len, &response_packet, &response_len, 0);

//             if (response_packet && response_len > 0) {
//                 LOG_HEXDUMP_INF(response_packet, response_len, "Sending response packet");

//                 int err = gatt_svc_notify_command(response_packet, response_len);
//                 if (err) {
//                     LOG_ERR("Failed to notify response: %d", err);
//                 }
//                 //free(response_packet);
//             } else {
//                 LOG_WRN("No valid response packet generated");
//             }

//             // Reset buffer for next packet
//             free(cmd_data_buf);
//             cmd_data_buf = NULL;
//             cmd_data_len = 0;
//             cmd_data_alloc = 0;
//         }
//     }

//     return len;
// }

/* Initialize the GATT service */
int gatt_svc_init(void)
{
    LOG_INF("GATT Services initialized");
    return 0;
}
