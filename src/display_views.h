#pragma once

#include <stdbool.h>
#include <lvgl.h>
#include "display_message.h"

#define SOFLE_WPM_GOAL 50

enum view { BONGO, LUNA, NUMBER, GAUGE, GRAPH, VIEW_COUNT };
enum scene { CRYSTAL, CAT, HEAD, ASTRONAUT, PIKACHU, LOGO, SCENE_COUNT };

struct left_display_state {
    enum view view;
    unsigned wpm, goal, battery, profile, profile_count;
    bool usb_powered;
    enum display_signal signal;
    const char *layer;
};

struct right_display_state {
    enum write_distribution distribution;
    enum scene scene;
    unsigned battery;
    bool usb_powered, caps_lock, rgb_on;
    enum display_signal signal;
};

struct left_display_state left_display_read(void);
struct right_display_state right_display_read(void);
lv_obj_t *left_display_create(void);
lv_obj_t *right_display_create(void);
