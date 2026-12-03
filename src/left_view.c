#include <stdio.h>
#include "display_views.h"
#include "mono_screen.h"
#include "art/bongo_rest.h"
#include "art/bongo_tap.h"
#include "art/bongo_fast.h"
#include "art/more_sit.h"
#include "art/more_walk.h"
#include "art/more_run.h"

enum { GRAPH_TOP = 65, GRAPH_BOTTOM = 97 };

static struct mono_screen panel;
static uint8_t history[24];
static uint32_t last_sample;

static void draw_gauge(unsigned value, unsigned goal) {
    static const int8_t rim[][2] = {
        {-32,0},{-31,-8},{-28,-16},{-23,-23},{-16,-28},{-8,-31},{0,-32},
        {8,-31},{16,-28},{23,-23},{28,-16},{31,-8},{32,0},
    };
    const int cy = 57, radius = 14;
    const int cx = VIEW_W / 2;
    int previous_x = cx - radius, previous_y = cy;
    for (unsigned i = 0; i < sizeof(rim) / sizeof(rim[0]); ++i) {
        int x = rim[i][0] * radius / 32;
        int y = rim[i][1] * radius / 32;
        line(&panel, previous_x, previous_y, cx + x, cy + y);
        if (i % 2 == 0) line(&panel, cx + x, cy + y, cx + x * 7 / 8, cy + y * 7 / 8);
        previous_x = cx + x;
        previous_y = cy + y;
    }
    unsigned position = value * 12;
    unsigned i = position / goal, fraction = position % goal;
    int x = rim[i][0], y = rim[i][1];
    if (i < 12) {
        x += (rim[i+1][0] - x) * (int)fraction / (int)goal;
        y += (rim[i+1][1] - y) * (int)fraction / (int)goal;
    }
    line(&panel, cx, cy, cx + x * radius / 40, cy + y * radius / 40);
    line(&panel, cx - 2, cy, cx + 2, cy);
}

/* Keep the same seven-pixel spacing as Gems for the usual single row. */
static void draw_profiles(unsigned count, unsigned selected) {
    const int diameter = count <= 9 ? 5 : 3;
    const int step = diameter + (count <= 9 ? 2 : 1);
    const unsigned columns = (VIEW_W + step - diameter) / step;
    const unsigned rows = (count + columns - 1) / columns;
    for (unsigned i = 0; i < count; ++i) {
        unsigned row = i / columns;
        unsigned remaining = count - row * columns;
        int in_row = remaining < columns ? remaining : columns;
        int x = (VIEW_W - (in_row - 1) * step - diameter) / 2 + (int)(i % columns) * step;
        int y = 137 - (int)(rows - row - 1) * step;
        int radius = diameter / 2;
        for (int dy = -radius; dy <= radius; ++dy) {
            int half = abs(dy) == radius ? radius - 1 : radius;
            pixel(&panel, x + radius - half, y + radius + dy);
            pixel(&panel, x + radius + half, y + radius + dy);
            if (i == selected || abs(dy) == radius)
                line(&panel, x + radius - half, y + radius + dy,
                     x + radius + half, y + radius + dy);
        }
    }
}

static void refresh(lv_timer_t *timer) {
    (void)timer;
    struct left_display_state state = left_display_read();
    unsigned goal = state.goal ? state.goal : 1;
    unsigned value = state.wpm < goal ? state.wpm : goal;
    uint32_t now = lv_tick_get();
    if (now - last_sample >= 1000) {
        memmove(history, history + 1, sizeof(history) - 1);
        history[sizeof(history) - 1] = value * (GRAPH_BOTTOM - GRAPH_TOP) / goal;
        last_sample = now;
    }
    clear_panel(&panel);
    char text[24];
    draw_signal(&panel, state.signal);
    draw_battery(&panel, state.battery, state.usb_powered);

    snprintf(text, sizeof(text), "%u", state.wpm);
    if (state.view == NUMBER) {
        int scale = strlen(text) > 2 ? 3 : 4;
        centered(&panel, 62, text, scale);
        centered(&panel, 100, "WPM", 1);
    } else {
        lettering(&panel, 4, 105, "WPM", 1);
        lettering(&panel, VIEW_W - 4 - ((int)strlen(text) * 6 - 1), 105, text, 1);
        if (state.view == GRAPH) {
            draw_gauge(value, goal);
            const int left = 4, right = 64;
            for (int y = GRAPH_TOP; y <= GRAPH_BOTTOM; y += 8)
                for (int x = left; x <= right; x += 2) pixel(&panel, x, y);
            for (int x = left; x <= right; x += 10)
                for (int y = GRAPH_TOP; y <= GRAPH_BOTTOM; y += 2) pixel(&panel, x, y);
            const int step_count = sizeof(history) - 1;
            for (int i = 1; i <= step_count; ++i) {
                int previous_x = left + (right - left) * (i - 1) / step_count;
                int x = left + (right - left) * i / step_count;
                int previous_y = GRAPH_BOTTOM - history[i - 1];
                int y = GRAPH_BOTTOM - history[i];
                line(&panel, previous_x, previous_y, x, y);
                /* Offset across the segment so steep sections also get a second pixel. */
                if (abs(y - previous_y) > x - previous_x) {
                    line(&panel, previous_x - 1, previous_y, x - 1, y);
                } else {
                    int offset = previous_y == GRAPH_TOP || y == GRAPH_TOP ? 1 : -1;
                    line(&panel, previous_x, previous_y + offset, x, y + offset);
                }
            }
        } else {
            const struct sprite *pet;
            unsigned interval;
            int scale_percent;
            if (state.view == BONGO) {
                pet = state.wpm < 5 ? &bongo_rest : state.wpm < 70 ? &bongo_tap : &bongo_fast;
                interval = state.wpm < 30 ? 1000 : state.wpm < 70 ? 250 : 100;
                scale_percent = 120;
            } else {
                pet = state.wpm < 15 ? &more_sit : state.wpm < 70 ? &more_walk : &more_run;
                interval = state.wpm < 15 ? 480 : 100;
                scale_percent = 200;
            }
            int width = pet->width * scale_percent / 100;
            int height = pet->height * scale_percent / 100;
            sprite_draw_scaled(&panel, pet, now / interval, (VIEW_W - width) / 2,
                               76 - height / 2, scale_percent);
        }
    }
    draw_profiles(state.profile_count, state.profile);
    snprintf(text, sizeof(text), "%.11s", state.layer ? state.layer : "");
    centered(&panel, VIEW_H - 9, text, 1);
    lv_obj_invalidate(panel.image);
}

lv_obj_t *left_display_create(void) {
    lv_obj_t *root = mono_create(&panel);
    refresh(NULL);
    lv_timer_create(refresh, 100, NULL);
    return root;
}
