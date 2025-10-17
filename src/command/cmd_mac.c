#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>

#include "command/cmd_mac.h"
#include "command/cmd_handler.h"
#include "core/terminal_info.h"
#include "management/storage.h"
#include "utils/content_data.h"
#include "utils/utils.h"

LOG_MODULE_REGISTER(cmd_mac, LOG_LEVEL_INF);

// --- Constants ---
#define MAC_STRING_LEN 12  // 6 bytes = 12 hex characters
#define MAC_BYTES_LEN  6   // MAC address length in bytes

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Validate MAC address string format
 * @param mac_str MAC address string to validate
 * @return true if valid, false otherwise
 */
static bool is_valid_mac_string(const char *mac_str)
{
    if (!mac_str) {
        return false;
    }
    
    size_t len = strlen(mac_str);
    if (len != MAC_STRING_LEN) {
        return false;
    }
    
    // Check if all characters are valid hex digits
    for (size_t i = 0; i < len; i++) {
        char c = mac_str[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
            return false;
        }
    }
    
    return true;
}

/**
 * @brief Parse MAC string to bytes
 * @param mac_str MAC address string
 * @param mac_bytes Output buffer for MAC bytes
 * @return 0 on success, negative error code on failure
 */
static int parse_mac_string(const char *mac_str, uint8_t *mac_bytes)
{
    if (!mac_str || !mac_bytes) {
        return -EINVAL;
    }
    
    for (int i = 0; i < MAC_BYTES_LEN; i++) {
        char hex_byte[3] = {mac_str[i*2], mac_str[i*2+1], '\0'};
        char *endptr;
        unsigned long val = strtoul(hex_byte, &endptr, 16);
        
        if (*endptr != '\0' || val > 255) {
            return -EINVAL;
        }
        
        mac_bytes[i] = (uint8_t)val;
    }
    
    return 0;
}


// --- Initialization ---

/**
 * @brief Initialize MAC command module
 * @return 0 on success, negative error code on failure
 */
int cmd_mac_init(void)
{
    LOG_INF("MAC: MAC Commands initialized");
    return 0;
}

// --- Command Handlers ---

/**
 * @brief Handle SETMAC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_set_mac(int value, uint8_t *rsp_len)
{
    LOG_INF("MAC: Processing SETMAC command");
    
    if (!rsp_len) {
        LOG_ERR("MAC: NULL response length pointer");
        return NULL;
    }
    
    // Get the MAC value string from the command
    const char *mac_str = get_current_command_value();
    if (!mac_str) {
        LOG_ERR("MAC: No value provided");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    // Validate MAC string format
    if (!is_valid_mac_string(mac_str)) {
        LOG_ERR("MAC: Invalid format - expected 12 hex characters");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    // Parse MAC string to bytes
    uint8_t mac_data[MAC_BYTES_LEN];
    int err = parse_mac_string(mac_str, mac_data);
    if (err) {
        LOG_ERR("MAC: Parse failed (%d)", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    // Set the whitelisted MAC
    err = set_whitelisted_mac(mac_data);
    if (err) {
        LOG_ERR("MAC: Set failed (%d)", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    LOG_INF("MAC: Set successfully");
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_OK, rsp_len);
}

/**
 * @brief Handle GETMAC command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_get_mac(int value, uint8_t *rsp_len)
{
    LOG_INF("MAC: Processing GETMAC command");
    
    if (!rsp_len) {
        LOG_ERR("MAC: NULL response length pointer");
        return NULL;
    }
    
    // Return the MAC data directly in the response
    static uint8_t mac_response[CONTENT_R_LEN];
    
    // Get the whitelisted MAC
    get_whitelisted_mac(mac_response);
    
    // Fill remaining bytes with zeros
    memset(mac_response + MAC_BYTES_LEN, 0, CONTENT_R_LEN - MAC_BYTES_LEN);
    
    LOG_INF("MAC: Returning %02X:%02X:%02X:%02X:%02X:%02X",
            mac_response[0], mac_response[1], mac_response[2], 
            mac_response[3], mac_response[4], mac_response[5]);
    
    *rsp_len = CONTENT_R_LEN;
    return mac_response;
}

// --- Whitelist Management Functions ---

/**
 * @brief Set whitelisted MAC address
 * @param mac_bytes MAC address bytes (6 bytes)
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac(const uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("MAC: Invalid MAC address pointer");
        return -EINVAL;
    }
    
    LOG_INF("MAC: Setting whitelisted MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2], 
            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
    
    // Copy the MAC address to device config
    memcpy(terminal_info.config.identity_settings.whitelisted_mac, mac_bytes, MAC_BYTES_LEN);
    
    // Save to storage
    int err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_ERR("MAC: Failed to save to storage: %d", err);
        
        // If the error is due to NVS corruption, try to reinitialize
        if (err == -EIO) {
            LOG_WRN("MAC: Attempting NVS reinitialization due to corruption");
            int reinit_err = storage_reinit();
            if (reinit_err == 0) {
                LOG_INF("MAC: Retrying save after NVS reinitialization");
                err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
                if (err) {
                    LOG_ERR("MAC: Save failed even after NVS reinit: %d", err);
                    return err;
                }
                LOG_INF("MAC: Successfully saved after NVS reinitialization");
            } else {
                LOG_ERR("MAC: Failed to reinitialize NVS: %d", reinit_err);
                return err; // Return original error
            }
        } else {
            return err;
        }
    }
    
    LOG_INF("MAC: Whitelisted MAC set and saved successfully");
    return 0;
}

/**
 * @brief Get whitelisted MAC address
 * @param mac_bytes Output buffer for MAC address bytes (6 bytes)
 */
