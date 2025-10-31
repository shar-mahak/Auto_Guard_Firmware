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

extern terminal_info_t terminal_info;

static bool is_valid_mac_string(const char *mac_str)
{
    if (!mac_str) return false;
    size_t len = strlen(mac_str);
    if (len != MAC_STRING_LEN) return false;
    for (size_t i = 0; i < len; i++) {
        char c = mac_str[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
            return false;
        }
    }
    return true;
}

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

int cmd_mac_init(void)
{
    return 0;
}

uint8_t *handle_set_mac(int value, uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("MAC: NULL rsp_len");
        return NULL;
    }
    
    const char *mac_str = get_current_command_value();
    if (!mac_str) {
        LOG_DBG("MAC: No value provided");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    if (!is_valid_mac_string(mac_str)) {
        LOG_DBG("MAC: Invalid format");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    uint8_t mac_data[MAC_BYTES_LEN];
    int err = parse_mac_string(mac_str, mac_data);
    if (err) {
        LOG_ERR("MAC: Parse failed: %d", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    err = set_whitelisted_mac(mac_data);
    if (err) {
        LOG_ERR("MAC: Set failed: %d", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_ERROR, rsp_len);
    }
    
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_MAC_OK, rsp_len);
}

uint8_t *handle_get_mac(int value, uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("MAC: NULL rsp_len");
        return NULL;
    }
    
    static uint8_t mac_response[CONTENT_R_LEN];
    get_whitelisted_mac(mac_response);
    memset(mac_response + MAC_BYTES_LEN, 0, CONTENT_R_LEN - MAC_BYTES_LEN);
    *rsp_len = CONTENT_R_LEN;
    return mac_response;
}

int set_whitelisted_mac(const uint8_t *mac_bytes)
{
    if (!mac_bytes) {
        LOG_ERR("MAC: Invalid pointer");
        return -EINVAL;
    }
    
    memcpy(terminal_info.config.identity_settings.whitelisted_mac, mac_bytes, MAC_BYTES_LEN);
    
    int err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
    if (err) {
        LOG_ERR("MAC: Save failed: %d", err);
        if (err == -EIO) {
            int reinit_err = storage_reinit();
            if (reinit_err == 0) {
                err = storage_save_device_config((const struct device_config_storage *)&terminal_info.config);
                if (err) {
                    LOG_ERR("MAC: Save failed after reinit: %d", err);
                    return err;
                }
            } else {
                LOG_ERR("MAC: Reinit failed: %d", reinit_err);
                return err;
            }
        } else {
            return err;
        }
    }
    
    return 0;
}

void get_whitelisted_mac(uint8_t *mac_bytes)
{
    if (!mac_bytes) return;
    memcpy(mac_bytes, terminal_info.config.identity_settings.whitelisted_mac, MAC_BYTES_LEN);
}

bool is_mac_whitelisted_bytes(const uint8_t *mac_bytes)
{
    if (!mac_bytes) return false;
    if (!is_mac_set(terminal_info.config.identity_settings.whitelisted_mac)) {
        return false;
    }
    return (memcmp(mac_bytes, terminal_info.config.identity_settings.whitelisted_mac, MAC_BYTES_LEN) == 0);
}

int set_whitelisted_mac_from_addr(const bt_addr_le_t *addr)
{
    if (!addr) {
        LOG_ERR("MAC: Invalid addr");
        return -EINVAL;
    }
    return set_whitelisted_mac(addr->a.val);
}

bool is_mac_whitelisted(const bt_addr_le_t *addr)
{
    if (!addr) return false;
    
    uint8_t mac_bytes[MAC_BYTES_LEN];
    if (addr->type == BT_ADDR_LE_PUBLIC || addr->type == BT_ADDR_LE_RANDOM) {
        for (int i = 0; i < MAC_BYTES_LEN; i++) {
            mac_bytes[i] = addr->a.val[MAC_BYTES_LEN - 1 - i];
        }
    } else {
        LOG_DBG("MAC: Unknown addr type: %d", addr->type);
        return false;
    }
    
    return is_mac_whitelisted_bytes(mac_bytes);
}
