#include "command/cmd_mac.h"
#include "command/cmd_handler.h"
#include "terminal_info.h"
#include "storage.h"
#include "content_data.h"
#include "utils.h"
#include <zephyr/logging/log.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>

LOG_MODULE_REGISTER(cmd_mac, LOG_LEVEL_INF);

// Extern declarations
extern terminal_info_t terminal_info;

int cmd_mac_init(void)
{
    LOG_INF("MAC command handler initialized");
    return 0;
}

uint8_t *handle_set_mac(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling SETMAC command");
    
    // Get the MAC value string from the command
    const char *mac_str = get_current_command_value();
    if (!mac_str) {
        LOG_ERR("MAC value not provided in command");
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    LOG_INF("MAC string: %s", mac_str);
    
    // Expected format: "123456789ABC" (6 bytes = 12 hex chars)
    if (strlen(mac_str) < 12) {
        LOG_ERR("MAC string too short: %s", mac_str);
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    // Parse 12 hex characters into 6 bytes
    uint8_t mac_data[6];
    for (int i = 0; i < 6; i++) {
        char hex_byte[3] = {mac_str[i*2], mac_str[i*2+1], '\0'};
        char *endptr;
        unsigned long val = strtoul(hex_byte, &endptr, 16);
        
        if (*endptr != '\0' || val > 255) {
            LOG_ERR("Invalid hex byte: %s", hex_byte);
            return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
        }
        
        mac_data[i] = (uint8_t)val;
    }
    
    LOG_INF("Parsed MAC: %02X:%02X:%02X:%02X:%02X:%02X", 
            mac_data[0], mac_data[1], mac_data[2], 
            mac_data[3], mac_data[4], mac_data[5]);
    
    // Set the whitelisted MAC
    int err = set_whitelisted_mac(mac_data);
    if (err) {
        LOG_ERR("Failed to set whitelisted MAC: %d", err);
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    LOG_INF("MAC set successfully: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_data[0], mac_data[1], mac_data[2], 
            mac_data[3], mac_data[4], mac_data[5]);
    
    return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_OK, rsp_len);
}

uint8_t *handle_get_mac(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling GETMAC command");
    
    // Return the MAC data directly in the response
    static uint8_t mac_response[CONTENT_R_LEN];
    
    // Get the whitelisted MAC
    get_whitelisted_mac(mac_response);
    
    // Fill remaining bytes with zeros
    memset(mac_response + MAC_LEN, 0, CONTENT_R_LEN - MAC_LEN);
    
    LOG_INF("Returning MAC: %02X %02X %02X %02X %02X %02X",
            mac_response[0], mac_response[1], mac_response[2], 
            mac_response[3], mac_response[4], mac_response[5]);
    
    *rsp_len = CONTENT_R_LEN;
    return mac_response;
}

// === WHITELIST MANAGEMENT FUNCTIONS ===

int set_whitelisted_mac(const uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("Invalid MAC address pointer");
        return -EINVAL;
    }
    
    LOG_INF("Setting whitelisted MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2], 
            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
    
    // Copy the MAC address to terminal_info
    memcpy(terminal_info.whitelisted_mac, mac_bytes, 6);
    
    // Save to storage
    int err = storage_save_terminal_info(&terminal_info);
    if (err) {
        LOG_ERR("Failed to save whitelisted MAC to storage: %d", err);
        return err;
    }
    
    LOG_INF("Whitelisted MAC set and saved to storage: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2], 
            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
    
    return 0;
}

void get_whitelisted_mac(uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("Invalid MAC address pointer");
        return;
    }
    
    memcpy(mac_bytes, terminal_info.whitelisted_mac, 6);
}

bool is_mac_whitelisted_bytes(const uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        return false;
    }
    
    // Check if whitelisted MAC is set (not all zeros)
    bool mac_is_set = (terminal_info.whitelisted_mac[0] != 0 || 
                      terminal_info.whitelisted_mac[1] != 0 || 
                      terminal_info.whitelisted_mac[2] != 0 || 
                      terminal_info.whitelisted_mac[3] != 0 || 
                      terminal_info.whitelisted_mac[4] != 0 || 
                      terminal_info.whitelisted_mac[5] != 0);
    
    if (!mac_is_set) {
        LOG_INF("No whitelisted MAC set");
        return false;
    }
    
    // Compare MAC addresses
    bool is_match = (memcmp(mac_bytes, terminal_info.whitelisted_mac, 6) == 0);
    
    LOG_INF("MAC comparison: %02X:%02X:%02X:%02X:%02X:%02X %s whitelisted MAC %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2],
            mac_bytes[3], mac_bytes[4], mac_bytes[5],
            is_match ? "matches" : "does not match",
            terminal_info.whitelisted_mac[0], terminal_info.whitelisted_mac[1], 
            terminal_info.whitelisted_mac[2], terminal_info.whitelisted_mac[3], 
            terminal_info.whitelisted_mac[4], terminal_info.whitelisted_mac[5]);
    
    return is_match;
}

int set_whitelisted_mac_from_addr(const bt_addr_le_t *addr)
{
    if (!addr) {
        LOG_ERR("Invalid address pointer");
        return -EINVAL;
    }
    
    return set_whitelisted_mac(addr->a.val);
}

bool is_mac_whitelisted(const bt_addr_le_t *addr)
{
    if (!addr) {
        return false;
    }
    
    char addr_str[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(addr, addr_str, sizeof(addr_str));
    
    LOG_INF("Checking whitelist for address: %s (type: %s)", addr_str, 
            addr->type == BT_ADDR_LE_PUBLIC ? "PUBLIC" : 
            addr->type == BT_ADDR_LE_RANDOM ? "RANDOM" : "UNKNOWN");
    
    // Convert bt_addr_le_t to uint8_t array for comparison
    uint8_t mac_bytes[6];
    
    // Handle different address types
    if (addr->type == BT_ADDR_LE_PUBLIC) {
        // For public addresses, reverse the byte order (little-endian to big-endian)
        for (int i = 0; i < 6; i++) {
            mac_bytes[i] = addr->a.val[5-i];
        }
    } else if (addr->type == BT_ADDR_LE_RANDOM) {
        // For random addresses, reverse the byte order (little-endian to big-endian)
        for (int i = 0; i < 6; i++) {
            mac_bytes[i] = addr->a.val[5-i];
        }
    } else {
        LOG_WRN("Unknown address type: %d", addr->type);
        return false;
    }
    
    // Check if the MAC matches the whitelisted MAC
    bool is_whitelisted = is_mac_whitelisted_bytes(mac_bytes);
    
    if (is_whitelisted) {
        LOG_INF("MAC address %s is WHITELISTED - bypassing authentication", addr_str);
    } else {
        LOG_INF("MAC address %s is NOT whitelisted", addr_str);
    }
    
    return is_whitelisted;
}

int get_device_mac(uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("Invalid MAC address pointer");
        return -EINVAL;
    }
    
    bt_addr_le_t addr;
    size_t count = 1;
    
    bt_id_get(&addr, &count);
    if (count == 0) {
        LOG_ERR("Failed to get device MAC address");
        return -ENODEV;
    }
    
    memcpy(mac_bytes, addr.a.val, 6);
    
    LOG_DBG("Device MAC address: %02X:%02X:%02X:%02X:%02X:%02X",
            mac_bytes[0], mac_bytes[1], mac_bytes[2],
            mac_bytes[3], mac_bytes[4], mac_bytes[5]);
    
    return 0;
}