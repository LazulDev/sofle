#pragma once

#include <stdbool.h>
#include <lvgl.h>

enum view { BONGO, LUNA, NUMBER, GAUGE, GRAPH, VIEW_COUNT };
enum scene { CRYSTAL, CAT, HEAD, ASTRONAUT, PIKACHU, LOGO, SCENE_COUNT };

struct left_display_state {
    enum view view;
    unsigned wpm, goal, battery, profile;
    bool ble, connected;
    const char *layer;
};

struct right_display_state {
    enum scene scene;
    unsigned battery, notice;
};

struct left_display_state left_display_read(void);
struct right_display_state right_display_read(void);
lv_obj_t *left_display_create(void);
lv_obj_t *right_display_create(void);
