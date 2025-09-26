#include "command/cmd_imei.h"
#include "terminal_info.h"
#include "storage.h"
#include "content_data.h"
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(cmd_imei, LOG_LEVEL_INF);

// Extern declarations
extern terminal_info_t terminal_info;

// Response content arrays from content_data.h
extern const uint8_t content_r_imei_ok[CONTENT_R_LEN];
extern const uint8_t content_r_imei_error[CONTENT_R_LEN];

int cmd_imei_init(void)
{
    LOG_INF("IMEI command handler initialized");
    return 0;
}

uint8_t *handle_set_imei(const uint8_t *imei_data, uint8_t *rsp_len)
{
    LOG_INF("Handling SETIMEI command");
    
    if (!imei_data) {
        LOG_ERR("IMEI data is NULL");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)content_r_imei_error;
    }
    
    // Copy the IMEI data to terminal_info
    memcpy(terminal_info.whitelisted_imei, imei_data, IMEI_LEN);
    
    // Save to storage
    int err = storage_save_terminal_info(&terminal_info);
    if (err) {
        LOG_ERR("Failed to save IMEI to storage: %d", err);
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)content_r_imei_error;
    }
    
    LOG_INF("IMEI set successfully: %02X %02X %02X %02X %02X %02X %02X %02X",
            terminal_info.whitelisted_imei[0], terminal_info.whitelisted_imei[1],
            terminal_info.whitelisted_imei[2], terminal_info.whitelisted_imei[3],
            terminal_info.whitelisted_imei[4], terminal_info.whitelisted_imei[5],
            terminal_info.whitelisted_imei[6], terminal_info.whitelisted_imei[7]);
    
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)content_r_imei_ok;
}

uint8_t *handle_get_imei(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling GETIMEI command");
    
    // For GETIMEI, we'll return the IMEI data directly in the response
    // This is a simplified implementation - you might want to format it differently
    static uint8_t imei_response[CONTENT_R_LEN];
    
    // Copy the IMEI data to response (first 8 bytes)
    memcpy(imei_response, terminal_info.whitelisted_imei, IMEI_LEN);
    
    // Fill remaining bytes with zeros or a specific pattern
    memset(imei_response + IMEI_LEN, 0, CONTENT_R_LEN - IMEI_LEN);
    
    LOG_INF("Returning IMEI: %02X %02X %02X %02X %02X %02X %02X %02X",
            terminal_info.whitelisted_imei[0], terminal_info.whitelisted_imei[1],
            terminal_info.whitelisted_imei[2], terminal_info.whitelisted_imei[3],
            terminal_info.whitelisted_imei[4], terminal_info.whitelisted_imei[5],
            terminal_info.whitelisted_imei[6], terminal_info.whitelisted_imei[7]);
    
    *rsp_len = CONTENT_R_LEN;
    return imei_response;
}
