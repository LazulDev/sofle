#pragma once

#include "../mono_screen.h"

enum { LAZUL_LOGO_HEIGHT = 69 };

static inline void draw_lazul_logo(struct mono_screen *panel, int top, bool show_caret) {
    /* White rectangles from the 68 x 69 SVG, in portrait panel coordinates. */
    static const struct {
        uint8_t x, y, width, height;
    } rectangles[] = {
        {4, 4, 14, 1}, {4, 4, 1, 14}, {50, 4, 14, 1}, {63, 4, 1, 14},
        {4, 64, 14, 1}, {4, 51, 1, 14}, {50, 64, 14, 1}, {63, 51, 1, 14},
        {32, 21, 5, 5}, {30, 26, 5, 5}, {28, 31, 5, 5}, {26, 36, 5, 5},
        {24, 41, 5, 5}, {27, 21, 5, 2}, {34, 19, 4, 2}, {36, 17, 4, 2},
        {21, 46, 18, 6}, {19, 48, 2, 4}, {35, 42, 4, 4},
    };
    for (size_t i = 0; i < sizeof(rectangles) / sizeof(rectangles[0]); ++i) {
        int x = rectangles[i].x;
        int y = top + rectangles[i].y;
        for (int row = 0; row < rectangles[i].height; ++row) {
            for (int col = 0; col < rectangles[i].width; ++col) {
                pixel(panel, x + col, y + row);
            }
        }
    }

    if (show_caret) {
        line(panel, 43, top + 40, 43, top + 52);
        line(panel, 44, top + 40, 44, top + 52);
    }
}
