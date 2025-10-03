#include <zephyr/logging/log.h>

#include "command/cmd_modex.h"
#include "mode_manager.h"
#include "content_data.h"
#include "utils.h"


LOG_MODULE_REGISTER(cmd_modex, LOG_LEVEL_DBG);

//extern const uint8_t content_r_MODE_0_ON[CONTENT_R_LEN];
//extern const uint8_t content_r_MODE_1_ON[CONTENT_R_LEN];
//extern const uint8_t content_r_MODE_2_ON[CONTENT_R_LEN];


uint8_t *handle_mode0(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling MODE 0 command");
    
    // Set the device mode to MANUAL
    mode_manager_set_mode(MODE_MANUAL);
    LOG_INF("MANUAL mode enabled");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_MODE_0_ON, rsp_len);
    //return (uint8_t *)content_r_MODE_0_ON;
}

uint8_t *handle_mode1(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling MODE 1 command");
    
    // Set the device mode to MANUAL
    mode_manager_set_mode(MODE_AUTOMATIC);
    LOG_INF("AUTO mode enabled");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_MODE_1_ON, rsp_len);
    //return (uint8_t *)content_r_MODE_1_ON;
}

uint8_t *handle_mode2(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling MODE 2 command");
    
    // Set the device mode to MANUAL
    mode_manager_set_mode(MODE_SERVICE);
    LOG_INF("SERVICE mode enabled");

    // Set the response length and return a pointer to the predefined response content
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_MODE_2_ON, rsp_len);
    //return (uint8_t *)content_r_MODE_2_ON;
}
