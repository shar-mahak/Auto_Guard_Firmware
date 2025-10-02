#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>

#include "command/cmd_siron.h"
#include "mode_manager.h"
#include "terminal_info.h"
#include "content_data.h"
#include "utils.h"

#define SIRON_STATUS_OFF 0
#define SIRON_STATUS_ON  1

LOG_MODULE_REGISTER(cmd_siron, LOG_LEVEL_INF);

// --- Hardware Specifics ---
static const struct gpio_dt_spec siren = GPIO_DT_SPEC_GET(DT_ALIAS(siren), gpios);

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// Using generic get_content_bytes function from utils.h

// This function remains static as it's an internal helper
static int init_siren_gpio(void)
{
    if (!device_is_ready(siren.port)) {
        LOG_ERR("Siren GPIO port not ready");
        return -ENODEV;
    }
    int err = gpio_pin_configure_dt(&siren, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("Failed to configure siren GPIO: %d", err);
    }
    return err;
}

// Public init function to be called once at startup
int cmd_siron_init(void)
{
    return init_siren_gpio();
}

void siren_turn_on(void)
{
    if (!device_is_ready(siren.port)) {
        LOG_ERR("Siren device not ready.");
        return;
    }
    gpio_pin_set_dt(&siren, 1);
    terminal_info.siron_status = SIRON_STATUS_ON;
    LOG_INF("Siren turned ON.");
}

void siren_turn_off(void)
{
    if (!device_is_ready(siren.port)) {
        LOG_ERR("Siren device not ready.");
        return;
    }
    gpio_pin_set_dt(&siren, 0);
    terminal_info.siron_status = SIRON_STATUS_OFF;
    LOG_INF("Siren turned OFF.");
}

uint8_t *handle_siren_on(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling SRNON command");
    
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Check mode first
    if (current_mode == MODE_SERVICE) {
        LOG_WRN("Command 'SRNON' denied: device is in SERVICE mode");
        return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
    }
    
    if (current_mode == MODE_MANUAL || current_mode == MODE_AUTOMATIC) {
        LOG_INF("Mode is %s, executing SRNON", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
        siren_turn_on();
        return (uint8_t *)get_content_bytes(CONTENT_ID_SRN_ON, rsp_len);
    }
    
    LOG_ERR("Unknown device mode: %d", current_mode);
    return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
}

uint8_t *handle_siren_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling SRNOFF command");
    
    device_mode_t current_mode = mode_manager_get_mode();
    
    // Check mode first
    if (current_mode == MODE_SERVICE) {
        LOG_WRN("Command 'SRNOFF' denied: device is in SERVICE mode");
        *rsp_len = CONTENT_R_LEN;
        return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
    }
    
    if (current_mode == MODE_MANUAL || current_mode == MODE_AUTOMATIC) {
        LOG_INF("Mode is %s, executing SRNOFF", current_mode == MODE_MANUAL ? "MANUAL" : "AUTOMATIC");
        siren_turn_off();
        return (uint8_t *)get_content_bytes(CONTENT_ID_SRN_OFF, rsp_len);
    }
    
    LOG_ERR("Unknown device mode: %d", current_mode);
    return (uint8_t *)get_content_bytes(CONTENT_ID_CNA_MAIN_ON, rsp_len);
}