#include "ui/md3.h"

enum {
    MD3_SUBPIXEL_ONE = 4,
    MD3_SUBPIXEL_SHIFT = 2,
    MD3_PERMILLE = 1000,
    MD3_LUMA_LIGHT = 120,
    MD3_TONE_STEPS = 100
};

static const uint8_t CURVES[MD3_EASE_COUNT][MD3_CURVE_STEPS + 1] = {
    {0,   3,   12,  34,  65,  95,  119, 139, 155, 168, 180, 190, 198, 206, 213, 219, 224,
     228, 233, 236, 239, 242, 245, 247, 249, 250, 252, 253, 254, 254, 255, 255, 255},
    {0,   60,  89,  110, 127, 142, 155, 166, 176, 185, 193, 200, 207, 212, 218, 223, 227,
     231, 234, 238, 240, 243, 245, 247, 249, 250, 252, 253, 254, 254, 255, 255, 255},
    {0,   1,   3,   6,   10,  15,  21,  26,  33,  39,  47,  54,  62,  70,  78,  86,  95,
     104, 113, 122, 131, 141, 150, 160, 170, 180, 191, 201, 211, 222, 233, 244, 255},
    {0,   1,   2,   6,   11,  19,  29,  43,  60,  81,  102, 123, 143, 160, 174, 187, 198,
     207, 215, 222, 228, 233, 238, 241, 245, 247, 250, 251, 253, 254, 254, 255, 255},
    {0,   85,  128, 154, 172, 186, 196, 205, 212, 218, 223, 228, 231, 235, 238, 240, 242,
     244, 246, 248, 249, 250, 251, 252, 253, 253, 254, 254, 254, 255, 255, 255, 255},
    {0,   0,   1,   1,   2,   3,   5,   7,   9,   11,  14,  17,  21,  25,  29,  34,  39,
     45,  51,  58,  66,  74,  83,  93,  103, 115, 128, 143, 160, 178, 200, 225, 255},
    {0,   8,   16,  24,  32,  40,  48,  56,  64,  72,  80,  88,  96,  104, 112, 120, 128,
     135, 143, 151, 159, 167, 175, 183, 191, 199, 207, 215, 223, 231, 239, 247, 255},
};

static Color md3_role(const Theme *theme, ThemeRole index)
{
    return theme->colors.roles[index];
}

Color md3_surface(const Theme *theme, Md3Level level)
{
    int index = (int)level < MD3_LEVEL_COUNT ? (int)level : 0;
    return theme->colors.roles[index];
}

Color md3_on_surface(const Theme *theme)
{
    return md3_role(theme, THEME_ROLE_ON_SURFACE);
}

Color md3_on_surface_variant(const Theme *theme)
{
    return md3_role(theme, THEME_ROLE_ON_SURFACE_VARIANT);
}

Color md3_primary(const Theme *theme)
{
    return md3_role(theme, THEME_ROLE_PRIMARY);
}

Color md3_primary_container(const Theme *theme)
{
    return md3_role(theme, THEME_ROLE_PRIMARY_CONTAINER);
}

Color md3_on_primary_container(const Theme *theme)
{
    return md3_role(theme, THEME_ROLE_ON_PRIMARY_CONTAINER);
}

void md3_theme(Theme *theme)
{
    ThemeColors *colors = &theme->colors;
    Color container = colors->roles[THEME_ROLE_PRIMARY_CONTAINER];
    Color accent = colors->roles[THEME_ROLE_PRIMARY];
    colors->header_background = colors->roles[THEME_ROLE_SURFACE_LOW];
    colors->header_top = colors->roles[THEME_ROLE_SURFACE_CONTAINER];
    colors->divider = colors->roles[THEME_ROLE_SURFACE_LOW];
    colors->selection_background = container;
    colors->selection_text = colors->roles[THEME_ROLE_ON_PRIMARY_CONTAINER];
    colors->selection_top = color_between(container, accent, 60, MD3_TONE_STEPS);
    colors->selection_shine = color_between(container, accent, 90, MD3_TONE_STEPS);
    colors->chevron = colors->roles[THEME_ROLE_ON_SURFACE_VARIANT];
    colors->scrollbar_thumb =
        color_between(colors->background, colors->chevron, 70, MD3_TONE_STEPS);
    theme->header_rule = false;
}

int md3_radius(Rect area, uint8_t shape)
{
    int limit = (area.width < area.height ? area.width : area.height) / 2;
    if (shape == MD3_SHAPE_FULL) {
        return limit;
    }
    return shape < limit ? shape : limit;
}

