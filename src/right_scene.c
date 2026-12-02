#include <stdio.h>
#include "display_message.h"
#include "display_views.h"
#include "mono_screen.h"
#include "art/crystal.h"
#include "art/cat.h"
#include "art/head.h"
#include "art/spaceman.h"
#include "art/pokemon.h"
#include "art/lazul_gem.h"

static struct mono_screen panel;
static const struct {
    const struct sprite *art;
    unsigned interval;
} scenes[SCENE_COUNT] = {
    [CRYSTAL] = {&crystal, 60}, [CAT] = {&cat, 120},
    [HEAD] = {&head, 100}, [ASTRONAUT] = {&spaceman, 100},
    [PIKACHU] = {&pokemon, 100}, [LOGO] = {&lazul_gem, 100},
};

static void refresh_scene(lv_timer_t *timer) {
    (void)timer;
    static uint32_t started, notice_started;
    static enum scene previous = SCENE_COUNT;
    static char notice[20];
    struct right_display_state state = right_display_read();
    unsigned scene = state.scene;
    uint32_t now = lv_tick_get();
    bool changed = scene != previous;
    if (changed) {
        previous = scene;
        started = now;
    }
    if (state.notice) {
        unsigned arg = state.notice & 255;
        switch (state.notice >> 8) {
        case RGB_CHANGE: snprintf(notice, sizeof(notice), "Ajuste RGB"); break;
        case BT_PROFILE: snprintf(notice, sizeof(notice), "BT %u", arg); break;
        case OUTPUT: snprintf(notice, sizeof(notice), "%s", arg ? "BLE" : "USB"); break;
        case DISPLAY_MSG_CAPS_LOCK: snprintf(notice, sizeof(notice), "Caps %s", arg ? "ON" : "OFF"); break;
        }
        notice_started = now;
    }
    const struct sprite *art = scenes[scene].art;
    unsigned frame = (now - started) / scenes[scene].interval % art->frames;
    bool show_notice = notice[0] && now - notice_started < 1600;
    static unsigned last_frame, last_battery;
    static bool had_notice, last_usb_powered;
    static enum display_signal last_signal;
    if (!changed && frame == last_frame && state.battery == last_battery &&
        state.usb_powered == last_usb_powered && state.signal == last_signal && !state.notice && had_notice == show_notice) return;
    last_frame = frame;
    last_battery = state.battery;
    last_usb_powered = state.usb_powered;
    had_notice = show_notice;
    last_signal = state.signal;
    clear_panel(&panel);
    draw_signal(&panel, state.signal);
    draw_battery(&panel, state.battery, state.usb_powered);
    int center_y = scene == LOGO ? 68 : 94;
    sprite_draw(&panel, art, frame, (VIEW_W - art->width) / 2, center_y - art->height / 2);
    if (scene == LOGO) {
        centered(&panel, 104, "LAZUL", 2);
        centered(&panel, 125, "D E V", 1);
    }
    if (show_notice) centered(&panel, 147, notice, 1);
    lv_obj_invalidate(panel.image);
}

lv_obj_t *right_display_create(void) {
    lv_obj_t *root = mono_create(&panel);
    refresh_scene(NULL);
    lv_timer_create(refresh_scene, 20, NULL);
    return root;
}
