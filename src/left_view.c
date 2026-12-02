#include <stdio.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include "display_views.h"

static lv_obj_t *status, *title, *drawing;
static uint8_t history[24];
static lv_point_t points[32];

static const lv_point_t bongo[] = {
    {0,29},{3,21},{7,16},{8,4},{15,11},{25,10},{32,3},{34,16},{39,21},
    {43,27},{40,29},{35,27},{32,23},{29,27},{18,27},{15,23},{12,28},{8,30},{0,29}
};
static const lv_point_t luna[] = {
    {0,19},{3,24},{8,23},{10,19},{20,18},{22,11},{21,4},{26,8},{30,3},
    {32,12},{38,15},{36,19},{30,20},{28,27},{30,30},{25,30},{23,25},
    {15,25},{12,30},{7,30},{9,24},{4,26},{0,19}
};

static void refresh(lv_timer_t *timer) {
    static uint32_t last_sample;
    static unsigned frame;
    struct left_display_state state = left_display_read();
    unsigned speed = state.wpm;
    unsigned goal = state.goal;
    char info[64];
    snprintf(info, sizeof(info), "%u%%  %s\nBT %u %s\n%s",
             state.battery, state.ble ? "BLE" : "USB",
             state.profile,
             state.connected ? "+" : "-", state.layer ? state.layer : "");
    lv_label_set_text(status, info);
    if (lv_tick_elaps(last_sample) >= 1000) {
        memmove(history, history + 1, sizeof(history) - 1);
        history[sizeof(history) - 1] = MIN(speed, goal);
        last_sample = lv_tick_get();
    }
    enum view current = state.view;
    static const char *const names[] = {"Bongo Cat", "Luna", "WPM", "Dial", "Historial"};
    lv_label_set_text_fmt(title, "%s\n%u WPM", names[current], speed);
    if (current == NUMBER) {
        lv_obj_add_flag(drawing, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_clear_flag(drawing, LV_OBJ_FLAG_HIDDEN);
    unsigned count;
    if (current == GRAPH) {
        count = ARRAY_SIZE(history);
        for (unsigned i = 0; i < count; i++) {
            points[i] = (lv_point_t){i * 3, 32 - history[i] * 30 / goal};
        }
    } else if (current == GAUGE) {
        static const lv_point_t arc[] = {{0,30},{2,20},{8,11},{18,4},{30,1},
                                         {42,4},{52,11},{58,20},{60,30}};
        memcpy(points, arc, sizeof(arc));
        unsigned level = MIN(speed, goal) * (ARRAY_SIZE(arc) - 1) / goal;
        points[ARRAY_SIZE(arc)] = (lv_point_t){30,30};
        points[ARRAY_SIZE(arc) + 1] = arc[level];
        count = ARRAY_SIZE(arc) + 2;
    } else {
        bool cat = current == BONGO;
        count = cat ? ARRAY_SIZE(bongo) : ARRAY_SIZE(luna);
        memcpy(points, cat ? bongo : luna, count * sizeof(*points));
        if (speed && (++frame / (speed < goal / 2 ? 2 : 1)) % 2) {
            if (cat) {
                for (int i = 9; i <= 11; i++) points[i].y -= 6;
            } else {
                for (int i = 14; i <= 16; i++) points[i].x += 4;
                for (int i = 18; i <= 20; i++) points[i].x -= 4;
            }
        }
    }
    lv_line_set_points(drawing, points, count);
    lv_obj_invalidate(drawing);
}

lv_obj_t *left_display_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    status = lv_label_create(screen);
    lv_obj_align(status, LV_ALIGN_TOP_MID, 0, 0);
    title = lv_label_create(screen);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, 0);
    drawing = lv_line_create(screen);
    lv_obj_set_style_line_width(drawing, 2, 0);
    lv_obj_align(drawing, LV_ALIGN_BOTTOM_MID, 0, -2);
    if (lv_disp_get_hor_res(NULL) > lv_disp_get_ver_res(NULL)) {
        lv_obj_align(status, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_align(title, LV_ALIGN_TOP_RIGHT, -1, 0);
        lv_obj_align(drawing, LV_ALIGN_BOTTOM_RIGHT, -1, -1);
    }
    refresh(NULL);
    lv_timer_create(refresh, 250, NULL);
    return screen;
}
