#include "hardware/watchdog.h"
#include "core/terminal_info.h"  // For watchdog_config_t
#include <zephyr/logging/log.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <errno.h>

LOG_MODULE_REGISTER(watchdog, LOG_LEVEL_INF);

// Watchdog device
static const struct device *wdt_dev = DEVICE_DT_GET(DT_ALIAS(watchdog0));
static int wdt_channel_id = -1;
static bool watchdog_initialized = false;
static bool watchdog_enabled = false;
static uint32_t current_timeout_ms = 0;

// Configuration is now managed through terminal_info.runtime.watchdog_settings

int watchdog_init(void)
{
    if (!device_is_ready(wdt_dev)) {
        LOG_ERR("WD: NOT READY");
        return -ENODEV;
    }

    if (watchdog_initialized) {
        LOG_WRN("WD: ALREADY INIT");
        return -EALREADY;
    }

    // Use global configuration from terminal_info.runtime.watchdog_settings directly
    
    // Validate timeout range
    uint32_t min_timeout, max_timeout;
    int ret = watchdog_get_info(&min_timeout, &max_timeout);
    if (ret != 0) {
        LOG_ERR("Failed to get watchdog info: %d", ret);
        return ret;
    }

    if (terminal_info.runtime.watchdog_settings.timeout_ms < min_timeout || 
        terminal_info.runtime.watchdog_settings.timeout_ms > max_timeout) {
        LOG_ERR("Invalid timeout: %d ms (valid range: %d-%d ms)", 
                terminal_info.runtime.watchdog_settings.timeout_ms, min_timeout, max_timeout);
        return -EINVAL;
    }

    // Configure watchdog
    struct wdt_timeout_cfg wdt_config = {
        .window = {
            .min = 0,
            .max = terminal_info.runtime.watchdog_settings.timeout_ms
        },
        .callback = NULL,  // No callback for now
        .flags = WDT_FLAG_RESET_SOC
    };

    if (terminal_info.runtime.watchdog_settings.enable_interrupt) {
        wdt_config.flags |= WDT_FLAG_RESET_SOC;
    }

    wdt_channel_id = wdt_install_timeout(wdt_dev, &wdt_config);
    if (wdt_channel_id < 0) {
        LOG_ERR("Failed to install watchdog timeout: %d", wdt_channel_id);
        return wdt_channel_id;
    }

    current_timeout_ms = terminal_info.runtime.watchdog_settings.timeout_ms;
    watchdog_initialized = true;

    LOG_INF("Watchdog: OK (%d ms)", terminal_info.runtime.watchdog_settings.timeout_ms);
    return 0;
}

int watchdog_enable(void)
{
    if (!watchdog_initialized) {
        LOG_ERR("WD: NOT INIT");
        return -ENOTSUP;
    }

    if (watchdog_enabled) {
        LOG_WRN("WD: ALREADY EN");
        return 0;
    }

    int ret = wdt_setup(wdt_dev, 0);
    if (ret != 0) {
        LOG_ERR("Failed to setup watchdog: %d", ret);
        return ret;
    }

    watchdog_enabled = true;
    LOG_INF("Watchdog: ENABLED");
    return 0;
}

int watchdog_disable(void)
{
    if (!watchdog_initialized) {
        LOG_ERR("WD: NOT INIT");
        return -ENOTSUP;
    }

    if (!watchdog_enabled) {
        LOG_WRN("WD: ALREADY DIS");
        return 0;
    }

    int ret = wdt_disable(wdt_dev);
    if (ret != 0) {
        LOG_ERR("Failed to disable watchdog: %d", ret);
        return ret;
    }

    watchdog_enabled = false;
    LOG_INF("WD: DISABLED");
    return 0;
}

int watchdog_feed(void)
{
    if (!watchdog_initialized || !watchdog_enabled) {
        return -ENOTSUP;
    }

    int ret = wdt_feed(wdt_dev, wdt_channel_id);
    if (ret != 0) {
        LOG_ERR("Failed to feed watchdog: %d", ret);
        return ret;
    }

    return 0;
}

watchdog_status_t watchdog_get_status(void)
{
    if (!watchdog_initialized) {
        return WATCHDOG_STATUS_DISABLED;
    }

    if (!device_is_ready(wdt_dev)) {
        return WATCHDOG_STATUS_ERROR;
    }

    return watchdog_enabled ? WATCHDOG_STATUS_ENABLED : WATCHDOG_STATUS_DISABLED;
}

uint32_t watchdog_get_remaining_time(void)
{
    // Note: Most hardware watchdogs don't provide remaining time
    // This is a placeholder implementation
    if (!watchdog_initialized || !watchdog_enabled) {
        return 0;
    }

    // For nRF52, we can't get exact remaining time, but we can estimate
    // based on when we last fed the watchdog
    static int64_t last_feed_time = 0;
    int64_t current_time = k_uptime_get();
    
    if (last_feed_time == 0) {
        last_feed_time = current_time;
        return current_timeout_ms;
    }

    uint32_t elapsed = (uint32_t)(current_time - last_feed_time);
    if (elapsed >= current_timeout_ms) {
        return 0;  // Should have reset by now
    }

    return current_timeout_ms - elapsed;
}

int watchdog_set_timeout(uint32_t timeout_ms)
{
    if (!watchdog_initialized) {
        LOG_ERR("WD: NOT INIT");
        return -ENOTSUP;
    }

    // Validate timeout range
    uint32_t min_timeout, max_timeout;
    int ret = watchdog_get_info(&min_timeout, &max_timeout);
    if (ret != 0) {
        LOG_ERR("Failed to get watchdog info: %d", ret);
        return ret;
    }

    if (timeout_ms < min_timeout || timeout_ms > max_timeout) {
        LOG_ERR("Invalid timeout: %d ms (valid range: %d-%d ms)", 
                timeout_ms, min_timeout, max_timeout);
        return -EINVAL;
    }

    // Disable watchdog temporarily
    bool was_enabled = watchdog_enabled;
    if (was_enabled) {
        watchdog_disable();
    }

    // Reconfigure with new timeout
    struct wdt_timeout_cfg wdt_config = {
        .window = {
            .min = 0,
            .max = timeout_ms
        },
        .callback = NULL,
        .flags = WDT_FLAG_RESET_SOC
    };

    wdt_channel_id = wdt_install_timeout(wdt_dev, &wdt_config);
    if (wdt_channel_id < 0) {
        LOG_ERR("Failed to reconfigure watchdog timeout: %d", wdt_channel_id);
        return wdt_channel_id;
    }

    current_timeout_ms = timeout_ms;

    // Re-enable if it was enabled before
    if (was_enabled) {
        ret = watchdog_enable();
        if (ret != 0) {
            LOG_ERR("Failed to re-enable watchdog: %d", ret);
            return ret;
        }
    }

    LOG_INF("Watchdog timeout updated to: %d ms", timeout_ms);
    return 0;
}

bool watchdog_is_supported(void)
{
    return device_is_ready(wdt_dev);
}

int watchdog_get_info(uint32_t *min_timeout_ms, uint32_t *max_timeout_ms)
{
    if (!device_is_ready(wdt_dev)) {
        return -ENODEV;
    }

    if (min_timeout_ms == NULL || max_timeout_ms == NULL) {
        return -EINVAL;
    }

    // nRF52 watchdog specifications
    // Minimum timeout is typically around 15ms
    // Maximum timeout is typically around 32 seconds
    *min_timeout_ms = 15;
    *max_timeout_ms = 32000;

    return 0;
}
