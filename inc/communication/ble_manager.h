#pragma once

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <stdbool.h>
#include "core/terminal_info.h"  // For ble_config_t

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// BLE MANAGER CONFIGURATION
// ============================================================================

/**
 * @brief BLE connection state enumeration
 */
typedef enum {
    BLE_STATE_DISCONNECTED = 0,
    BLE_STATE_CONNECTING,
    BLE_STATE_CONNECTED,
    BLE_STATE_AUTHENTICATED
} ble_state_t;


/**
 * @brief Initialize the BLE manager
 * 
 * @return int 0 on success, negative error code on failure
 */
int ble_manager_init(void);

/**
 * @brief Start BLE advertising
 * 
 * @return int 0 on success, negative error code on failure
 */
int ble_manager_start_advertising(void);

/**
 * @brief Stop BLE advertising
 * 
 * @return int 0 on success, negative error code on failure
 */
int ble_manager_stop_advertising(void);

/**
 * @brief Get current BLE connection state
 * 
 * @return ble_state_t Current BLE state
 */
ble_state_t ble_manager_get_state(void);

/**
 * @brief Check if current connection is authenticated
 * 
 * @return bool true if authenticated, false otherwise
 */
bool ble_manager_is_authenticated(void);

/**
 * @brief Get the current BLE connection
 * 
 * @return struct bt_conn* Current connection or NULL if not connected
 */
struct bt_conn* ble_manager_get_connection(void);

/**
 * @brief Check if a device is whitelisted
 * 
 * @param addr Bluetooth address to check
 * @return bool true if whitelisted, false otherwise
 */
bool ble_manager_is_whitelisted(const bt_addr_le_t *addr);

/**
 * @brief Set device name dynamically
 * 
 * @param name New device name
 * @return int 0 on success, negative error code on failure
 */
int ble_manager_set_device_name(const char *name);

/**
 * @brief Get current device name
 * 
 * @return const char* Current device name
 */
const char* ble_manager_get_device_name(void);

/**
 * @brief Request MTU exchange
 * 
 * @param conn Connection to exchange MTU with
 * @return int 0 on success, negative error code on failure
 */
int ble_manager_exchange_mtu(struct bt_conn *conn);

/**
 * @brief Get negotiated MTU size
 * 
 * @param conn Connection to get MTU for
 * @return uint16_t MTU size, 0 if not available
 */
uint16_t ble_manager_get_mtu(struct bt_conn *conn);



#ifdef __cplusplus
}
#endif
