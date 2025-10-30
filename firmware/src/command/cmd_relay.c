#include <zephyr/logging/log.h>

#include "command/cmd_relay.h"
#include "core/terminal_info.h"
#include "management/relay_manager.h"
#include "management/event_notify_manager.h"
#include "utils/content_data.h"
#include "utils/utils.h"

LOG_MODULE_REGISTER(cmd_relay, LOG_LEVEL_INF);

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Get appropriate response content based on device mode and operation result
 * @param mode Current device mode
 * @param success_content_id Content ID for successful operation
 * @param service_denied_content_id Content ID for service mode denial
 * @param error_content_id Content ID for error
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
static uint8_t *get_relay_response(device_mode_t mode, 
                                  content_id_t success_content_id,
                                  content_id_t service_denied_content_id,
                                  content_id_t error_content_id,
                                  uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("RLY: NULL response length pointer");
        return NULL;
    }

    switch (mode) {
        case MODE_SERVICE:
            LOG_WRN("RLY: Command denied - SERVICE mode");
            return (uint8_t *)get_content_bytes(service_denied_content_id, rsp_len);

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            return (uint8_t *)get_content_bytes(success_content_id, rsp_len);

        default:
            LOG_ERR("RLY: Unknown mode (%d)", mode);
            return (uint8_t *)get_content_bytes(error_content_id, rsp_len);
    }
}

// --- Command Handlers ---

/**
 * @brief Handle RELAYON command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_relay_on(int value, uint8_t *rsp_len)
{
    LOG_INF("RLY: Processing RELAYON command");
    
    device_mode_t current_mode = (device_mode_t)terminal_info.config.mode_settings.mode;
    
    // Check mode first
    if (current_mode == MODE_SERVICE) {
        return get_relay_response(current_mode, CONTENT_ID_IGN_OFF, 
                                CONTENT_ID_CNA_MAIN_ON, CONTENT_ID_CNA_RELAY_ON, rsp_len);
    }
    
    if (current_mode != MODE_MANUAL && current_mode != MODE_AUTOMATIC) {
        return get_relay_response(current_mode, CONTENT_ID_IGN_OFF, 
                                CONTENT_ID_CNA_MAIN_ON, CONTENT_ID_CNA_RELAY_ON, rsp_len);
    }
    
    LOG_INF("RLY: Mode is %s, executing RELAYON", 
            current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
    
    // Attempt to turn on relay
    if (!relay_manager_turn_on(EVENT_SOURCE_MANUAL_COMMAND)) {
        LOG_WRN("RLY: Turn on blocked by speed check or error");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_RELAY_ON, rsp_len);
    }
    
    LOG_INF("RLY: Relay turned on successfully");
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_IGN_OFF, rsp_len);
}

/**
 * @brief Handle RELAYOFF command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_relay_off(int value, uint8_t *rsp_len)
{
    LOG_INF("RLY: Processing RELAYOFF command");
    
    device_mode_t current_mode = (device_mode_t)terminal_info.config.mode_settings.mode;
    
    // Check mode first
    if (current_mode == MODE_SERVICE) {
        return get_relay_response(current_mode, CONTENT_ID_IGN_OFF, 
                                CONTENT_ID_CNA_MAIN_ON, CONTENT_ID_CNA_POWER, rsp_len);
    }
    
    if (current_mode != MODE_MANUAL && current_mode != MODE_AUTOMATIC) {
        return get_relay_response(current_mode, CONTENT_ID_IGN_OFF, 
                                CONTENT_ID_CNA_MAIN_ON, CONTENT_ID_CNA_POWER, rsp_len);
    }
    
    LOG_INF("RLY: Mode is %s, executing RELAYOFF", 
            current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
    
    // Turn off relay
    relay_manager_turn_off();
    
    LOG_INF("RLY: Relay turned off successfully");
    *rsp_len = CONTENT_R_LEN;
    return (uint8_t *)get_content_bytes(CONTENT_ID_IGN_OFF, rsp_len);
}

// --- Initialization ---

/**
 * @brief Initialize relay command module
 * @return 0 on success, negative error code on failure
 */
int cmd_relay_init(void)
{
    LOG_INF("RLY: Initializing relay commands");
    
    // Relay manager handles all hardware initialization
    int err = relay_manager_init();
    if (err) {
        LOG_ERR("RLY: Relay manager initialization failed: %d", err);
        return err;
    }
    
    LOG_INF("RLY: Relay commands initialized successfully");
    return 0;
}