void get_whitelisted_mac(uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("MAC: Invalid MAC address pointer");
        return;
    }
    
    memcpy(mac_bytes, terminal_info.config.identity_settings.whitelisted_mac, MAC_BYTES_LEN);
}

/**
 * @brief Check if MAC address is whitelisted
 * @param mac_bytes MAC address bytes to check
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted_bytes(const uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        return false;
    }
    
    // Check if whitelisted MAC is set (not all zeros)
    if (!is_mac_set(terminal_info.config.identity_settings.whitelisted_mac)) {
        LOG_DBG("MAC: No whitelisted MAC set");
        return false;
    }
    
    // Compare MAC addresses
    return (memcmp(mac_bytes, terminal_info.config.identity_settings.whitelisted_mac, MAC_BYTES_LEN) == 0);
}

/**
 * @brief Set whitelisted MAC from BLE address
 * @param addr BLE address structure
 * @return 0 on success, negative error code on failure
 */
int set_whitelisted_mac_from_addr(const bt_addr_le_t *addr)
{
    if (!addr) {
        LOG_ERR("MAC: Invalid address pointer");
        return -EINVAL;
    }
    
    return set_whitelisted_mac(addr->a.val);
}

/**
 * @brief Check if BLE address is whitelisted
 * @param addr BLE address structure to check
 * @return true if whitelisted, false otherwise
 */
bool is_mac_whitelisted(const bt_addr_le_t *addr)
{
    if (!addr) {
        return false;
    }
    
    // Convert bt_addr_le_t to uint8_t array for comparison
    uint8_t mac_bytes[MAC_BYTES_LEN];
    
    // Handle different address types
    if (addr->type == BT_ADDR_LE_PUBLIC || addr->type == BT_ADDR_LE_RANDOM) {
        // For both public and random addresses, reverse the byte order (little-endian to big-endian)
        for (int i = 0; i < MAC_BYTES_LEN; i++) {
            mac_bytes[i] = addr->a.val[MAC_BYTES_LEN - 1 - i];
        }
    } else {
        LOG_WRN("MAC: Unknown address type: %d", addr->type);
        return false;
    }
    
    // Check if the MAC matches the whitelisted MAC
    return is_mac_whitelisted_bytes(mac_bytes);
}
