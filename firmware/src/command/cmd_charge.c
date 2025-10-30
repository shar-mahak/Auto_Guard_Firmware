#include <zephyr/logging/log.h>

#include "command/cmd_charge.h"
#include "core/terminal_info.h"
#include "utils/content_data.h"
#include "utils/utils.h"
#include "management/event_notify_manager.h"

LOG_MODULE_REGISTER(cmd_charge, LOG_LEVEL_INF);

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// --- Static Helper Functions ---

/**
 * @brief Get appropriate response content based on device mode
 * @param mode Current device mode
 * @param success_content_id Content ID for successful operation
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
static uint8_t *get_mode_response(device_mode_t mode, content_id_t success_content_id, uint8_t *rsp_len)
{
    if (!rsp_len) {
        LOG_ERR("CHG: NULL response length pointer");
        return NULL;
    }

    switch (mode) {
        case MODE_SERVICE:
            LOG_WRN("CHG: Command denied - SERVICE mode");
            return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);

        case MODE_MANUAL:
        case MODE_AUTOMATIC:
            return (uint8_t *)get_content_bytes(success_content_id, rsp_len);

        default:
            LOG_ERR("CHG: UNKNOWN MODE (%d)", mode);
            return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_POWER, rsp_len);
    }
}

// --- Command Handlers ---

/**
 * @brief Handle CHARGEON command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_charge_on(int value, uint8_t *rsp_len)
{
    LOG_INF("CHG: Processing CHARGEON command");
    
    device_mode_t current_mode = (device_mode_t)terminal_info.config.mode_settings.mode;
    
    // Get response content based on mode
    uint8_t *response_content = get_mode_response(current_mode, CONTENT_ID_CHARGE_ON, rsp_len);
    
    // Process command if in valid mode
    if (current_mode == MODE_MANUAL || current_mode == MODE_AUTOMATIC) {
        event_notify_manager_process_event(EVENT_TYPE_CHARGE_ON, NULL);
        LOG_INF("CHG: Charge ON event processed");
    }
    
    return response_content;
}

/**
 * @brief Handle CHARGEOFF command
 * @param value Unused parameter (kept for compatibility)
 * @param rsp_len Pointer to response length
 * @return Response content bytes
 */
uint8_t *handle_charge_off(int value, uint8_t *rsp_len)
{
    LOG_INF("CHG: Processing CHARGEOFF command");
    
    device_mode_t current_mode = (device_mode_t)terminal_info.config.mode_settings.mode;
    
    // Get response content based on mode
    uint8_t *response_content = get_mode_response(current_mode, CONTENT_ID_CHARGE_OFF, rsp_len);
    
    // Process command if in valid mode
    if (current_mode == MODE_MANUAL || current_mode == MODE_AUTOMATIC) {
        event_notify_manager_process_event(EVENT_TYPE_CHARGE_OFF, NULL);
        LOG_INF("CHG: Charge OFF event processed");
    }
    
    return response_content;
}
