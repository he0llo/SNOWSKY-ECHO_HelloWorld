#include "screens/wire_boot.h"

#include "gfx/font.h"
#include "gfx/text.h"
#include "hal/clock.h"
#include "ui/brand_mark.h"
#include "ui/label.h"
#include "ui/md3.h"

enum {
    BOOT_OPEN_END = 120,
    BOOT_REVEAL_START = 64,
    BOOT_REVEAL_END = 176,
    BOOT_TITLE_START = 128,
    BOOT_TITLE_END = 216,
    BOOT_TEXT_END = 64,
    BOOT_FADE_END = 96,
    BOOT_SHRINK_START = 64,
    BOOT_SHRINK_END = 176,
    BOOT_DARK_START = 96,
    BOOT_MIN_SIZE = 8
};

typedef struct WireBootPose {
    uint8_t scale;
    uint8_t reveal;
    uint8_t title;
    uint8_t light;
} WireBootPose;

typedef struct BootView {
    Canvas *canvas;
    const Theme *theme;
    Rect area;
} BootView;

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

static WireBootPose opening_pose(int progress)
{
    return (WireBootPose){
        .scale = eased(progress, 0, BOOT_OPEN_END, MD3_EASE_STANDARD_DECELERATE),
        .reveal = eased(progress, BOOT_REVEAL_START, BOOT_REVEAL_END, MD3_EASE_STANDARD),
        .title = eased(progress, BOOT_TITLE_START, BOOT_TITLE_END, MD3_EASE_STANDARD),
        .light = BRAND_MARK_FULL,
    };
}

static WireBootPose closing_pose(int progress)
{
    return (WireBootPose){
        .scale = folded(progress, BOOT_SHRINK_START, BOOT_SHRINK_END, MD3_EASE_STANDARD_ACCELERATE),
        .reveal = folded(progress, 0, BOOT_FADE_END, MD3_EASE_STANDARD_ACCELERATE),
        .title = folded(progress, 0, BOOT_TEXT_END, MD3_EASE_STANDARD_ACCELERATE),
        .light = folded(progress, BOOT_DARK_START, WIRE_BOOT_ONE, MD3_EASE_STANDARD),
    };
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
    int room = view->area.height - line - view->theme->metrics.padding;
    int size = view->area.width / 2 < room ? view->area.width / 2 : room;
    return size < BOOT_MIN_SIZE ? 0 : size;
}

static void draw_title(const BootView *view, uint8_t title, Rect label, const char *text)
{
    if (title == 0) {
        return;
    }
    const Font *font = view->theme->fonts.title;
    Color color =
        color_between(view->theme->colors.backdrop_bottom, view->theme->colors.text, title,
                      BRAND_MARK_FULL);
    Point pen = {label.x + (label.width - text_width(font, text)) / 2, label_baseline(font, label)};
    Canvas clipped = canvas_clipped(view->canvas, view->area);
    text_draw(&clipped, (TextStyle){font, color, false}, pen, text);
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
    int top = view->area.y + (view->area.height - size - gap - line) / 2;
    Rect box = {view->area.x + (view->area.width - size) / 2, top, size, size};
    Rect label = {view->area.x, top + size + gap, view->area.width, line};
    brand_mark_draw_motion(view->canvas, (BrandMark){box, view->theme->colors.backdrop_bottom,
                                                    BRAND_MARK_FULL, false},
                           (BrandMarkMotion){pose.scale, pose.reveal});
    draw_title(view, pose.title, label, text);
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
