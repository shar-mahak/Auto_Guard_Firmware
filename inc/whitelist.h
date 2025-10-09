#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif
