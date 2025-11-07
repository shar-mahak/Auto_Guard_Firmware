#include "hardware/led_manager.h"
#include "core/terminal_info.h"
#include "core/peripheral_info.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>
#include <errno.h>

LOG_MODULE_REGISTER(led_manager, LOG_LEVEL_INF);

// ============================================================================
// DEVICETREE GPIO DEFINITIONS
// ============================================================================

#define LED_RED_NODE DT_NODELABEL(led_red)
#define LED_GREEN_NODE DT_NODELABEL(led_green)
#define LED_BLUE_NODE DT_NODELABEL(led_blue)

static const struct gpio_dt_spec led_red = GPIO_DT_SPEC_GET(LED_RED_NODE, gpios);
static const struct gpio_dt_spec led_green = GPIO_DT_SPEC_GET(LED_GREEN_NODE, gpios);
static const struct gpio_dt_spec led_blue = GPIO_DT_SPEC_GET(LED_BLUE_NODE, gpios);

// ============================================================================
// STATIC DATA
// ============================================================================

static bool led_initialized = false;
static const struct gpio_dt_spec* led_gpios[LED_COUNT] = {
    &led_red,   // LED_RED
    &led_green, // LED_GREEN
    &led_blue   // LED_BLUE
};

// ============================================================================
// INITIALIZATION
// ============================================================================

int led_manager_init(void)
{
    if (led_initialized) {
        LOG_WRN("LED: Already initialized");
        return 0;
    }

    int err;

    // Initialize Red LED (P0.19)
    if (!device_is_ready(led_red.port)) {
        LOG_ERR("LED: RED GPIO NOT READY");
        return LED_ERROR_NOT_INITIALIZED;
    }
    err = gpio_pin_configure_dt(&led_red, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("LED: RED GPIO FAIL (%d)", err);
        return LED_ERROR_GPIO_FAILED;
    }

    // Initialize Green LED (P0.11)
    if (!device_is_ready(led_green.port)) {
        LOG_ERR("LED: GREEN GPIO NOT READY");
        return LED_ERROR_NOT_INITIALIZED;
    }
    err = gpio_pin_configure_dt(&led_green, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("LED: GREEN GPIO FAIL (%d)", err);
        return LED_ERROR_GPIO_FAILED;
    }

    // Initialize Blue LED (P0.12)
    if (!device_is_ready(led_blue.port)) {
        LOG_ERR("LED: BLUE GPIO NOT READY");
        return LED_ERROR_NOT_INITIALIZED;
    }
    err = gpio_pin_configure_dt(&led_blue, GPIO_OUTPUT_INACTIVE);
    if (err) {
        LOG_ERR("LED: BLUE GPIO FAIL (%d)", err);
        return LED_ERROR_GPIO_FAILED;
    }

    // Turn off all LEDs initially
    led_off(LED_RED);
    led_off(LED_GREEN);
    led_off(LED_BLUE);

    led_initialized = true;
    LOG_INF("LED: OK");
    return 0;
}

// ============================================================================
// LED CONTROL FUNCTIONS
// ============================================================================

int led_on(led_id_t led_id)
{
    if (!led_initialized) {
        return LED_ERROR_NOT_INITIALIZED;
    }

    if (led_id >= LED_COUNT) {
        LOG_ERR("LED: Invalid LED ID: %d", led_id);
        return LED_ERROR_INVALID_LED;
    }

    const struct gpio_dt_spec* led = led_gpios[led_id];
    if (!device_is_ready(led->port)) {
        LOG_ERR("LED: GPIO NOT READY (LED %d)", led_id);
        return LED_ERROR_NOT_INITIALIZED;
    }

    int err = gpio_pin_set_dt(led, 1);
    if (err) {
        LOG_ERR("LED: ON FAIL (LED %d, %d)", led_id, err);
        return LED_ERROR_GPIO_FAILED;
    }

    return 0;
}

int led_off(led_id_t led_id)
{
    if (!led_initialized) {
        return LED_ERROR_NOT_INITIALIZED;
    }

    if (led_id >= LED_COUNT) {
        LOG_ERR("LED: Invalid LED ID: %d", led_id);
        return LED_ERROR_INVALID_LED;
    }

    const struct gpio_dt_spec* led = led_gpios[led_id];
    if (!device_is_ready(led->port)) {
        LOG_ERR("LED: GPIO NOT READY (LED %d)", led_id);
        return LED_ERROR_NOT_INITIALIZED;
    }

    int err = gpio_pin_set_dt(led, 0);
    if (err) {
        LOG_ERR("LED: OFF FAIL (LED %d, %d)", led_id, err);
        return LED_ERROR_GPIO_FAILED;
    }

    return 0;
}

// ============================================================================
// LED UPDATE FUNCTIONS
// ============================================================================

int led_update_red(uint32_t voltage_mv)
{
    if (voltage_mv > 1500) {
        return led_on(LED_RED);
    } else {
        return led_off(LED_RED);
    }
}

int led_update_green(bool relay_off)
{
    if (relay_off) {
        return led_on(LED_GREEN);
    } else {
        return led_off(LED_GREEN);
    }
}

int led_update_blue(bool ble_connected)
{
    if (ble_connected) {
        return led_on(LED_BLUE);
    } else {
        return led_off(LED_BLUE);
    }
}

int led_manager_update(void)
{
    if (!led_initialized) {
        return LED_ERROR_NOT_INITIALIZED;
    }

    extern terminal_info_t terminal_info;
    extern peripheral_info_t peripheral_info;

    // Update Red LED based on power input voltage
    led_update_red(terminal_info.runtime.power_in_voltage);

    // Update Green LED based on relay status (ON when relay is OFF)
    bool relay_off = (terminal_info.config.relay_settings.relay_status == 0); // RELAY_STATUS_OFF
    led_update_green(relay_off);

    // Update Blue LED based on BLE connection status
    led_update_blue(peripheral_info.ble_connected != 0);

    return 0;
}

