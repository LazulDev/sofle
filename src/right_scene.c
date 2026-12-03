#include "display_views.h"
#include "mono_screen.h"
#include "art/crystal.h"
#include "art/cat.h"
#include "art/head.h"
#include "art/spaceman.h"
#include "art/pokemon.h"
#include "art/lazul_logo.h"

static struct mono_screen panel;
static const struct {
    const struct sprite *art;
    unsigned interval;
} scenes[SCENE_COUNT] = {
    [CRYSTAL] = {&crystal, 60}, [CAT] = {&cat, 120},
    [HEAD] = {&head, 100}, [ASTRONAUT] = {&spaceman, 100},
    [PIKACHU] = {&pokemon, 100}, [LOGO] = {.interval = 530},
};

/* White tile with a cutout A and an outlined LED, both 11 by 11 pixels. */
static const uint8_t caps_pixels[] = {
    0x7f, 0xc0, 0xff, 0xe0, 0xf1, 0xe0, 0xee, 0xe0, 0xee, 0xe0, 0xe0, 0xe0,
    0xee, 0xe0, 0xee, 0xe0, 0xee, 0xe0, 0xff, 0xe0, 0x7f, 0xc0,
};
static const uint8_t rgb_pixels[] = {
    0x04, 0x00, 0x44, 0x40, 0x20, 0x80, 0x00, 0x00, 0x0e, 0x00, 0x11, 0x00,
    0x11, 0x00, 0x11, 0x00, 0x3f, 0x80, 0x0a, 0x00, 0x0a, 0x00,
};
static const struct sprite caps_icon = {11, 11, 1, caps_pixels};
static const struct sprite rgb_icon = {11, 11, 1, rgb_pixels};

static const char *const distribution_names[DIST_COUNT] = {
    [DIST_ISO] = "ISO", [DIST_COLEMAK] = "COLEMAK", [DIST_DVRAK] = "DVRAK",
};

static void refresh_scene(lv_timer_t *timer) {
    (void)timer;
    static uint32_t started;
    static enum scene previous = SCENE_COUNT;
    struct right_display_state state = right_display_read();
    unsigned scene = state.scene;
    uint32_t now = lv_tick_get();
    bool changed = scene != previous;
    if (changed) {
        previous = scene;
        started = now;
    }
    const struct sprite *art = scenes[scene].art;
    unsigned frames = scene == LOGO ? 2 : art->frames;
    unsigned frame = (now - started) / scenes[scene].interval % frames;
    static unsigned last_frame, last_battery;
    static bool last_usb_powered, last_caps_lock, last_rgb_on;
    static enum display_signal last_signal;
    static enum write_distribution last_distribution;
    if (!changed && frame == last_frame && state.battery == last_battery &&
        state.usb_powered == last_usb_powered && state.signal == last_signal &&
        state.caps_lock == last_caps_lock && state.rgb_on == last_rgb_on &&
        state.distribution == last_distribution) return;
    last_frame = frame;
    last_battery = state.battery;
    last_usb_powered = state.usb_powered;
    last_caps_lock = state.caps_lock;
    last_rgb_on = state.rgb_on;
    last_signal = state.signal;
    last_distribution = state.distribution;
    clear_panel(&panel);
    draw_signal(&panel, state.signal);
    draw_battery(&panel, state.battery, state.usb_powered);
    lettering(&panel, 6, 40, distribution_names[state.distribution], 1);
    if (scene == LOGO) {
        draw_lazul_logo(&panel, 94 - LAZUL_LOGO_HEIGHT / 2, frame == 0);
    } else {
        sprite_draw(&panel, art, frame, (VIEW_W - art->width) / 2, 94 - art->height / 2);
    }
    if (state.caps_lock) sprite_draw(&panel, &caps_icon, 0, 18, 144);
    if (state.rgb_on) sprite_draw(&panel, &rgb_icon, 0, 40, 144);
    lv_obj_invalidate(panel.image);
}

lv_obj_t *right_display_create(void) {
    lv_obj_t *root = mono_create(&panel);
    refresh_scene(NULL);
    lv_timer_create(refresh_scene, 20, NULL);
    return root;
}
