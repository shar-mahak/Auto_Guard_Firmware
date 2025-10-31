#include "hardware/watchdog.h"
#include "core/terminal_info.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/watchdog.h>
#include <zephyr/device.h>
#include <errno.h>

LOG_MODULE_REGISTER(watchdog, LOG_LEVEL_INF);

static const struct device *wdt_dev = DEVICE_DT_GET(DT_ALIAS(watchdog0));
static int wdt_channel_id = -1;
static bool watchdog_initialized = false;
static bool watchdog_enabled = false;

static int watchdog_get_info(uint32_t *min_timeout_ms, uint32_t *max_timeout_ms)
{
    if (!device_is_ready(wdt_dev)) return -ENODEV;
    if (!min_timeout_ms || !max_timeout_ms) return -EINVAL;
    *min_timeout_ms = 15;
    *max_timeout_ms = 32000;
    return 0;
}

int watchdog_init(void)
{
    if (!device_is_ready(wdt_dev)) {
        LOG_ERR("WD: NOT READY");
        return -ENODEV;
    }

    if (watchdog_initialized) {
        LOG_DBG("WD: Already initialized");
        return -EALREADY;
    }

    uint32_t min_timeout, max_timeout;
    int ret = watchdog_get_info(&min_timeout, &max_timeout);
    if (ret != 0) {
        LOG_ERR("WD: Get info failed: %d", ret);
        return ret;
    }

    if (terminal_info.runtime.watchdog_settings.timeout_ms < min_timeout || 
        terminal_info.runtime.watchdog_settings.timeout_ms > max_timeout) {
        LOG_ERR("WD: Invalid timeout: %d ms", terminal_info.runtime.watchdog_settings.timeout_ms);
        return -EINVAL;
    }

    struct wdt_timeout_cfg wdt_config = {
        .window = {
            .min = 0,
            .max = terminal_info.runtime.watchdog_settings.timeout_ms
        },
        .callback = NULL,
        .flags = WDT_FLAG_RESET_SOC
    };

    if (terminal_info.runtime.watchdog_settings.enable_interrupt) {
        wdt_config.flags |= WDT_FLAG_RESET_SOC;
    }

    wdt_channel_id = wdt_install_timeout(wdt_dev, &wdt_config);
    if (wdt_channel_id < 0) {
        LOG_ERR("WD: Install timeout failed: %d", wdt_channel_id);
        return wdt_channel_id;
    }

    watchdog_initialized = true;
    LOG_INF("WD: OK (%d ms)", terminal_info.runtime.watchdog_settings.timeout_ms);
    return 0;
}

int watchdog_enable(void)
{
    if (!watchdog_initialized) {
        LOG_ERR("WD: Not initialized");
        return -ENOTSUP;
    }

    if (watchdog_enabled) {
        return 0;
    }

    int ret = wdt_setup(wdt_dev, 0);
    if (ret != 0) {
        LOG_ERR("WD: Setup failed: %d", ret);
        return ret;
    }

    watchdog_enabled = true;
    LOG_INF("WD: Enabled");
    return 0;
}

int watchdog_disable(void)
{
    if (!watchdog_initialized) {
        LOG_ERR("WD: Not initialized");
        return -ENOTSUP;
    }

    if (!watchdog_enabled) {
        return 0;
    }

    int ret = wdt_disable(wdt_dev);
    if (ret != 0) {
        LOG_ERR("WD: Disable failed: %d", ret);
        return ret;
    }

    watchdog_enabled = false;
    LOG_INF("WD: Disabled");
    return 0;
}

int watchdog_feed(void)
{
    if (!watchdog_initialized || !watchdog_enabled) {
        return -ENOTSUP;
    }

    int ret = wdt_feed(wdt_dev, wdt_channel_id);
    if (ret != 0) {
        LOG_ERR("WD: Feed failed: %d", ret);
        return ret;
    }

    return 0;
}

bool watchdog_is_supported(void)
{
    return device_is_ready(wdt_dev);
}
