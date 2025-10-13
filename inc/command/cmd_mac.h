#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <zephyr/bluetooth/bluetooth.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes the MAC command handler.
 * @return 0 on success, or a negative error code on failure.
 */
int cmd_mac_init(void);

/**
 * @brief Handles the SETMAC command to set the whitelisted MAC.
 * @param value Unused parameter (for compatibility with command table)
 * @param rsp_len Pointer to store response length
 * @return Pointer to response content
 */
uint8_t *handle_set_mac(int value, uint8_t *rsp_len);

/**
 * @brief Handles the GETMAC command to get the current whitelisted MAC.
 * @param value Unused parameter (for compatibility with command table)
 * @param rsp_len Pointer to store response length
 * @return Pointer to response content
 */
uint8_t *handle_get_mac(int value, uint8_t *rsp_len);

/**
 * @brief Set the whitelisted MAC address
 * 
 * @param mac_bytes Pointer to 6-byte MAC address array
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac(const uint8_t *mac_bytes);

/**
 * @brief Get the current whitelisted MAC address
 * 
 * @param mac_bytes Pointer to 6-byte array to store MAC address
 */
void get_whitelisted_mac(uint8_t *mac_bytes);

/**
 * @brief Check if a MAC address is whitelisted
 * 
 * @param mac_bytes Pointer to 6-byte MAC address array
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted_bytes(const uint8_t *mac_bytes);

/**
 * @brief Set whitelisted MAC address from bt_addr_le_t
 * 
 * @param addr Pointer to bt_addr_le_t address structure
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac_from_addr(const bt_addr_le_t *addr);

/**
 * @brief Check if a Bluetooth address is whitelisted
 * 
 * @param addr Pointer to bt_addr_le_t address structure
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted(const bt_addr_le_t *addr);

/**
 * @brief Get the device's own MAC address
 * 
 * @param mac_bytes Pointer to 6-byte array to store device MAC address
 * @return 0 on success, negative error code on failure
 */
int get_device_mac(uint8_t *mac_bytes);

#ifdef __cplusplus
}
#endif