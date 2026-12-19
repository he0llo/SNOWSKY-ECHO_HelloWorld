#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/canvas.h"
#include "gfx/image.h"
#include "ui/theme.h"

enum {
    DYNAMIC_ISLAND_TITLE_CAPACITY = 64,
    DYNAMIC_ISLAND_ARTIST_CAPACITY = 48,
    DYNAMIC_ISLAND_MORPH_MS = 260,
    DYNAMIC_ISLAND_ENTER_MS = 240,
    DYNAMIC_ISLAND_FEEDBACK_MS = 220,
    DYNAMIC_ISLAND_PULSE_MS = 180
};

typedef enum DynamicIslandFeedback {
    DYNAMIC_ISLAND_FEEDBACK_NONE,
    DYNAMIC_ISLAND_FEEDBACK_PREVIOUS,
    DYNAMIC_ISLAND_FEEDBACK_TOGGLE,
    DYNAMIC_ISLAND_FEEDBACK_NEXT
} DynamicIslandFeedback;

typedef struct DynamicIsland {
    bool visible;
    bool expanded;
    bool morphing;
    uint32_t morph_start_ms;
    uint32_t enter_start_ms;
    uint32_t feedback_ms;
    uint8_t feedback;
    uint16_t cached_track;
    uint16_t cached_album;
    bool meta_valid;
    char title[DYNAMIC_ISLAND_TITLE_CAPACITY];
    char artist[DYNAMIC_ISLAND_ARTIST_CAPACITY];
} DynamicIsland;

typedef struct DynamicIslandView {
    const char *title;
    const char *artist;
    const Image *cover;
    uint32_t position_ms;
    uint32_t duration_ms;
    uint32_t now_ms;
    bool playing;
} DynamicIslandView;

void dynamic_island_reset(DynamicIsland *island);
void dynamic_island_sync(DynamicIsland *island, bool has_track, bool playing, uint32_t now_ms);
void dynamic_island_open(DynamicIsland *island, uint32_t now_ms);
void dynamic_island_close(DynamicIsland *island, uint32_t now_ms);
void dynamic_island_feedback(DynamicIsland *island, DynamicIslandFeedback feedback,
                             uint32_t now_ms);
bool dynamic_island_animating(const DynamicIsland *island, uint32_t now_ms);
void dynamic_island_settle(DynamicIsland *island, bool playing, uint32_t now_ms);
Rect dynamic_island_bounds(const DynamicIsland *island, const Theme *theme, uint32_t now_ms);
void dynamic_island_draw(const DynamicIsland *island, Canvas *canvas, const Theme *theme,
                         const DynamicIslandView *view);
