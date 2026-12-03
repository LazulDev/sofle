#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <lvgl.h>
#include "display_message.h"

enum { VIEW_W = 68, VIEW_H = 160, PANEL_W = VIEW_H, PANEL_H = VIEW_W, ROW_BYTES = PANEL_W / 8 };

struct sprite {
    uint8_t width, height, frames;
    const uint8_t *bits;
};

/* Indexed LVGL images store two RGBA palette entries before the pixel rows. */
struct mono_screen {
    uint8_t data[8 + ROW_BYTES * PANEL_H];
    lv_img_dsc_t descriptor;
    lv_obj_t *image;
};

static inline lv_obj_t *mono_create(struct mono_screen *panel) {
    lv_obj_t *root = lv_obj_create(NULL);
    /* Zephyr's MONO01 output maps LVGL white to black on the nice!view panel. */
    static const uint8_t palette[] = {255, 255, 255, 255, 0, 0, 0, 255};
    memcpy(panel->data, palette, sizeof(palette));
    panel->descriptor = (lv_img_dsc_t){
        .header = {.cf = LV_IMG_CF_INDEXED_1BIT, .w = PANEL_W, .h = PANEL_H},
        .data_size = sizeof(panel->data), .data = panel->data,
    };
    panel->image = lv_img_create(root);
    lv_img_set_src(panel->image, &panel->descriptor);
    lv_obj_center(panel->image);
    return root;
}

static inline void clear_panel(struct mono_screen *panel) {
    memset(panel->data + 8, 0, ROW_BYTES * PANEL_H);
}

static inline void pixel(struct mono_screen *p, int x, int y) {
    if ((unsigned)x >= VIEW_W || (unsigned)y >= VIEW_H) return;
    /* nice_view_gem places the physical top at the right edge of panel RAM. */
    unsigned column = PANEL_W - 1 - y;
    p->data[8 + x * ROW_BYTES + column / 8] |= 0x80 >> (column % 8);
}

static inline void line(struct mono_screen *p, int x, int y, int end_x, int end_y) {
    int dx = abs(end_x - x), dy = -abs(end_y - y);
    int sx = x < end_x ? 1 : -1, sy = y < end_y ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        pixel(p, x, y);
        if (x == end_x && y == end_y) break;
        int twice = 2 * error;
        if (twice >= dy) { error += dy; x += sx; }
        if (twice <= dx) { error += dx; y += sy; }
    }
}

static inline void sprite_draw_scaled(struct mono_screen *p, const struct sprite *s,
                                      unsigned frame, int x, int y, int scale_percent) {
    int stride = (s->width + 7) / 8;
    const uint8_t *bits = s->bits + frame % s->frames * stride * s->height;
    for (int j = 0; j < s->height; ++j) {
        int top = y + j * scale_percent / 100;
        int bottom = y + (j + 1) * scale_percent / 100;
        for (int i = 0; i < s->width; ++i) {
            if (!(bits[j * stride + i / 8] & (0x80 >> (i % 8)))) continue;
            int left = x + i * scale_percent / 100;
            int right = x + (i + 1) * scale_percent / 100;
            for (int py = top; py < bottom; ++py)
                for (int px = left; px < right; ++px)
                    pixel(p, px, py);
        }
    }
}

static inline void sprite_draw(struct mono_screen *p, const struct sprite *s,
                               unsigned frame, int x, int y) {
    sprite_draw_scaled(p, s, frame, x, y, 100);
}

/* Five columns per glyph, low bit at the top. */
static inline void lettering(struct mono_screen *p, int x, int y, const char *s, int scale) {
    static const char keys[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ%+-/";
    static const uint8_t glyph[][5] = {
        {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
        {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
        {54,73,73,73,54},{6,73,73,41,30},{126,9,9,9,126},{127,73,73,73,54},
        {62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},
        {62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},
        {127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},
        {62,65,65,65,62},{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},
        {38,73,73,73,50},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},
        {63,64,56,64,63},{99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67},
        {99,19,8,100,99},{8,8,62,8,8},{8,8,8,8,8},{32,16,8,4,2},
    };
    for (; *s && x < VIEW_W; ++s, x += 6 * scale) {
        char c = *s >= 'a' && *s <= 'z' ? *s - 'a' + 'A' : *s;
        const char *key = strchr(keys, c);
        if (!key) continue;
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 7; ++j)
                if (glyph[key - keys][i] & (1 << j))
                    for (int a = 0; a < scale; ++a)
                        for (int b = 0; b < scale; ++b)
                            pixel(p, x + i * scale + a, y + j * scale + b);
    }
}

static inline void centered(struct mono_screen *panel, int y, const char *text, int scale) {
    int width = ((int)strlen(text) * 6 - 1) * scale;
    lettering(panel, (VIEW_W - width) / 2, y, text, scale);
}

#include "art/signal.h"

/* In nice_view_gem the first line is SIG followed by a reverse-video glyph. */
static inline void draw_signal(struct mono_screen *panel, enum display_signal signal) {
    lettering(panel, 6, 4, "SIG", 1);
    const struct sprite *icon;
    switch (signal) {
    case SIG_USB: icon = &sig_usb; break;
    case SIG_BT: icon = &sig_bt; break;
    case SIG_BT_OFFLINE: icon = &sig_bt_no_signal; break;
    case SIG_BT_OPEN: icon = &sig_bt_unbonded; break;
    default: lettering(panel, 47, 4, "-", 1); return;
    }
    const int left = 43, width = 24, height = 15;
    int x = left + (width - icon->width) / 2;
    int y = (height - icon->height) / 2;
    for (int row = 0; row < height; ++row)
        for (int col = left; col < left + width; ++col)
            if (row < y || row >= y + icon->height || col < x || col >= x + icon->width)
                pixel(panel, col, row);
    sprite_draw(panel, icon, 0, x, y);
}

static inline void draw_battery(struct mono_screen *panel, unsigned level, bool usb_powered) {
    /* The 5x9 bolt from nice_view_gem uses local USB power as the charge indication. */
    static const uint8_t pixels[] = {0x08, 0x10, 0x20, 0x40, 0xf8, 0x10, 0x20, 0x40, 0x80};
    static const struct sprite bolt = {5, 9, 1, pixels};
    char percent[5];
    snprintf(percent, sizeof(percent), "%u%%", level > 100 ? 100 : level);
    lettering(panel, 6, 22, "BAT", 1);
    int end = usb_powered ? 56 : 64;
    lettering(panel, end - ((int)strlen(percent) * 6 - 1), 22, percent, 1);
    if (usb_powered) sprite_draw(panel, &bolt, 0, 59, 21);
}
