#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include "display_views.h"

static struct left_display_state left = {
    .goal = SOFLE_WPM_GOAL, .battery = 84, .usb_powered = true, .profile = 1, .profile_count = 5,
    .signal = SIG_BT, .layer = "WRITE",
};
static struct right_display_state right = {
    .battery = 76, .signal = SIG_BT, .caps_lock = true, .rgb_on = true,
};

struct left_display_state left_display_read(void) { return left; }
struct right_display_state right_display_read(void) { return right; }

static void advance(unsigned ms) {
    int64_t deadline = k_uptime_get() + ms;
    while (k_uptime_get() < deadline) {
        k_msleep(10);
        lv_timer_handler();
    }
}

static void capture(const char *side, unsigned index) {
    const struct device *panel = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    lv_refr_now(NULL);
    const uint8_t *pixels = display_get_framebuffer(panel);
    printk("FRAME %s %u\n", side, index);
    for (int y = 0; y < 68; ++y) {
        for (int x = 0; x < 20; ++x) {
            printk("%02x", (unsigned)pixels[y * 20 + x]);
        }
        printk("\n");
    }
}

int main(void) {
    lv_scr_load(left_display_create());
    const uint8_t samples[] = {3,5,9,14,21,28,35,40,37,32,29,34,
                               42,47,39,31,26,22,30,36,41,33,28,32};
    for (size_t i = 0; i < ARRAY_SIZE(samples); ++i) {
        left.wpm = samples[i];
        advance(1000);
    }
    const enum display_signal signals[VIEW_COUNT] = {
        [BONGO] = SIG_BT, [LUNA] = SIG_BT_OPEN, [NUMBER] = SIG_BT_OFFLINE,
        [GAUGE] = SIG_USB, [GRAPH] = SIG_BT,
    };
    for (int i = 0; i < VIEW_COUNT; ++i) {
        left.view = i;
        left.signal = signals[i];
        advance(300);
        capture("left", i);
    }
    lv_scr_load(right_display_create());
    for (int i = 0; i < SCENE_COUNT; ++i) {
        right.scene = i;
        right.distribution = i % DIST_COUNT;
        /* Show the face and the Pokémon after their opening frames. */
        unsigned dwell = 300;
        if (i == HEAD) dwell = 600;
        if (i == PIKACHU) dwell = 1300;
        advance(dwell);
        capture("right", i);
    }
    printk("PREVIEWS COMPLETE\n");
    return 0;
}
