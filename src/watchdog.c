#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include <errno.h>

#include "watchdog.h"

#define WATCHDOG_TIMEOUT_MS (15U * 60U * 1000U)

static const struct device *const wdt =
    DEVICE_DT_GET(DT_ALIAS(watchdog0));

static int channel_id = -1;

int watchdog_init(void)
{
    if (!device_is_ready(wdt)) {
        return -ENODEV;
    }

    struct wdt_timeout_cfg config = {
        .window.min = 0,
        .window.max = WATCHDOG_TIMEOUT_MS,
        .callback = NULL,
        .flags = WDT_FLAG_RESET_SOC,
    };

    int channel = wdt_install_timeout(wdt, &config);

    if (channel < 0) {
        return channel;
    }

    int ret = wdt_setup(wdt, 0);

    if (ret < 0) {
        return ret;
    }

    channel_id = channel;

    return 0;
}

int watchdog_feed(void)
{
    if (channel_id < 0) {
        return -EAGAIN;
    }

    return wdt_feed(wdt, channel_id);
}