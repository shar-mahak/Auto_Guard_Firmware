#include "command/cmd_maintenance.h"
#include "mode_manager.h"
#include "content_data.h" // Include content_data for response arrays
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cmd_maintenance, LOG_LEVEL_INF);

// Extern declarations for the response arrays from content_data.c
extern const uint8_t content_r_main_on[CONTENT_R_LEN];
extern const uint8_t content_r_main_off[CONTENT_R_LEN];

uint8_t *handle_maintenance_enable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling maintenance enable command. Setting mode to SERVICE.");
    
    // Set the device mode to SERVICE
    mode_manager_set_mode(MODE_SERVICE);
    
    LOG_INF("Maintenance mode enabled (Device mode is now SERVICE).");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)content_r_main_on;
}

uint8_t *handle_maintenance_disable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling maintenance disable command. Setting mode to AUTOMATIC.");

    // Set the device mode to AUTOMATIC
    mode_manager_set_mode(MODE_AUTOMATIC);

    LOG_INF("Maintenance mode disabled (Device mode is now AUTOMATIC).");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)content_r_main_off;
}