#define DT_DRV_COMPAT lazul_display_scene

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include "display_message.h"

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <lvgl.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/battery.h>

enum scene { CRYSTAL, CAT, HEAD, ASTRONAUT, PIKACHU, LOGO, SCENE_COUNT };
static atomic_t scene_index, pending_notice;
static lv_obj_t *battery, *picture, *caption;
static lv_point_t points[40];

struct outline {
    const lv_point_t *points;
    size_t count;
};

static const lv_point_t crystal[] = {{20,0},{37,12},{32,31},{20,42},{7,30},{3,12},{20,0},
    {14,14},{20,42},{25,14},{20,0},{37,12},{25,14},{14,14},{3,12}};
static const lv_point_t cat[] = {{3,27},{4,4},{13,11},{25,11},{34,3},{36,26},{30,34},
    {20,37},{9,34},{3,27},{10,25},{14,22},{17,25},{20,27},{23,25},{26,22},{30,24}};
static const lv_point_t head[] = {{5,12},{18,2},{31,6},{37,16},{33,30},{23,41},{13,36},
    {6,25},{5,12},{19,16},{31,6},{28,18},{37,16},{28,18},{24,26},{19,16},{16,23},
    {11,18},{19,16},{24,26},{20,28},{16,27},{20,32},{26,31},{23,41}};
static const lv_point_t astronaut[] = {{6,37},{6,28},{11,23},{6,18},{6,10},{12,3},{25,2},
    {32,8},{34,17},{29,23},{35,29},{35,37},{28,37},{26,32},{26,41},{20,41},
    {19,35},{17,41},{11,41},{12,31},{6,37},{11,23},{28,23},{30,15},{29,10},
    {12,10},{10,15},{12,19},{27,19}};
static const lv_point_t pikachu[] = {{1,1},{5,15},{10,20},{7,28},{9,34},{17,38},{28,37},
    {35,31},{33,22},{28,18},{38,2},{30,6},{24,14},{15,14},{8,6},{1,1},{5,9},{9,6}};
static const lv_point_t logo[] = {{2,3},{8,3},{8,30},{17,30},{17,10},{25,10},{36,18},
    {36,30},{26,39},{2,39},{2,3}};
#define OUTLINE(name) {name, ARRAY_SIZE(name)}
static const struct outline scenes[] = {
    OUTLINE(crystal), OUTLINE(cat), OUTLINE(head), OUTLINE(astronaut), OUTLINE(pikachu), OUTLINE(logo)
};
static const char *const titles[] = {"Cristal", "Gato", "Cabeza 3D", "Astronauta", "Pikachu", "LazulDev"};

static void refresh_scene(lv_timer_t *timer) {
    static uint32_t notice_started;
    static bool showing_notice;
    unsigned scene = atomic_get(&scene_index);
    unsigned frame = lv_tick_get() / 250;
    const struct outline *shape = &scenes[scene];
    static const int widths[] = {16,13,9,5,0,-5,-9,-13,-16,-13,-9,-5,0,5,9,13};
    for (size_t i = 0; i < shape->count; i++) {
        points[i] = shape->points[i];
        if (scene == CRYSTAL || scene == HEAD) {
            points[i].x = 20 + (points[i].x - 20) * widths[frame % ARRAY_SIZE(widths)] / 16;
        }
    }
    lv_line_set_points(picture, points, shape->count);
    lv_obj_align(picture, LV_ALIGN_CENTER, 0, scene == ASTRONAUT ? frame % 5 : 0);
    lv_obj_invalidate(picture);
    lv_label_set_text_fmt(battery, "%u%%", (unsigned)zmk_battery_state_of_charge());
    unsigned notice = atomic_set(&pending_notice, 0);
    if (notice) {
        unsigned arg = notice & 255;
        switch (notice >> 8) {
        case RGB_CHANGE: lv_label_set_text(caption, "Ajuste RGB"); break;
        case BT_PROFILE: lv_label_set_text_fmt(caption, "BT %u", arg); break;
        case OUTPUT: lv_label_set_text(caption, arg ? "BLE" : "USB"); break;
        case DISPLAY_MSG_CAPS_LOCK: lv_label_set_text(caption, arg ? "Caps ON" : "Caps OFF"); break;
        }
        notice_started = lv_tick_get();
        showing_notice = true;
    }
    if (!showing_notice || lv_tick_elaps(notice_started) >= 1600) {
        showing_notice = false;
        lv_label_set_text(caption, titles[scene]);
    }
}

lv_obj_t *__wrap_zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    battery = lv_label_create(screen);
    lv_obj_align(battery, LV_ALIGN_TOP_MID, 0, 0);
    caption = lv_label_create(screen);
    lv_obj_align(caption, LV_ALIGN_BOTTOM_MID, 0, -2);
    picture = lv_line_create(screen);
    lv_obj_set_style_line_width(picture, 2, 0);
    refresh_scene(NULL);
    lv_timer_create(refresh_scene, 250, NULL);
    return screen;
}
#endif

static int press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if (binding->param1 == NEXT_SCENE) {
        atomic_set(&scene_index, (atomic_get(&scene_index) + 1) % SCENE_COUNT);
    } else {
        atomic_set(&pending_notice, (binding->param1 << 8) | binding->param2);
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
