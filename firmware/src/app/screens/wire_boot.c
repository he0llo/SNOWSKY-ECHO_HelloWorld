#include "screens/wire_boot.h"

#include "gfx/font.h"
#include "gfx/text.h"
#include "hal/clock.h"
#include "ui/brand_mark.h"
#include "ui/label.h"
#include "ui/md3.h"

enum {
    BOOT_OPEN_END = 128,
    BOOT_REVEAL_START = 64,
    BOOT_REVEAL_END = 176,
    BOOT_HALO_START = 72,
    BOOT_HALO_PEAK = 112,
    BOOT_HALO_END = 216,
    BOOT_TITLE_START = 108,
    BOOT_TITLE_END = 200,
    BOOT_BAR_START = 136,
    BOOT_BAR_END = 228,
    CLOSE_TEXT_END = 64,
    CLOSE_BAR_END = 56,
    CLOSE_REVEAL_START = 16,
    CLOSE_REVEAL_END = 108,
    CLOSE_SHRINK_START = 64,
    CLOSE_SHRINK_END = 192,
    CLOSE_HALO_START = 68,
    CLOSE_HALO_PEAK = 104,
    CLOSE_HALO_END = 160,
    CLOSE_DARK_START = 96,
    BOOT_MIN_SIZE = 8,
    BOOT_TITLE_RISE = 12,
    CLOSE_TITLE_DROP = 8,
    BOOT_HALO_MAX_ALPHA = 10,
    BOOT_BAR_WIDTH = 56,
    BOOT_BAR_HEIGHT = 3,
    BOOT_BAR_GAP = 6,
    HALO_RING_WIDTH = 2,
    HALO_SPREAD_DIVISOR = 3
};

typedef struct WireBootPose {
    uint8_t scale;
    uint8_t reveal;
    uint8_t title;
    uint8_t bar;
    uint8_t light;
    uint8_t halo_alpha;
    uint8_t halo_reach;
    int8_t title_shift;
} WireBootPose;

typedef struct BootView {
    Canvas *canvas;
    const Theme *theme;
    Rect area;
} BootView;

typedef struct HaloRing {
    int cx;
    int cy;
    int inner;
    int outer;
    Color color;
    uint8_t alpha;
} HaloRing;

static uint8_t eased(int progress, int start, int end, Md3Easing easing)
{
    if (progress <= start) {
        return 0;
    }
    if (progress >= end) {
        return BRAND_MARK_FULL;
    }
    return md3_curve(easing, (uint8_t)((progress - start) * BRAND_MARK_FULL / (end - start)));
}

static uint8_t folded(int progress, int start, int end, Md3Easing easing)
{
    if (progress >= end) {
        return 0;
    }
    if (progress <= start) {
        return BRAND_MARK_FULL;
    }
    return (uint8_t)(BRAND_MARK_FULL - eased(progress, start, end, easing));
}

static uint8_t pulse_alpha(int progress, int start, int peak, int end)
{
    if (progress <= start || progress >= end) {
        return 0;
    }
    uint8_t weight = progress < peak ? eased(progress, start, peak, MD3_EASE_STANDARD_DECELERATE)
                                     : folded(progress, peak, end, MD3_EASE_STANDARD);
    return (uint8_t)((unsigned)weight * BOOT_HALO_MAX_ALPHA / BRAND_MARK_FULL);
}

static WireBootPose opening_pose(int progress)
{
    uint8_t title = eased(progress, BOOT_TITLE_START, BOOT_TITLE_END, MD3_EASE_EMPHASIZED_DECELERATE);
    int shift = (BRAND_MARK_FULL - title) * BOOT_TITLE_RISE / BRAND_MARK_FULL;
    return (WireBootPose){
        .scale = eased(progress, 0, BOOT_OPEN_END, MD3_EASE_EMPHASIZED_DECELERATE),
        .reveal = eased(progress, BOOT_REVEAL_START, BOOT_REVEAL_END, MD3_EASE_EMPHASIZED),
        .title = title,
        .bar = eased(progress, BOOT_BAR_START, BOOT_BAR_END, MD3_EASE_EMPHASIZED_DECELERATE),
        .light = BRAND_MARK_FULL,
        .halo_alpha = pulse_alpha(progress, BOOT_HALO_START, BOOT_HALO_PEAK, BOOT_HALO_END),
        .halo_reach = eased(progress, BOOT_HALO_START, BOOT_HALO_END, MD3_EASE_EMPHASIZED_DECELERATE),
        .title_shift = (int8_t)shift,
    };
}

