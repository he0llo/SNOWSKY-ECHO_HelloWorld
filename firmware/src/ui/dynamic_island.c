#include "ui/dynamic_island.h"

#include "core/format.h"
#include "gfx/font.h"
#include "gfx/text.h"
#include "ui/icons.h"
#include "ui/label.h"
#include "ui/marquee.h"
#include "ui/md3.h"

enum {
    PILL_WIDTH_LANDSCAPE = 172,
    PILL_WIDTH_PORTRAIT = 166,
    PILL_HEIGHT = 24,
    PILL_HEIGHT_COMPACT = 18,
    PILL_GAP = 6,
    CARD_WIDTH_LANDSCAPE = 368,
    CARD_HEIGHT_LANDSCAPE = 132,
    CARD_WIDTH_PORTRAIT = 202,
    CARD_HEIGHT_PORTRAIT = 178,
    CARD_TOP_LANDSCAPE = 12,
    CARD_INSET_X = 14,
    CARD_INSET_TOP = 12,
    COVER_SIZE_LANDSCAPE = 52,
    COVER_SIZE_PORTRAIT = 48,
    WAVE_BARS = 3,
    WAVE_WIDTH = 2,
    WAVE_GAP = 2,
    WAVE_TOTAL_WIDTH = 10,
    CONTROL_SIDE_WIDTH = 38,
    CONTROL_CENTER_WIDTH = 54,
    CONTROL_HEIGHT = 26,
    CONTROL_GAP = 14,
    RIM_WEIGHT = 72,
    MORPH_HIDE_COMPACT = 80,
    MORPH_SHOW_CARD = 140,
    TIME_TEXT_CAPACITY = 10
};

static const uint8_t WAVE_HEIGHTS[4][WAVE_BARS] = {
    {4, 10, 6},
    {9, 5, 10},
    {6, 11, 4},
    {10, 7, 9},
};

static int min_int(int a, int b)
{
    return a < b ? a : b;
}

__attribute__((noinline)) static Rect island_rect(const Theme *theme, bool expanded)
{
    bool portrait = theme_is_portrait(theme);
    int w = expanded ? (portrait ? CARD_WIDTH_PORTRAIT : CARD_WIDTH_LANDSCAPE)
                     : (portrait ? PILL_WIDTH_PORTRAIT : PILL_WIDTH_LANDSCAPE);
    int h = expanded ? (portrait ? CARD_HEIGHT_PORTRAIT : CARD_HEIGHT_LANDSCAPE)
                     : (!portrait && theme->status_bar_compact ? PILL_HEIGHT_COMPACT : PILL_HEIGHT);
    w = min_int(w, theme->metrics.screen_width - 8);
    h = min_int(h, theme->metrics.screen_height - 8);
    int y = portrait   ? theme->metrics.header_height + (expanded ? 6 : 4)
            : expanded ? CARD_TOP_LANDSCAPE
                       : (theme->metrics.header_height - h) / 2;
    return (Rect){(theme->metrics.screen_width - w) / 2, y, w, h};
}

static uint8_t morph_factor(const DynamicIsland *island, uint32_t now_ms)
{
    if (!island->morphing) {
        return island->expanded ? MD3_ALPHA_OPAQUE : 0;
    }
    Md3Easing easing =
        island->expanded ? MD3_EASE_EMPHASIZED_DECELERATE : MD3_EASE_EMPHASIZED_ACCELERATE;
    uint8_t step = md3_progress(now_ms, island->morph_start_ms, DYNAMIC_ISLAND_MORPH_MS, easing);
    return island->expanded ? step : (uint8_t)(MD3_ALPHA_OPAQUE - step);
}

static int lerp(int from, int to, uint8_t factor)
{
    return from + (to - from) * (int)factor / MD3_ALPHA_OPAQUE;
}

static Rect bounds_with_factor(const DynamicIsland *island, const Theme *theme, uint32_t now_ms,
                               uint8_t *out_factor)
{
    uint8_t factor = morph_factor(island, now_ms);
    if (out_factor != NULL) {
        *out_factor = factor;
    }
    if (!island->visible) {
        return (Rect){0, 0, 0, 0};
    }
    Rect pill = island_rect(theme, false);
    if (!island->expanded && !island->morphing) {
        uint8_t enter = md3_progress(now_ms, island->enter_start_ms, DYNAMIC_ISLAND_ENTER_MS,
                                     MD3_EASE_EMPHASIZED_DECELERATE);
        int width = lerp(pill.height, pill.width, enter);
        return (Rect){(theme->metrics.screen_width - width) / 2, pill.y, width, pill.height};
    }
    Rect card = island_rect(theme, true);
    return (Rect){
        lerp(pill.x, card.x, factor),
        lerp(pill.y, card.y, factor),
        lerp(pill.width, card.width, factor),
        lerp(pill.height, card.height, factor),
    };
}

