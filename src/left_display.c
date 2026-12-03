#include <stdio.h>
#include <string.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/atomic.h>
#include <lvgl.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/battery.h>
#include <hal/nrf_power.h>
#include <zmk/ble.h>
#include "display_message.h"
#include <zmk/keymap.h>
#include <zmk/wpm.h>

#define DT_DRV_COMPAT lazul_wpm_view

#include "display_views.h"

static atomic_t selected;
static int restore_view(const char *name, size_t len, settings_read_cb read, void *arg) {
    if (strcmp(name, "view") != 0) return -ENOENT;
    uint8_t saved;
    if (len != sizeof(saved)) return -EINVAL;
    int count = read(arg, &saved, sizeof(saved));
    if (count < 0) return count;
    if (count != sizeof(saved)) return -EINVAL;
    /* The former gauge (3) and graph (4) both restore to the graph. */
    const uint8_t legacy_graph = 4;
    if (saved == legacy_graph) saved = GRAPH;
    if (saved >= VIEW_COUNT) return -EINVAL;
    atomic_set(&selected, saved);
    return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(left_display, "left_display", NULL, restore_view, NULL, NULL);

static int cycle(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    uint8_t next = (atomic_get(&selected) + 1) % VIEW_COUNT;
    int err = settings_save_one("left_display/view", &next, sizeof(next));
    if (!err) atomic_set(&selected, next);
    return err;
}
static int release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    return 0;
}
static const struct behavior_driver_api view_driver = {
    .binding_pressed = cycle,
    .binding_released = release,
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &view_driver);

struct left_display_state left_display_read(void) {
    return (struct left_display_state){
        .view = atomic_get(&selected),
        .wpm = zmk_wpm_get_state(),
        .goal = SOFLE_WPM_GOAL,
        .battery = zmk_battery_state_of_charge(),
        .usb_powered = nrf_power_usbregstatus_vbusdet_get(NRF_POWER),
        .signal = display_current_signal(),
        .profile = zmk_ble_active_profile_index(),
        .profile_count = ZMK_BLE_PROFILE_COUNT,
        .layer = zmk_keymap_layer_name(zmk_keymap_highest_layer_active()),
    };
}

lv_obj_t *zmk_display_status_screen(void) {
    return left_display_create();
}
