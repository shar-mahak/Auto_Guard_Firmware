#include "command/cmd_siron.h"
#include "mode_manager.h"
#include "terminal_info.h"
#include "content_data.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>

#define SIRON_STATUS_OFF 0
#define SIRON_STATUS_ON  1

LOG_MODULE_REGISTER(cmd_siron, LOG_LEVEL_INF);

// --- Hardware Specifics ---
static const struct gpio_dt_spec siren = GPIO_DT_SPEC_GET(DT_ALIAS(siren), gpios);

// --- Extern declarations ---
extern terminal_info_t terminal_info;

// Assumed response arrays from content_data.h.
extern const uint8_t content_r_srn_on[CONTENT_R_LEN];
extern const uint8_t content_r_srn_off[CONTENT_R_LEN];
extern const uint8_t content_r_cna_main_on[CONTENT_R_LEN];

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
    uint8_t *response_content = (uint8_t *)content_r_srn_on; // Default to OK

    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'SRNON' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_main_on;
            break;

        case MODE_MANUAL:
            LOG_INF("Mode is MANUAL, executing SRNON.");
            siren_turn_on();
            break;

        case MODE_AUTOMATIC:
            LOG_INF("Mode is AUTOMATIC, executing SRNON.");
            siren_turn_on();
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_cna_main_on;
            break;
    }

    return response_content;
}

uint8_t *handle_siren_off(int value, uint8_t *rsp_len)
{
    LOG_INF("Handling SRNOFF command");
    device_mode_t current_mode = mode_manager_get_mode();
    uint8_t *response_content = (uint8_t *)content_r_srn_off; // Default to OK

    *rsp_len = CONTENT_R_LEN;

    switch (current_mode) {
        case MODE_SERVICE:
            LOG_WRN("Command 'SRNOFF' denied: device is in SERVICE mode.");
            response_content = (uint8_t *)content_r_cna_main_on;
            break;

        case MODE_MANUAL:
            LOG_INF("Mode is MANUAL, executing SRNOFF.");
            siren_turn_off();
            break;

        case MODE_AUTOMATIC:
            LOG_INF("Mode is AUTOMATIC, executing SRNOFF.");
            siren_turn_off();
            break;

        default:
            LOG_ERR("Unknown device mode: %d", current_mode);
            response_content = (uint8_t *)content_r_cna_main_on;
            break;
    }

    return response_content;
}