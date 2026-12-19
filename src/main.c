#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <zephyr/drivers/gpio.h>

#define LED_NODE DT_ALIAS(led0)
#define BLINK_LED_TID_STACK_SIZE (512)
#define START_LED_BLINK_TID_PRIORITY (4)
#define START_LED_BLINK_COUNT (10)
#define LED_ON_TIME_MS (200)
#define LED_OFF_TIME_MS (800)
#define LED_ON (1)
#define LED_OFF (0)

static const struct gpio_dt_spec led =
    GPIO_DT_SPEC_GET(LED_NODE, gpios);

int main(void)
{
    printk("Lumppari Logger started!\n");

    while (1) {
        // TODO - integrate with flash or just remove
        k_sleep(K_MINUTES(20));
        printk("Logger alive\n");
    }

    return 0;
}

static void blink_thread(void *a, void *b, void *c)
{
    if (!gpio_is_ready_dt(&led)) {
        return;
    }

    if (gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE) < 0) {
        return;
    }

    for (int i = 0; i < START_LED_BLINK_COUNT; i++) {
        // Turn on LED
        gpio_pin_set_dt(&led, LED_ON);
        k_msleep(LED_ON_TIME_MS);

        gpio_pin_set_dt(&led, LED_OFF);
        k_msleep(LED_OFF_TIME_MS);
    }

    while (1) {
        k_sleep(K_MINUTES(10));

        gpio_pin_set_dt(&led, LED_ON);
        k_msleep(LED_ON_TIME_MS);

        gpio_pin_set_dt(&led, LED_OFF);
        k_msleep(LED_OFF_TIME_MS);
    }

}

K_THREAD_DEFINE(blink_tid, BLINK_LED_TID_STACK_SIZE, blink_thread,
                NULL, NULL, NULL, START_LED_BLINK_TID_PRIORITY, 0, 0);
