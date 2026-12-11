#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define SENSORS_STACK_SIZE 1024
#define SENSORS_PRIORITY   5

static const struct device *const ds18b20 =
    DEVICE_DT_GET(DT_NODELABEL(ds18b20));

static void sensors_thread(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    if (!device_is_ready(ds18b20)) {
        printk("DS18B20 driver not ready\n");
        return;
    }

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

        k_sleep(K_SECONDS(10));
    }
}

K_THREAD_DEFINE(sensors_tid, SENSORS_STACK_SIZE, sensors_thread,
                NULL, NULL, NULL, SENSORS_PRIORITY, 0, 0);