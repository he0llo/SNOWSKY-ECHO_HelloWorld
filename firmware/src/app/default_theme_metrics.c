#include "default_theme.h"

#include "fonts/fonts.h"
#include "hal/display.h"

enum {
    HEADER_HEIGHT = 30,
    LANDSCAPE_HEADER_INSET = 84,
    COMPACT_HEADER_HEIGHT = 22
};

#define THEME_COLORS                                                                               \
    {                                                                                              \
        .background = COLOR_RGB(8, 12, 16),                                                        \
        .text = COLOR_RGB(222, 226, 238),                                                          \
        .text_secondary = COLOR_RGB(189, 198, 222),                                                \
        .text_tertiary = COLOR_RGB(148, 161, 189),                                                 \
        .selection_background = COLOR_RGB(41, 52, 65),                                             \
        .selection_top = COLOR_RGB(115, 137, 172),                                                 \
        .selection_shine = COLOR_RGB(148, 182, 230),                                               \
        .selection_text = COLOR_RGB(205, 218, 238),                                                \
        .header_background = COLOR_RGB(16, 20, 24),                                                \
        .header_top = COLOR_RGB(24, 28, 32),                                                       \
        .header_text = COLOR_RGB(222, 226, 238),                                                   \
        .divider = COLOR_RGB(16, 20, 24),                                                          \
        .scrollbar_thumb = COLOR_RGB(131, 141, 156),                                               \
        .danger = COLOR_RGB(255, 149, 139),                                                        \
        .success = COLOR_RGB(139, 250, 180),                                                       \
        .chevron = COLOR_RGB(189, 198, 222),                                                       \
        .accent = COLOR_RGB(164, 198, 255),                                                        \
        .accent_alt = COLOR_RGB(255, 157, 180),                                                    \
        .backdrop_top = COLOR_RGB(32, 48, 74),                                                     \
        .backdrop_bottom = COLOR_RGB(0, 4, 16),                                                    \
    }

const Theme ECHO_THEME = {
    .colors = THEME_COLORS,
    .appearance = APPEARANCE_THEME_COUNT,
    .fonts =
        {
            .title = &FONT_INTER_SEMIBOLD_22,
            .body = &FONT_INTER_REGULAR_22,
            .small = &FONT_INTER_REGULAR_16,
            .header = &FONT_INTER_SEMIBOLD_22,
        },
    .metrics =
        {
            .screen_width = HAL_DISPLAY_WIDTH,
            .screen_height = HAL_DISPLAY_HEIGHT,
            .header_height = HEADER_HEIGHT,
            .header_inset = LANDSCAPE_HEADER_INSET,
            .row_height = 32,
            .padding = 12,
            .scrollbar_width = 4,
            .scrollbar_inset = 2,
            .detail_gap = 10,
            .status_icon_size = 14,
            .text_size = TEXT_SIZE_MEDIUM,
        },
    .marquee = {.pause_ms = 1200, .speed_px_per_s = 56, .gap_px = 40},
};

const Theme ECHO_NOTICE_THEME = {
    .colors = THEME_COLORS,
    .appearance = APPEARANCE_THEME_COUNT,
    .fonts =
        {
            .title = &FONT_INTER_REGULAR_16,
            .body = &FONT_INTER_REGULAR_16,
            .small = &FONT_INTER_REGULAR_16,
            .header = &FONT_INTER_REGULAR_16,
        },
    .metrics =
        {
            .screen_width = HAL_DISPLAY_WIDTH,
            .screen_height = HAL_DISPLAY_HEIGHT,
            .header_height = HEADER_HEIGHT,
            .header_inset = LANDSCAPE_HEADER_INSET,
            .row_height = 32,
            .padding = 12,
            .scrollbar_width = 4,
            .scrollbar_inset = 2,
            .detail_gap = 10,
            .status_icon_size = 14,
            .text_size = TEXT_SIZE_MEDIUM,
        },
    .marquee = {.pause_ms = 1200, .speed_px_per_s = 56, .gap_px = 40},
};

typedef struct ThemeTextSize {
    const Font *title;
    const Font *body;
    int row_height;
    int detail_gap;
} ThemeTextSize;

static const ThemeTextSize TEXT_SIZES[TEXT_SIZE_COUNT] = {
    {&FONT_INTER_SEMIBOLD_18, &FONT_INTER_REGULAR_18, 24, 8},
    {&FONT_INTER_SEMIBOLD_22, &FONT_INTER_REGULAR_22, 32, 12},
    {&FONT_INTER_SEMIBOLD_26, &FONT_INTER_REGULAR_26, 38, 16},
};

void default_theme_set_text_size(Theme *theme, TextSize size)
{
    int index = (int)size < TEXT_SIZE_COUNT ? (int)size : TEXT_SIZE_MEDIUM;
    theme->fonts.title = TEXT_SIZES[index].title;
    theme->fonts.body = TEXT_SIZES[index].body;
    theme->metrics.row_height = TEXT_SIZES[index].row_height;
    theme->metrics.detail_gap = TEXT_SIZES[index].detail_gap;
    theme->metrics.text_size = index;
}

void default_theme_set_orientation(Theme *theme, Orientation orientation)
{
    bool portrait = orientation != ORIENTATION_LANDSCAPE;
    ThemeMetrics *metrics = &theme->metrics;
    metrics->screen_width = portrait ? HAL_DISPLAY_SHORT_SIDE : HAL_DISPLAY_LONG_SIDE;
    metrics->screen_height = portrait ? HAL_DISPLAY_LONG_SIDE : HAL_DISPLAY_SHORT_SIDE;
    metrics->header_height = theme->status_bar_compact ? COMPACT_HEADER_HEIGHT : HEADER_HEIGHT;
    metrics->header_inset = portrait ? metrics->padding : LANDSCAPE_HEADER_INSET;
}

void default_theme_set_status_bar(Theme *theme, bool compact)
{
    theme->status_bar_compact = compact;
    theme->fonts.header = TEXT_SIZES[compact ? TEXT_SIZE_SMALL : TEXT_SIZE_MEDIUM].title;
    theme->metrics.status_icon_size = compact ? 10 : 14;
    theme->metrics.row_height =
        TEXT_SIZES[theme->metrics.text_size].row_height -
        (compact ? (theme->metrics.text_size == TEXT_SIZE_SMALL ? 1 : 2) : 0);
    theme->metrics.header_height = compact ? COMPACT_HEADER_HEIGHT : HEADER_HEIGHT;
}