static uint32_t integer_root(uint32_t value)
{
    uint32_t result = 0;
    uint32_t bit = 1u << 30;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (value >= result + bit) {
            value -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

static void paint_row(Canvas *canvas, int x, int y, int width, Color color, uint8_t alpha)
{
    if (width <= 0 || alpha == 0) {
        return;
    }
    if (alpha >= COLOR_ALPHA_OPAQUE) {
        canvas_fill_rect(canvas, (Rect){x, y, width, 1}, color);
        return;
    }
    for (int column = 0; column < width; column++) {
        canvas_blend_pixel(canvas, (Point){x + column, y}, color, alpha);
    }
}

static uint8_t combined(uint8_t alpha, uint8_t coverage)
{
    return (uint8_t)(((uint32_t)alpha * coverage + COLOR_ALPHA_OPAQUE / 2) / COLOR_ALPHA_OPAQUE);
}

static int row_half(int radius, int row)
{
    int circle = radius * MD3_SUBPIXEL_ONE;
    int offset = circle - MD3_SUBPIXEL_ONE * row - MD3_SUBPIXEL_ONE / 2;
    uint32_t inside = (uint32_t)(circle * circle) - (uint32_t)(offset * offset);
    return (int)integer_root(inside);
}

static void fill_corner_row(Canvas *canvas, Rect area, int radius, int row, Color color,
                           uint8_t alpha)
{
    int half = row_half(radius, row);
    int full = half >> MD3_SUBPIXEL_SHIFT;
    uint8_t edge = combined(alpha, (uint8_t)((half & (MD3_SUBPIXEL_ONE - 1)) * 4));
    int left = area.x + radius - full;
    int right = area.x + area.width - radius + full - 1;
    int top = area.y + row;
    int bottom = area.y + area.height - 1 - row;
    paint_row(canvas, left, top, 1, color, edge);
    paint_row(canvas, left + 1, top, right - left - 1, color, alpha);
    paint_row(canvas, right, top, 1, color, edge);
    paint_row(canvas, left, bottom, 1, color, edge);
    paint_row(canvas, left + 1, bottom, right - left - 1, color, alpha);
    paint_row(canvas, right, bottom, 1, color, edge);
}

static void fill_shape(Canvas *canvas, Rect area, uint8_t shape, Color color, uint8_t alpha)
{
    int radius = md3_radius(area, shape);
    if (area.width <= 0 || area.height <= 0 || alpha == 0) {
        return;
    }
    if (radius <= 0) {
        for (int y = area.y; y < area.y + area.height; y++) {
            paint_row(canvas, area.x, y, area.width, color, alpha);
        }
        return;
    }
    for (int row = 0; row < radius; row++) {
        fill_corner_row(canvas, area, radius, row, color, alpha);
    }
    int body = area.y + radius;
    int rows = area.height - 2 * radius;
    for (int y = body; y < body + rows; y++) {
        paint_row(canvas, area.x, y, area.width, color, alpha);
    }
}

void md3_fill_color(Canvas *canvas, Rect area, uint8_t shape, Color color)
{
    fill_shape(canvas, area, shape, color, COLOR_ALPHA_OPAQUE);
}

static void clear_corner_row(Canvas *canvas, Rect area, int radius, int row, Color color)
{
    int half = row_half(radius, row);
    int full = half >> MD3_SUBPIXEL_SHIFT;
    uint8_t outside = COLOR_ALPHA_OPAQUE - (uint8_t)((half & (MD3_SUBPIXEL_ONE - 1)) * 4);
    int left = area.x + radius - full;
    int right = area.x + area.width - radius + full;
    int end = area.x + area.width;
    int top = area.y + row;
    int bottom = area.y + area.height - 1 - row;
    paint_row(canvas, area.x, top, left - area.x, color, COLOR_ALPHA_OPAQUE);
    paint_row(canvas, left - 1, top, 1, color, outside);
    paint_row(canvas, right, top, end - right, color, COLOR_ALPHA_OPAQUE);
    paint_row(canvas, area.x, bottom, left - area.x, color, COLOR_ALPHA_OPAQUE);
    paint_row(canvas, left - 1, bottom, 1, color, outside);
    paint_row(canvas, right, bottom, end - right, color, COLOR_ALPHA_OPAQUE);
}

void md3_round_clear(Canvas *canvas, Rect area, uint8_t shape, Color color)
{
    int radius = md3_radius(area, shape);
    if (area.width <= 0 || area.height <= 0 || radius <= 0) {
        return;
    }
    int rows = radius < area.height / 2 ? radius : area.height / 2;
    for (int row = 0; row < rows; row++) {
        clear_corner_row(canvas, area, radius, row, color);
    }
}

void md3_fill(Canvas *canvas, const Theme *theme, Rect area, uint8_t shape, Md3Level level)
{
    md3_fill_color(canvas, area, shape, md3_surface(theme, level));
}

void md3_progress_bar(Canvas *canvas, const Theme *theme, Rect area, uint16_t permille)
{
    md3_fill_color(canvas, area, MD3_SHAPE_FULL,
                   theme->colors.roles[THEME_ROLE_OUTLINE_VARIANT]);
    if (permille == 0) {
        return;
    }
    int width = area.width * (int)(permille > MD3_PERMILLE ? MD3_PERMILLE : permille) / MD3_PERMILLE;
    if (width < area.height) {
        width = area.height;
    }
    md3_fill_color(canvas, (Rect){area.x, area.y, width, area.height}, MD3_SHAPE_FULL,
                   md3_primary(theme));
}

uint8_t md3_curve(Md3Easing easing, uint8_t time)
{
    const uint8_t *curve = CURVES[(int)easing < MD3_EASE_COUNT ? (int)easing : 0];
    int scaled = (int)time * MD3_CURVE_STEPS;
    int index = scaled / MD3_ALPHA_OPAQUE;
    if (index >= MD3_CURVE_STEPS) {
        return curve[MD3_CURVE_STEPS];
    }
    int step = curve[index + 1] - curve[index];
    return (uint8_t)(curve[index] + (step * (scaled % MD3_ALPHA_OPAQUE)) / MD3_ALPHA_OPAQUE);
}

uint8_t md3_progress(uint32_t now_ms, uint32_t start_ms, uint32_t duration_ms, Md3Easing easing)
{
    if (duration_ms == 0) {
        return MD3_ALPHA_OPAQUE;
    }
    uint32_t elapsed = now_ms > start_ms ? now_ms - start_ms : 0;
    if (elapsed >= duration_ms) {
        return MD3_ALPHA_OPAQUE;
    }
    return md3_curve(easing, (uint8_t)(elapsed * MD3_ALPHA_OPAQUE / duration_ms));
}


uint16_t md3_fraction(uint32_t current, uint32_t total)
{
    if (total == 0) {
        return 0;
    }
    if (current >= total) {
        return MD3_PERMILLE;
    }
    return (uint16_t)(current * MD3_PERMILLE / total);
}

