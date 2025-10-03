#include "command/cmd_maintenance.h"
#include "mode_manager.h"
#include "content_data.h"
#include "utils.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cmd_maintenance, LOG_LEVEL_INF);

uint8_t *handle_maintenance_enable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling maintenance enable command. Setting mode to SERVICE.");
    
    mode_manager_set_mode(MODE_SERVICE);
    LOG_INF("Maintenance mode enabled (Device mode is now SERVICE).");

    return (uint8_t *)get_content_bytes(CONTENT_ID_MAIN_ON, rsp_len);
}

uint8_t *handle_maintenance_disable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling maintenance disable command. Setting mode to AUTOMATIC.");

    mode_manager_set_mode(MODE_AUTOMATIC);
    LOG_INF("Maintenance mode disabled (Device mode is now AUTOMATIC).");

    return (uint8_t *)get_content_bytes(CONTENT_ID_MAIN_OFF, rsp_len);
}