static WireBootPose closing_pose(int progress)
{
    uint8_t title = folded(progress, 0, CLOSE_TEXT_END, MD3_EASE_EMPHASIZED_ACCELERATE);
    int shift = (BRAND_MARK_FULL - title) * CLOSE_TITLE_DROP / BRAND_MARK_FULL;
    return (WireBootPose){
        .scale = folded(progress, CLOSE_SHRINK_START, CLOSE_SHRINK_END,
                        MD3_EASE_EMPHASIZED_ACCELERATE),
        .reveal = folded(progress, CLOSE_REVEAL_START, CLOSE_REVEAL_END,
                         MD3_EASE_EMPHASIZED_ACCELERATE),
        .title = title,
        .bar = folded(progress, 0, CLOSE_BAR_END, MD3_EASE_EMPHASIZED_ACCELERATE),
        .light = folded(progress, CLOSE_DARK_START, WIRE_BOOT_ONE, MD3_EASE_STANDARD),
        .halo_alpha = pulse_alpha(progress, CLOSE_HALO_START, CLOSE_HALO_PEAK, CLOSE_HALO_END),
        .halo_reach = folded(progress, CLOSE_HALO_START, CLOSE_HALO_END, MD3_EASE_STANDARD),
        .title_shift = (int8_t)shift,
    };
}

static int integer_sqrt(int value)
{
    if (value <= 0) {
        return 0;
    }
    int root = 1;
    while (root < 2048 && root * root < value) {
        root *= 2;
    }
    while (root > 1) {
        int next = (root + value / root) / 2;
        if (next >= root) {
            break;
        }
        root = next;
    }
    return root;
}

static void paint_ring_row(Canvas *canvas, const HaloRing *ring, int y)
{
    int dy = y - ring->cy;
    int outer_sq = ring->outer * ring->outer - dy * dy;
    if (outer_sq <= 0) {
        return;
    }
    int outer_x = integer_sqrt(outer_sq);
    int inner_sq = ring->inner * ring->inner - dy * dy;
    int inner_x = inner_sq > 0 ? integer_sqrt(inner_sq) : -1;
    for (int x = ring->cx - outer_x; x <= ring->cx + outer_x; x++) {
        int dx = x - ring->cx;
        if (inner_x >= 0 && dx > -inner_x && dx < inner_x) {
            x = ring->cx + inner_x - 1;
            continue;
        }
        canvas_blend_pixel(canvas, (Point){x, y}, ring->color, ring->alpha);
    }
}

static void draw_halo(const BootView *view, Rect box, WireBootPose pose)
{
    if (pose.halo_alpha == 0 || box.width < BOOT_MIN_SIZE) {
        return;
    }
    int spread = (box.width / HALO_SPREAD_DIVISOR) * pose.halo_reach / BRAND_MARK_FULL;
    int outer = box.width / 2 + spread;
    int inner = outer > HALO_RING_WIDTH ? outer - HALO_RING_WIDTH : 0;
    bool deep = brand_mark_needs_tile(view->theme->colors.backdrop_bottom);
    Color base = deep ? BRAND_MARK_GREEN_DEEP : BRAND_MARK_GREEN;
    unsigned full = (unsigned)pose.light * COLOR_LIGHT_FULL / BRAND_MARK_FULL;
    HaloRing ring = {
        .cx = box.x + box.width / 2,
        .cy = box.y + box.height / 2,
        .inner = inner,
        .outer = outer,
        .color = color_scale(base, full),
        .alpha = pose.halo_alpha,
    };
    int top = ring.cy - outer;
    int bottom = ring.cy + outer;
    Rect visible = rect_intersection(view->canvas->clip, view->area);
    int y_start = top > visible.y ? top : visible.y;
    int y_end = bottom < visible.y + visible.height - 1 ? bottom : visible.y + visible.height - 1;
    for (int y = y_start; y <= y_end; y++) {
        paint_ring_row(view->canvas, &ring, y);
    }
}

static void draw_backdrop(const BootView *view, uint8_t light, bool closing)
{
    if (!closing && theme_art_draw(view->theme, view->canvas, THEME_ART_SPLASH, view->area)) {
        return;
    }
    unsigned full = (unsigned)light * COLOR_LIGHT_FULL / BRAND_MARK_FULL;
    canvas_fill_gradient(view->canvas, view->area,
                         color_scale(view->theme->colors.backdrop_top, full),
                         color_scale(view->theme->colors.backdrop_bottom, full));
}

