#include "command/cmd_protect.h"
#include "mode_manager.h"
#include "content_data.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cmd_protect, LOG_LEVEL_INF);

// Extern declarations for the response arrays from content_data.c
extern const uint8_t content_r_protect_on[CONTENT_R_LEN];
extern const uint8_t content_r_protect_off[CONTENT_R_LEN];

uint8_t *handle_protect_enable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling protect enable command. Setting mode to AUTOMATIC.");
    
    // Set the device mode to AUTOMATIC
    mode_manager_set_mode(MODE_AUTOMATIC);
    
    LOG_INF("Protection mode enabled (Device mode is now AUTOMATIC).");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)content_r_protect_on;
}

uint8_t *handle_protect_disable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling protect disable command. Setting mode to MANUAL.");

    // Set the device mode to MANUAL
    mode_manager_set_mode(MODE_MANUAL);

    LOG_INF("Protection mode disabled (Device mode is now MANUAL).");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)content_r_protect_off;
}