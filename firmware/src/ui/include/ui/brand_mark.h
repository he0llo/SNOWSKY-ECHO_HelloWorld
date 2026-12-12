#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/canvas.h"
#include "gfx/color.h"
#include "gfx/font.h"
#include "gfx/rect.h"

#define BRAND_MARK_GREEN COLOR_RGB(52, 199, 89)
#define BRAND_MARK_GREEN_DEEP COLOR_RGB(31, 122, 56)
#define BRAND_MARK_INK_ON_GREEN COLOR_RGB(8, 32, 16)
#define BRAND_MARK_INK_ON_DEEP COLOR_RGB(240, 252, 244)

enum {
    BRAND_MARK_UNITS = 128,
    BRAND_MARK_LETTER_UNITS = 64,
    BRAND_MARK_STROKE_UNITS = 24,
    BRAND_MARK_SMOOTH_SIZE = 24,
    BRAND_MARK_LIGHT_GREEN = 40,
    BRAND_MARK_LEAD_SHARE = 4,
    BRAND_MARK_LEAD_PARTS = 5,
    BRAND_MARK_LEAD_GAP_PARTS = 3,
    BRAND_MARK_FULL = 255
};

typedef struct BrandMark {
    Rect area;
    Color behind;
    uint8_t alpha;
    bool tile;
} BrandMark;

typedef struct BrandMarkMotion {
    uint8_t scale;
    uint8_t reveal;
} BrandMarkMotion;

static inline int brand_mark_units(int size, int units)
{
    return size * units / BRAND_MARK_UNITS;
}

static inline bool brand_mark_needs_tile(Color behind)
{
    return ((behind >> 5) & 63) >= BRAND_MARK_LIGHT_GREEN;
}

static inline Rect brand_mark_lead_area(Rect area, const Font *font)
{
    int size = font->ascent * BRAND_MARK_LEAD_SHARE / BRAND_MARK_LEAD_PARTS;
    return (Rect){area.x, area.y + (area.height - size) / 2, size, size};
}

static inline int brand_mark_lead_step(Rect mark)
{
    int gap = mark.width / BRAND_MARK_LEAD_GAP_PARTS;
    return mark.width + (gap < 1 ? 1 : gap);
}

int brand_mark_stroke(int size);
Color brand_mark_sun_row(int row, int size);
void brand_mark_draw(Canvas *canvas, BrandMark mark);
void brand_mark_draw_motion(Canvas *canvas, BrandMark mark, BrandMarkMotion motion);