static int disc_size(const BootView *view, int line)
{
    int extra = BOOT_BAR_GAP + BOOT_BAR_HEIGHT;
    int room = view->area.height - line - extra - view->theme->metrics.padding;
    int size = view->area.width / 2 < room ? view->area.width / 2 : room;
    return size < BOOT_MIN_SIZE ? 0 : size;
}

static void draw_accent_bar(const BootView *view, WireBootPose pose, Rect label)
{
    if (pose.bar == 0) {
        return;
    }
    int width = BOOT_BAR_WIDTH * pose.bar / BRAND_MARK_FULL;
    if (width < BOOT_BAR_HEIGHT) {
        return;
    }
    int y = label.y + label.height + BOOT_BAR_GAP;
    if (y + BOOT_BAR_HEIGHT > view->area.y + view->area.height) {
        return;
    }
    unsigned full = (unsigned)pose.light * COLOR_LIGHT_FULL / BRAND_MARK_FULL;
    Color base = color_scale(view->theme->colors.backdrop_bottom, full);
    Color accent = color_scale(md3_primary(view->theme), full);
    Color color = color_between(base, accent, pose.bar, BRAND_MARK_FULL);
    Rect pill = {view->area.x + (view->area.width - width) / 2, y, width, BOOT_BAR_HEIGHT};
    md3_fill_color(view->canvas, pill, MD3_SHAPE_FULL, color);
}

static void draw_title(const BootView *view, WireBootPose pose, Rect label, const char *text)
{
    if (pose.title == 0 || text == NULL || text[0] == '\0') {
        return;
    }
    const Font *font = view->theme->fonts.title;
    unsigned full = (unsigned)pose.light * COLOR_LIGHT_FULL / BRAND_MARK_FULL;
    Color base = color_scale(view->theme->colors.backdrop_bottom, full);
    Color ink = color_scale(view->theme->colors.text, full);
    Color color = color_between(base, ink, pose.title, BRAND_MARK_FULL);
    Rect shifted = {label.x, label.y + pose.title_shift, label.width, label.height};
    Point pen = {shifted.x + (shifted.width - text_width(font, text)) / 2,
                 label_baseline(font, shifted)};
    Canvas clipped = canvas_clipped(view->canvas, view->area);
    text_draw(&clipped, (TextStyle){font, color, false}, pen, text);
    draw_accent_bar(view, pose, shifted);
}

static void draw_mark(const BootView *view, WireBootPose pose, const char *text)
{
    const Font *font = view->theme->fonts.title;
    int line = font_line_height(font);
    int size = disc_size(view, line);
    if (size == 0) {
        return;
    }
    int gap = view->theme->metrics.padding / 2;
    int extra = BOOT_BAR_GAP + BOOT_BAR_HEIGHT;
    int top = view->area.y + (view->area.height - size - gap - line - extra) / 2;
    Rect box = {view->area.x + (view->area.width - size) / 2, top, size, size};
    Rect label = {view->area.x, top + size + gap, view->area.width, line};
    draw_halo(view, box, pose);
    brand_mark_draw_motion(view->canvas, (BrandMark){box, view->theme->colors.backdrop_bottom,
                                                     BRAND_MARK_FULL, false},
                           (BrandMarkMotion){pose.scale, pose.reveal});
    draw_title(view, pose, label, text);
}

void wire_boot_draw(Canvas *canvas, const Theme *theme, Rect area, WireBootFrame frame)
{
    if (rect_is_empty(area)) {
        return;
    }
    WireBootPose pose =
        frame.closing ? closing_pose(frame.progress) : opening_pose(frame.progress);
    Canvas clipped = canvas_clipped(canvas, area);
    BootView view = {.canvas = &clipped, .theme = theme, .area = area};
    draw_backdrop(&view, pose.light, frame.closing);
    draw_mark(&view, pose, frame.text);
}

void wire_boot_fade(Canvas *canvas, const Theme *theme, const Fade *fade, const char *text)
{
    unsigned elapsed = hal_clock_milliseconds() - fade->start_ms;
    unsigned length = fade->timing.fade_ms;
    unsigned progress = elapsed < length ? elapsed * WIRE_BOOT_ONE / length : WIRE_BOOT_ONE;
    Rect area = {0, 0, theme->metrics.screen_width, theme->metrics.screen_height};
    wire_boot_draw(canvas, theme, area,
                   (WireBootFrame){text, (uint16_t)progress, !fade->timing.rising});
}
