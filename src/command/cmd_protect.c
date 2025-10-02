#include "command/cmd_protect.h"
#include "mode_manager.h"
#include "content_data.h"
#include "utils.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(cmd_protect, LOG_LEVEL_INF);

uint8_t *handle_protect_enable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling protect enable command. Setting mode to AUTOMATIC.");
    
    mode_manager_set_mode(MODE_AUTOMATIC);
    LOG_INF("Protection mode enabled (Device mode is now AUTOMATIC).");

    return (uint8_t *)get_content_bytes(CONTENT_ID_PROTECT_ON, rsp_len);
}

uint8_t *handle_protect_disable(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling protect disable command. Setting mode to MANUAL.");

    mode_manager_set_mode(MODE_MANUAL);
    LOG_INF("Protection mode disabled (Device mode is now MANUAL).");

    return (uint8_t *)get_content_bytes(CONTENT_ID_PROTECT_OFF, rsp_len);
}