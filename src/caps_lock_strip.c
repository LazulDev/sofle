/* Passes the underglow pixels through and paints the Caps Lock LED white. */
#define DT_DRV_COMPAT lazul_caps_lock_strip

#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <zmk/hid_indicators.h>
#include <zmk/rgb_underglow.h>

#define STRIP_NODE DT_INST_PHANDLE(0, led_strip)
#define NUM_PIXELS DT_INST_PROP(0, chain_length)
#define CAPS_LOCK_INDEX DT_INST_PROP(0, caps_lock_index)
#define WHITE_LEVEL 100

BUILD_ASSERT(NUM_PIXELS == DT_PROP(STRIP_NODE, chain_length),
             "chain-length must match the wrapped strip");
BUILD_ASSERT(CAPS_LOCK_INDEX < NUM_PIXELS, "caps-lock-index is out of range");

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);

static bool caps_lock_lit(void) {
    bool rgb_on = false;

    /* Turning the RGB off sends a final black frame, which must stay black. */
    zmk_rgb_underglow_get_state(&rgb_on);
    return rgb_on && (zmk_hid_indicators_get_current_profile() & BIT(1));
}

static int caps_lock_strip_update_rgb(const struct device *dev, struct led_rgb *pixels,
                                      size_t num_pixels) {
    if (num_pixels > CAPS_LOCK_INDEX && caps_lock_lit()) {
        pixels[CAPS_LOCK_INDEX] =
            (struct led_rgb){.r = WHITE_LEVEL, .g = WHITE_LEVEL, .b = WHITE_LEVEL};
    }

    return led_strip_update_rgb(strip, pixels, num_pixels);
}

static int caps_lock_strip_update_channels(const struct device *dev, uint8_t *channels,
                                           size_t num_channels) {
    return led_strip_update_channels(strip, channels, num_channels);
}

static const struct led_strip_driver_api caps_lock_strip_api = {
    .update_rgb = caps_lock_strip_update_rgb,
    .update_channels = caps_lock_strip_update_channels,
};

DEVICE_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_LED_STRIP_INIT_PRIORITY,
                      &caps_lock_strip_api);
