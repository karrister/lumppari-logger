#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "flash_storage.h"

#include "watchdog.h"

#define SENSORS_STACK_SIZE 1024
#define SENSORS_PRIORITY   5

static const struct device *const ds18b20 =
    DEVICE_DT_GET(DT_NODELABEL(ds18b20));

static uint32_t get_timestamp(void)
{
    return (uint32_t)(k_uptime_get() / 1000);
}

static void sensors_thread(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    int ret = watchdog_init();

    if (ret < 0) {
        printk("Watchdog init failed: %d\n", ret);
        return;
    }

    ret = flash_storage_init();

    if (ret != 0) {
        printk("Flash storage init failed: %d\n", ret);
        return;
    }

    struct log_entry boot_entry = {
        .timestamp = 0,
        .data = 0x123456,
        .event_type = LOG_EVENT_BOOT,
    };

    ret = flash_storage_write(&boot_entry);

    if (ret != 0) {
        printk("Failed to write boot entry: %d\n", ret);
        return;
    }

    printk("Boot entry written\n");

    if (!device_is_ready(ds18b20)) {
        printk("DS18B20 driver not ready\n");
        return;
    }

    boot_entry.data = 0x987654;
    ret = flash_storage_write(&boot_entry);

    if (ret != 0) {
        printk("Failed to write boot entry2: %d\n", ret);
        return;
    }

    printk("Boot entry num2 written\n");


    while (true) {
        struct sensor_value temp;
        int rc = sensor_sample_fetch(ds18b20);

        if (rc == 0) {
            rc = sensor_channel_get(ds18b20, SENSOR_CHAN_AMBIENT_TEMP, &temp);
        }

        if (rc == 0) {
            int mc = (int)(sensor_value_to_micro(&temp) / 1000);
            int magnitude = mc < 0 ? -mc : mc;

            printk("Temperature: %s%d.%03d C\n", mc < 0 ? "-" : "",
                   magnitude / 1000, magnitude % 1000);
        } else {
            printk("DS18B20 read failed: %d\n", rc);
        }

        int32_t temperature_mc =
            temp.val1 * 1000 + temp.val2 / 1000;

        struct log_entry temp_entry = {
            .timestamp = get_timestamp(),
            .data = (uint32_t)temperature_mc,
            .event_type = LOG_EVENT_TEMPERATURE,
        };

        ret = flash_storage_write(&temp_entry);

        if (ret != 0) {
            printk("Failed to store temperature: %d\n", ret);
        } else {
            printk("Temperature stored: %d mC\n", temperature_mc);
        }

        watchdog_feed();
        k_sleep(K_MINUTES(10));
    }
}

K_THREAD_DEFINE(sensors_tid, SENSORS_STACK_SIZE, sensors_thread,
                NULL, NULL, NULL, SENSORS_PRIORITY, 0, 0);