/* Lights the underglow LEDs one at a time to find where each one sits. */
#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>

#include <drivers/ext_power.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define STRIP DT_CHOSEN(zmk_underglow)
#define NUM_PIXELS DT_PROP(STRIP, chain_length)
#define TICK_MS 250
#define TICKS_PER_LED 8
#define LEVEL 100

static const struct device *const strip = DEVICE_DT_GET(STRIP);
static const struct device *const ext_power = DEVICE_DT_GET(DT_INST(0, zmk_ext_power_generic));

/* Red, yellow, green, cyan, blue, magenta, white. */
static const struct led_rgb colors[] = {
    {.r = LEVEL},
    {.r = LEVEL, .g = LEVEL},
    {.g = LEVEL},
    {.g = LEVEL, .b = LEVEL},
    {.b = LEVEL},
    {.r = LEVEL, .b = LEVEL},
    {.r = LEVEL, .g = LEVEL, .b = LEVEL},
};

static void led_test_tick(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(led_test_work, led_test_tick);

static void led_test_tick(struct k_work *work) {
    static uint32_t tick;
    /* The driver may overwrite this buffer, so rebuild it on every tick. */
    static struct led_rgb pixels[NUM_PIXELS];
    const uint32_t led = tick / TICKS_PER_LED;

    memset(pixels, 0, sizeof(pixels));
    if (led < ARRAY_SIZE(colors)) {
        pixels[led] = colors[led];
    } else if (tick % 2 == 0) {
        /* Unexpected extra LEDs blink red. Without them this is a dark pause. */
        pixels[led] = colors[0];
    }

    /* Saved settings can leave the LED supply off. */
    if (ext_power_get(ext_power) == 0) {
        ext_power_enable(ext_power);
    }

    int err = led_strip_update_rgb(strip, pixels, NUM_PIXELS);
    if (err < 0) {
        LOG_ERR("Failed to update the LED strip (%d)", err);
    }

    tick = (tick + 1) % (NUM_PIXELS * TICKS_PER_LED);
    k_work_schedule(&led_test_work, K_MSEC(TICK_MS));
}

static int led_test_init(void) {
    if (!device_is_ready(strip) || !device_is_ready(ext_power)) {
        LOG_ERR("LED strip or external power is not ready");
        return -ENODEV;
    }

    k_work_schedule(&led_test_work, K_SECONDS(2));
    return 0;
}

SYS_INIT(led_test_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