Rect dynamic_island_bounds(const DynamicIsland *island, const Theme *theme, uint32_t now_ms)
{
    return bounds_with_factor(island, theme, now_ms, NULL);
}

__attribute__((noinline)) static void draw_waveform(Canvas *canvas, const Theme *theme, Rect area,
                                                    const DynamicIslandView *view)
{
    Color color = view->playing ? md3_primary(theme) : md3_on_surface_variant(theme);
    uint32_t phase = (view->now_ms / DYNAMIC_ISLAND_PULSE_MS) & 3u;
    for (int bar = 0; bar < WAVE_BARS; bar++) {
        int h = min_int(view->playing ? (int)WAVE_HEIGHTS[phase][bar] : 3, area.height);
        int x = area.x + bar * (WAVE_WIDTH + WAVE_GAP);
        canvas_fill_rect(canvas, (Rect){x, area.y + (area.height - h) / 2, WAVE_WIDTH, h}, color);
    }
}

static void draw_thumb(Canvas *canvas, const Theme *theme, Rect area, const Image *cover)
{
    if (cover != NULL && cover->pixels != NULL && cover->width > 0 && cover->height > 0) {
        Rect vis = rect_intersection(canvas->clip, area);
        for (int y = vis.y; y < vis.y + vis.height; y++) {
            Color *row =
                canvas->pixels + (y - canvas->bounds.y) * canvas->bounds.width - canvas->bounds.x;
            int sy = (y - area.y) * cover->height / area.height * cover->width;
            for (int x = vis.x; x < vis.x + vis.width; x++) {
                row[x] = cover->pixels[sy + (x - area.x) * cover->width / area.width];
            }
        }
        md3_round_clear(canvas, area, MD3_SHAPE_SMALL,
                        md3_surface(theme, MD3_LEVEL_SURFACE_HIGHEST));
        return;
    }
    md3_fill(canvas, theme, area, MD3_SHAPE_SMALL, MD3_LEVEL_SURFACE_CONTAINER);
    int inset = area.width >= 40 ? 12 : 2;
    Rect icon = {area.x + inset, area.y + inset, area.width - 2 * inset, area.height - 2 * inset};
    icon_draw(canvas, ICON_MUSIC, icon, (IconInk){md3_primary(theme), md3_primary(theme)});
}

__attribute__((noinline)) static void draw_line(Canvas *canvas, const Theme *theme, TextStyle style,
                                                Rect area, const char *text, uint32_t elapsed_ms)
{
    if (text == NULL || text[0] == '\0' || area.width <= 0 || area.height <= 0) {
        return;
    }
    int width = text_width(style.font, text);
    if (width <= area.width) {
        label_draw(canvas, style, (Label){area, text});
        return;
    }
    int shift = marquee_offset_in(theme->marquee, width, area, elapsed_ms);
    label_draw_scrolling(canvas, style, (Label){area, text},
                         (Marquee){.offset = shift, .gap = theme->marquee.gap_px});
}

static void draw_compact(Canvas *canvas, const Theme *theme, Rect box,
                         const DynamicIslandView *view)
{
    int icon_size = box.height > 16 ? box.height - 6 : 10;
    int left = box.x + PILL_GAP;
    int top = box.y + (box.height - icon_size) / 2;
    draw_thumb(canvas, theme, (Rect){left, top, icon_size, icon_size}, view->cover);
    int wave_x = box.x + box.width - PILL_GAP - WAVE_TOTAL_WIDTH;
    int text_x = left + icon_size + PILL_GAP;
    TextStyle style = {theme->fonts.small, md3_on_surface(theme), false};
    draw_line(canvas, theme, style, (Rect){text_x, box.y, wave_x - PILL_GAP - text_x, box.height},
              view->title, view->now_ms);
    draw_waveform(canvas, theme, (Rect){wave_x, top, WAVE_TOTAL_WIDTH, icon_size}, view);
}

