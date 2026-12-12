#pragma once

#include <stdbool.h>

#include "gfx/canvas.h"
#include "gfx/color.h"
#include "gfx/font.h"
#include "gfx/rect.h"
#include "ui/marquee.h"

enum {
    THEME_MAX_ROWS = 13,
    THEME_ART_HOME = 1,
    THEME_ART_NOW_PLAYING = 2,
    THEME_ART_LIST = 3,
    THEME_ART_SPLASH = 4,
    THEME_ART_CASSETTE_LABEL = 5,
    THEME_ART_ICON = 256,
    THEME_HEADER_SECONDARY_ALPHA = 10
};

typedef struct ThemeArtRequest {
    Rect area;
    uint16_t slot;
    uint8_t orientation;
    uint8_t text_size;
} ThemeArtRequest;

typedef enum ThemeRole {
    THEME_ROLE_SURFACE,
    THEME_ROLE_SURFACE_LOW,
    THEME_ROLE_SURFACE_CONTAINER,
    THEME_ROLE_SURFACE_HIGH,
    THEME_ROLE_SURFACE_HIGHEST,
    THEME_ROLE_SURFACE_CONTAINER_LOWEST,
    THEME_ROLE_SURFACE_DIM,
    THEME_ROLE_SURFACE_BRIGHT,
    THEME_ROLE_SURFACE_VARIANT,
    THEME_ROLE_ON_SURFACE,
    THEME_ROLE_ON_SURFACE_VARIANT,
    THEME_ROLE_OUTLINE,
    THEME_ROLE_OUTLINE_VARIANT,
    THEME_ROLE_PRIMARY,
    THEME_ROLE_ON_PRIMARY,
    THEME_ROLE_PRIMARY_CONTAINER,
    THEME_ROLE_ON_PRIMARY_CONTAINER,
    THEME_ROLE_SECONDARY,
    THEME_ROLE_ON_SECONDARY,
    THEME_ROLE_SECONDARY_CONTAINER,
    THEME_ROLE_ON_SECONDARY_CONTAINER,
    THEME_ROLE_TERTIARY,
    THEME_ROLE_ON_TERTIARY,
    THEME_ROLE_TERTIARY_CONTAINER,
    THEME_ROLE_ON_TERTIARY_CONTAINER,
    THEME_ROLE_ERROR,
    THEME_ROLE_ON_ERROR,
    THEME_ROLE_ERROR_CONTAINER,
    THEME_ROLE_ON_ERROR_CONTAINER,
    THEME_ROLE_SUCCESS,
    THEME_ROLE_ON_SUCCESS,
    THEME_ROLE_SUCCESS_CONTAINER,
    THEME_ROLE_ON_SUCCESS_CONTAINER,
    THEME_ROLE_SKY,
    THEME_ROLE_SKY_SURFACE,
    THEME_ROLE_COUNT
} ThemeRole;

typedef struct ThemeColors {
    Color background;
    Color text;
    Color text_secondary;
    Color text_tertiary;
    Color selection_background;
    Color selection_top;
    Color selection_shine;
    Color selection_text;
    Color header_background;
    Color header_top;
    Color header_text;
    Color divider;
    Color scrollbar_thumb;
    Color danger;
    Color success;
    Color chevron;
    Color accent;
    Color accent_alt;
    Color backdrop_top;
    Color backdrop_bottom;
    Color roles[THEME_ROLE_COUNT];
} ThemeColors;

typedef struct ThemeFonts {
    const Font *title;
    const Font *body;
    const Font *small;
    const Font *header;
} ThemeFonts;

typedef struct ThemeMetrics {
    int screen_width;
    int screen_height;
    int header_height;
    int header_inset;
    int row_height;
    int padding;
    int scrollbar_width;
    int scrollbar_inset;
    int detail_gap;
    int status_icon_size;
    int text_size;
} ThemeMetrics;

typedef struct HeaderRoom {
    int16_t left;
    int16_t right;
    int16_t shift;
} HeaderRoom;

typedef enum ThemeSceneTarget {
    THEME_SCENE_HORIZON,
    THEME_SCENE_SUN_RADIUS,
    THEME_SCENE_SLATS,
    THEME_SCENE_FLOOR_LINES,
    THEME_SCENE_RAYS,
    THEME_SCENE_PULSE,
    THEME_SCENE_TARGETS
} ThemeSceneTarget;

typedef struct ThemeVisualStyle {
    uint16_t wait_frame_ms;
    uint16_t scene_mask;
    uint8_t scene[THEME_SCENE_TARGETS];
} ThemeVisualStyle;

typedef struct Theme {
    ThemeColors colors;
    ThemeFonts fonts;
    ThemeMetrics metrics;
    MarqueeTiming marquee;
    uint8_t appearance;
    bool status_bar_compact;
    bool horizon;
    bool header_rule;
    void *art_context;
    bool (*draw_art)(const struct Theme *theme, Canvas *canvas, int slot, Rect area);
    HeaderRoom header_room;
    const ThemeVisualStyle *visual_style;
} Theme;

Rect theme_header_area(const Theme *theme);
Rect theme_content_area(const Theme *theme);
int theme_visible_rows(const Theme *theme);
bool theme_is_portrait(const Theme *theme);
Color theme_selection_fill(const Theme *theme);
bool theme_art_draw(const Theme *theme, Canvas *canvas, int slot, Rect area);
void theme_background_draw(const Theme *theme, Canvas *canvas, int slot, Rect area);
