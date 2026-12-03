#define DT_DRV_COMPAT lazul_display_scene

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include "display_message.h"

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <lvgl.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/battery.h>
#include <zmk/rgb_underglow.h>
#include <hal/nrf_power.h>
#include <zmk/events/split_peripheral_status_changed.h>

#include "display_views.h"

static atomic_t scene_index, host_caps_lock, host_signal, host_distribution;

static int display_link_changed(const zmk_event_t *event) {
    if (!as_zmk_split_peripheral_status_changed(event)->connected) {
        atomic_set(&host_signal, SIG_UNKNOWN);
        atomic_set(&host_caps_lock, false);
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(display_link, display_link_changed);
ZMK_SUBSCRIPTION(display_link, zmk_split_peripheral_status_changed);

struct right_display_state right_display_read(void) {
    bool rgb_on = false;
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW)
    zmk_rgb_underglow_get_state(&rgb_on);
#endif
    return (struct right_display_state){
        .distribution = atomic_get(&host_distribution),
        .signal = atomic_get(&host_signal),
        .scene = atomic_get(&scene_index),
        .battery = zmk_battery_state_of_charge(),
        .usb_powered = nrf_power_usbregstatus_vbusdet_get(NRF_POWER),
        .caps_lock = atomic_get(&host_caps_lock),
        .rgb_on = rgb_on,
    };
}

lv_obj_t *zmk_display_status_screen(void) {
    return right_display_create();
}
#endif

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if (binding->param1 == NEXT_SCENE) {
        atomic_set(&scene_index, (atomic_get(&scene_index) + 1) % SCENE_COUNT);
    } else if (binding->param1 == SIG_UPDATE) {
        atomic_set(&host_signal, binding->param2);
    } else if (binding->param1 == DISPLAY_MSG_CAPS_LOCK || binding->param1 == CAPS_SYNC) {
        atomic_set(&host_caps_lock, !!binding->param2);
    } else if (binding->param1 == DISTRIBUTION_SYNC && binding->param2 < DIST_COUNT) {
        atomic_set(&host_distribution, binding->param2);
    }
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}
static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}
static const struct behavior_driver_api driver = {
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
    .binding_pressed = press, .binding_released = release,
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &driver);
