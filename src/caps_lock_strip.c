/*
 * Paints the Caps Lock LED white. With the RGB on, it changes that pixel in the
 * underglow frames. With the RGB off, it powers the strip only while Caps Lock is on.
 */
#define DT_DRV_COMPAT lazul_caps_lock_strip

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <drivers/ext_power.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/rgb_underglow.h>
#include <zmk/usb.h>
#include <zmk/workqueue.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#define STRIP_NODE DT_INST_PHANDLE(0, led_strip)
#define NUM_PIXELS DT_INST_PROP(0, chain_length)
#define CAPS_LOCK_INDEX DT_INST_PROP(0, caps_lock_index)
#define EXT_POWER_NODE DT_INST(0, zmk_ext_power_generic)
#define WHITE_LEVEL 100
#define SETTLE_MS 50

BUILD_ASSERT(NUM_PIXELS == DT_PROP(STRIP_NODE, chain_length),
             "chain-length must match the wrapped strip");
BUILD_ASSERT(CAPS_LOCK_INDEX < NUM_PIXELS, "caps-lock-index is out of range");

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
static const struct device *const ext_power = DEVICE_DT_GET(EXT_POWER_NODE);

/*
 * Drive the supply pin directly. ext_power_enable() would save its state, and a
 * restart with Caps Lock on would then leave the strip powered for good.
 */
static const struct gpio_dt_spec supply = GPIO_DT_SPEC_GET(EXT_POWER_NODE, control_gpios);

/* True while this file, and not the underglow, powers the strip. */
static bool powered;

static void refresh(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(refresh_work, refresh);

static bool rgb_is_on(void) {
    bool on = false;

    zmk_rgb_underglow_get_state(&on);
    return on;
}

static bool caps_lock_on(void) {
    /* The last indicator state survives a disconnection, so ignore it without a host. */
    const bool connected = zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB
                               ? zmk_usb_is_hid_ready()
                               : zmk_ble_active_profile_is_connected();

    return connected && (zmk_hid_indicators_get_current_profile() & BIT(1));
}

static void paint(bool lit) {
    struct led_rgb pixels[NUM_PIXELS] = {0};

    if (lit) {
        pixels[CAPS_LOCK_INDEX] =
            (struct led_rgb){.r = WHITE_LEVEL, .g = WHITE_LEVEL, .b = WHITE_LEVEL};
    }

    int err = led_strip_update_rgb(strip, pixels, NUM_PIXELS);
    if (err < 0) {
        LOG_ERR("Failed to update the Caps Lock LED (%d)", err);
    }
}

static void schedule_refresh(k_timeout_t delay) {
    /* The underglow uses this queue too, so the strip never gets two frames at once. */
    k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &refresh_work, delay);
}

static void refresh(struct k_work *work) {
    if (rgb_is_on()) {
        /* The underglow owns the strip and its supply, and draws the LED itself. */
        powered = false;
        return;
    }

    if (caps_lock_on()) {
        if (!powered) {
            gpio_pin_set_dt(&supply, 1);
            powered = true;
            schedule_refresh(K_MSEC(SETTLE_MS));
            return;
        }
        paint(true);
    } else if (powered) {
        paint(false);
        gpio_pin_set_dt(&supply, ext_power_get(ext_power) > 0);
        powered = false;
    }
}

static int caps_lock_strip_update_rgb(const struct device *dev, struct led_rgb *pixels,
                                      size_t num_pixels) {
    if (rgb_is_on()) {
        if (num_pixels > CAPS_LOCK_INDEX && caps_lock_on()) {
            pixels[CAPS_LOCK_INDEX] =
                (struct led_rgb){.r = WHITE_LEVEL, .g = WHITE_LEVEL, .b = WHITE_LEVEL};
        }
    } else {
        /* This is the black frame of an RGB that just turned off and cut the supply. */
        powered = false;
        schedule_refresh(K_NO_WAIT);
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

static int caps_lock_strip_listener(const zmk_event_t *event) {
    schedule_refresh(K_NO_WAIT);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(caps_lock_strip, caps_lock_strip_listener);
ZMK_SUBSCRIPTION(caps_lock_strip, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(caps_lock_strip, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(caps_lock_strip, zmk_usb_conn_state_changed);
