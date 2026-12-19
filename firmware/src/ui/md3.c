#include "ui/md3.h"

enum {
    MD3_SUBPIXEL_ONE = 4,
    MD3_SUBPIXEL_SHIFT = 2,
    MD3_PERMILLE = 1000,
    MD3_LUMA_LIGHT = 120,
    MD3_TONE_STEPS = 100,
    MD3_TABLE_STEPS = 8
};

static const uint8_t CURVES[MD3_EASE_LINEAR][MD3_TABLE_STEPS + 1] = {
    {0, 65, 155, 198, 224, 239, 249, 254, 255},
    {0, 127, 176, 207, 227, 240, 249, 254, 255},
    {0, 10, 33, 62, 95, 131, 170, 211, 255},
    {0, 11, 60, 143, 198, 228, 245, 253, 255},
    {0, 172, 212, 231, 242, 249, 252, 254, 255},
    {0, 2, 9, 21, 39, 66, 103, 160, 255},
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

static int row_half(int radius, int row)
{
    int circle = radius * MD3_SUBPIXEL_ONE;
    int offset = circle - MD3_SUBPIXEL_ONE * row - MD3_SUBPIXEL_ONE / 2;
    uint32_t inside = (uint32_t)(circle * circle) - (uint32_t)(offset * offset);
    return (int)integer_root(inside);
}

static void round_pass(Canvas *canvas, Rect area, int radius, int row, Color color, bool clear)
{
    int half = row_half(radius, row);
    int full = half >> MD3_SUBPIXEL_SHIFT;
    uint8_t frac = (uint8_t)((half & (MD3_SUBPIXEL_ONE - 1)) * 4);
    int left = area.x + radius - full;
    int right = area.x + area.width - radius + full;
    for (int side = 0; side < 2; side++) {
        int y = side == 0 ? area.y + row : area.y + area.height - 1 - row;
        if (clear) {
            canvas_fill_rect(canvas, (Rect){area.x, y, left - area.x, 1}, color);
            canvas_blend_pixel(canvas, (Point){left - 1, y}, color,
                               (uint8_t)(COLOR_ALPHA_OPAQUE - frac));
            canvas_fill_rect(canvas, (Rect){right, y, area.x + area.width - right, 1}, color);
        } else {
            canvas_blend_pixel(canvas, (Point){left, y}, color, frac);
            canvas_fill_rect(canvas, (Rect){left + 1, y, right - left - 2, 1}, color);
            canvas_blend_pixel(canvas, (Point){right - 1, y}, color, frac);
        }
    }
}

void md3_fill_color(Canvas *canvas, Rect area, uint8_t shape, Color color)
{
    int radius = md3_radius(area, shape);
    if (area.width <= 0 || area.height <= 0) {
        return;
    }
    if (radius <= 0) {
        canvas_fill_rect(canvas, area, color);
        return;
    }
    for (int row = 0; row < radius; row++) {
        round_pass(canvas, area, radius, row, color, false);
    }
    canvas_fill_rect(canvas, (Rect){area.x, area.y + radius, area.width, area.height - 2 * radius},
                     color);
}

void md3_round_clear(Canvas *canvas, Rect area, uint8_t shape, Color color)
{
    int radius = md3_radius(area, shape);
    if (area.width <= 0 || area.height <= 0 || radius <= 0) {
        return;
    }
    int rows = radius < area.height / 2 ? radius : area.height / 2;
    for (int row = 0; row < rows; row++) {
        round_pass(canvas, area, radius, row, color, true);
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
    if (easing == MD3_EASE_LINEAR) {
        return time;
    }
    const uint8_t *curve = CURVES[(int)easing < MD3_EASE_LINEAR ? (int)easing : 0];
    int scaled = (int)time * MD3_TABLE_STEPS;
    int index = scaled / MD3_ALPHA_OPAQUE;
    if (index >= MD3_TABLE_STEPS) {
        return curve[MD3_TABLE_STEPS];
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

