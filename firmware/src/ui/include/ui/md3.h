#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/canvas.h"
#include "ui/theme.h"

typedef enum Md3Level {
    MD3_LEVEL_SURFACE,
    MD3_LEVEL_SURFACE_LOW,
    MD3_LEVEL_SURFACE_CONTAINER,
    MD3_LEVEL_SURFACE_HIGH,
    MD3_LEVEL_SURFACE_HIGHEST,
    MD3_LEVEL_COUNT
} Md3Level;

typedef enum Md3Easing {
    MD3_EASE_STANDARD,
    MD3_EASE_STANDARD_DECELERATE,
    MD3_EASE_STANDARD_ACCELERATE,
    MD3_EASE_EMPHASIZED,
    MD3_EASE_EMPHASIZED_DECELERATE,
    MD3_EASE_EMPHASIZED_ACCELERATE,
    MD3_EASE_LINEAR,
    MD3_EASE_COUNT
} Md3Easing;

enum {
    MD3_SHAPE_NONE = 0,
    MD3_SHAPE_EXTRA_SMALL = 4,
    MD3_SHAPE_SMALL = 8,
    MD3_SHAPE_MEDIUM = 12,
    MD3_SHAPE_LARGE = 16,
    MD3_SHAPE_EXTRA_LARGE = 28,
    MD3_SHAPE_FULL = 255,
    MD3_STATE_HOVER = 20,
    MD3_STATE_FOCUS = 26,
    MD3_STATE_PRESSED = 31,
    MD3_STATE_DRAGGED = 41,
    MD3_DURATION_SHORT1 = 100,
    MD3_DURATION_SHORT2 = 150,
    MD3_DURATION_SHORT4 = 200,
    MD3_DURATION_MEDIUM1 = 250,
    MD3_DURATION_MEDIUM2 = 300,
    MD3_DURATION_LONG1 = 450,
    MD3_DURATION_LONG2 = 500,
    MD3_CURVE_STEPS = 32,
    MD3_BAR_HEIGHT = 4,
    MD3_BAR_TRACK_HEIGHT = 2,
    MD3_ALPHA_OPAQUE = 255
};

Color md3_surface(const Theme *theme, Md3Level level);
Color md3_on_surface(const Theme *theme);
Color md3_on_surface_variant(const Theme *theme);
Color md3_primary(const Theme *theme);
Color md3_primary_container(const Theme *theme);
Color md3_on_primary_container(const Theme *theme);
void md3_theme(Theme *theme);

int md3_radius(Rect area, uint8_t shape);
void md3_fill_color(Canvas *canvas, Rect area, uint8_t shape, Color color);
void md3_round_clear(Canvas *canvas, Rect area, uint8_t shape, Color color);
void md3_fill(Canvas *canvas, const Theme *theme, Rect area, uint8_t shape, Md3Level level);
void md3_progress_bar(Canvas *canvas, const Theme *theme, Rect area, uint16_t permille);

uint8_t md3_curve(Md3Easing easing, uint8_t time);
uint8_t md3_progress(uint32_t now_ms, uint32_t start_ms, uint32_t duration_ms, Md3Easing easing);
uint16_t md3_fraction(uint32_t current, uint32_t total);
