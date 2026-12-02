#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>

#define PANEL DT_CHOSEN(zephyr_display)
#define WIDTH DT_PROP(PANEL, width)
#define HEIGHT DT_PROP(PANEL, height)
BUILD_ASSERT(WIDTH == 160 && HEIGHT == 68);

static uint8_t pixels[HEIGHT][WIDTH / 8];

static void capabilities(const struct device *dev, struct display_capabilities *caps) {
    *caps = (struct display_capabilities){
        .x_resolution = WIDTH, .y_resolution = HEIGHT,
        .current_pixel_format = PIXEL_FORMAT_MONO01,
        .supported_pixel_formats = PIXEL_FORMAT_MONO01,
        .screen_info = SCREEN_INFO_X_ALIGNMENT_WIDTH,
    };
}

static int write_rows(const struct device *dev, uint16_t x, uint16_t y,
                      const struct display_buffer_descriptor *desc, const void *buf) {
    size_t bytes = desc->height * sizeof(pixels[0]);
    /* The LS0xx accepts complete rows, packed horizontally with the LSB first. */
    __ASSERT_NO_MSG(x == 0 && desc->width == WIDTH && desc->pitch == WIDTH &&
                    y + desc->height <= HEIGHT && desc->buf_size >= bytes);
    memcpy(pixels[y], buf, bytes);
    return 0;
}

static void *framebuffer(const struct device *dev) {
    return pixels;
}

static const struct display_driver_api api = {
    .get_capabilities = capabilities, .write = write_rows, .get_framebuffer = framebuffer,
};

DEVICE_DT_DEFINE(PANEL, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY, &api);
