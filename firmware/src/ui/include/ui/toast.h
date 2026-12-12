#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/canvas.h"
#include "ui/theme.h"

enum {
    TOAST_DURATION_MS = 1500,
    TOAST_MAX_LINES = 3,
    TOAST_TEXT_BYTES = 160,
    TOAST_ENTER_MS = 200,
    TOAST_RISE = 12
};

typedef struct Toast {
    char text[TOAST_TEXT_BYTES];
    uint32_t until_ms;
    uint32_t shown_ms;
    bool visible;
} Toast;

void toast_show(Toast *toast, const char *text, uint32_t now_ms);
void toast_update(Toast *toast, uint32_t now_ms);
Rect toast_area(const Toast *toast, const Theme *theme);
bool toast_entering(const Toast *toast, uint32_t now_ms);
void toast_draw(const Toast *toast, Canvas *canvas, const Theme *theme);
void toast_draw_at(const Toast *toast, Canvas *canvas, const Theme *theme, uint32_t now_ms);