static void draw_controls(const DynamicIsland *island, Canvas *canvas, const Theme *theme,
                          Rect row, bool playing)
{
    static const uint8_t WIDTHS[3] = {CONTROL_SIDE_WIDTH, CONTROL_CENTER_WIDTH, CONTROL_SIDE_WIDTH};
    IconId icons[3] = {ICON_PREVIOUS, playing ? ICON_PAUSE : ICON_PLAY, ICON_NEXT};
    int total = CONTROL_SIDE_WIDTH * 2 + CONTROL_CENTER_WIDTH + CONTROL_GAP * 2;
    int x = row.x + (row.width - total) / 2;
    for (int i = 0; i < 3; i++) {
        bool lit = island->feedback == (uint8_t)(i + 1);
        Color fill = lit    ? md3_primary(theme)
                     : i == 1 ? md3_primary_container(theme)
                              : md3_surface(theme, MD3_LEVEL_SURFACE_CONTAINER);
        Color ink = lit    ? md3_surface(theme, MD3_LEVEL_SURFACE)
                    : i == 1 ? md3_on_primary_container(theme)
                             : md3_on_surface(theme);
        Rect btn = {x, row.y, WIDTHS[i], row.height};
        md3_fill_color(canvas, btn, MD3_SHAPE_FULL, fill);
        int size = row.height - 10;
        int gw = icon_width(icons[i], size);
        Rect glyph = {btn.x + (btn.width - gw) / 2, btn.y + (btn.height - size) / 2, gw, size};
        icon_draw(canvas, icons[i], glyph, (IconInk){ink, ink});
        x += WIDTHS[i] + CONTROL_GAP;
    }
}

static void draw_expanded(const DynamicIsland *island, Canvas *canvas, const Theme *theme,
                          Rect box, const DynamicIslandView *view)
{
    bool portrait = theme_is_portrait(theme);
    int cover = portrait ? COVER_SIZE_PORTRAIT : COVER_SIZE_LANDSCAPE;
    int left = box.x + CARD_INSET_X;
    int top = box.y + CARD_INSET_TOP;
    draw_thumb(canvas, theme, (Rect){left, top, cover, cover}, view->cover);
    int wave_x = box.x + box.width - CARD_INSET_X - WAVE_TOTAL_WIDTH;
    draw_waveform(canvas, theme, (Rect){wave_x, top + 2, WAVE_TOTAL_WIDTH, 14}, view);
    int tx = left + cover + 10;
    int tw = wave_x - 8 - tx;
    int th = font_line_height(theme->fonts.body);
    int ah = font_line_height(theme->fonts.small);
    int ty = top + (cover > th + ah + 2 ? (cover - th - ah - 2) / 2 : 0);
    uint32_t elapsed = view->now_ms - island->morph_start_ms;
    draw_line(canvas, theme, (TextStyle){theme->fonts.body, md3_on_surface(theme), false},
              (Rect){tx, ty, tw, th}, view->title, elapsed);
    draw_line(canvas, theme, (TextStyle){theme->fonts.small, md3_primary(theme), false},
              (Rect){tx, ty + th + 2, tw, ah}, view->artist, elapsed);
    int iw = box.width - 2 * CARD_INSET_X;
    Rect bar = {left, top + cover + (portrait ? 16 : 8), iw, MD3_BAR_HEIGHT};
    md3_progress_bar(canvas, theme, bar, md3_fraction(view->position_ms, view->duration_ms));
    char text[TIME_TEXT_CAPACITY];
    TextStyle muted = {theme->fonts.small, md3_on_surface_variant(theme), false};
    format_duration(view->position_ms, text, sizeof text);
    label_draw(canvas, muted, (Label){{bar.x, bar.y + bar.height + 2, iw / 2, ah}, text});
    format_duration(view->duration_ms, text, sizeof text);
    int dw = text_width(theme->fonts.small, text);
    label_draw(canvas, muted, (Label){{bar.x + iw - dw, bar.y + bar.height + 2, dw, ah}, text});
    int cy = box.y + box.height - CONTROL_HEIGHT - (portrait ? 16 : 8);
    draw_controls(island, canvas, theme, (Rect){left, cy, iw, CONTROL_HEIGHT}, view->playing);
}

void dynamic_island_draw(const DynamicIsland *island, Canvas *canvas, const Theme *theme,
                         const DynamicIslandView *view)
{
    uint8_t factor = 0;
    Rect box = bounds_with_factor(island, theme, view->now_ms, &factor);
    if (rect_is_empty(box)) {
        return;
    }
    uint8_t shape = factor < MORPH_SHOW_CARD ? MD3_SHAPE_FULL : MD3_SHAPE_LARGE;
    Color surface = md3_surface(theme, MD3_LEVEL_SURFACE_HIGHEST);
    Color rim = color_between(surface, md3_primary(theme), RIM_WEIGHT, MD3_ALPHA_OPAQUE);
    md3_fill_color(canvas, box, shape, rim);
    Rect inner = {box.x + 1, box.y + 1, box.width - 2, box.height - 2};
    md3_fill_color(canvas, inner,
                   shape == MD3_SHAPE_FULL ? MD3_SHAPE_FULL : (uint8_t)(shape - 1), surface);
    Canvas clipped = canvas_clipped(canvas, inner);
    if (factor < MORPH_HIDE_COMPACT && box.width >= 60) {
        draw_compact(&clipped, theme, inner, view);
    } else if (factor >= MORPH_SHOW_CARD) {
        draw_expanded(island, &clipped, theme, inner, view);
    }
}
