#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/bluetooth/bluetooth.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Initialization ---

/**
 * @brief Initialize MAC command module
 * @return 0 on success, negative error code on failure
 */
int cmd_mac_init(void);

// --- Command Handlers ---

/**
 * @brief Handle SETMAC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_set_mac(int value, uint8_t *rsp_len);

/**
 * @brief Handle GETMAC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_get_mac(int value, uint8_t *rsp_len);

// --- MAC Management Functions ---

/**
 * @brief Set whitelisted MAC address
 * @param mac_bytes Pointer to 6-byte MAC address array
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac(const uint8_t *mac_bytes);

/**
 * @brief Get current whitelisted MAC address
 * @param mac_bytes Pointer to 6-byte array to store MAC address
 */
void get_whitelisted_mac(uint8_t *mac_bytes);

/**
 * @brief Check if MAC address is whitelisted
 * @param mac_bytes Pointer to 6-byte MAC address array
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted_bytes(const uint8_t *mac_bytes);

/**
 * @brief Set whitelisted MAC from BLE address
 * @param addr Pointer to bt_addr_le_t address structure
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac_from_addr(const bt_addr_le_t *addr);

/**
 * @brief Check if BLE address is whitelisted
 * @param addr Pointer to bt_addr_le_t address structure
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted(const bt_addr_le_t *addr);

#ifdef __cplusplus
}
#endif