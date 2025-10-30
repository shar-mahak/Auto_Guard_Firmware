#pragma once

#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <stdint.h>

/* UUIDs */
#define GATT_DEVICE_INFO_UUID           0x180A
#define GATT_MANUFACTURER_NAME_UUID     0x2A29
#define GATT_MODEL_NUMBER_UUID          0x2A24
#define GATT_MODEL_FWNAME_UUID          0x2A26
#define GATT_MODEL_HWNAME_UUID          0x2A27

/* Custom Command Service UUID: 128-bit */
//#define COMMAND_SERVICE_UUID BT_UUID_DECLARE_128(0x23,0x15,0xD0,0x11,0x13,0x22,0x42,0xF8,0xB1,0xE1,0x19,0x67,0x4D,0x58,0xA1,0x10)
#define COMMAND_SERVICE_UUID BT_UUID_DECLARE_16(0x00FF)

/* Custom Command Data Characteristic UUID: 128-bit */
//#define COMMAND_DATA_CHAR_UUID BT_UUID_DECLARE_128(0x23,0x15,0xD0,0x11,0x13,0x22,0x42,0xF8,0xB1,0xE1,0x19,0x67,0x4D,0x58,0xA1,0x11)
#define COMMAND_DATA_CHAR_UUID BT_UUID_DECLARE_16(0xFF01)

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize GATT services */
int gatt_svc_init(void);

/* Send notification for command response */
int gatt_svc_notify_command(const uint8_t *data, uint16_t len);

#ifdef __cplusplus
}
#endif
