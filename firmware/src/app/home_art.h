#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cover_cache.h"
#include "gfx/canvas.h"
#include "library_store.h"
#include "player.h"
#include "settings/settings.h"
#include "ui/theme.h"

enum {
    HOME_ART_CYCLE_MS = 5000,
    HOME_RING_BARS = 24
};

extern const char HOME_PIC_PATH[];

typedef struct HomeArt {
    CoverCache *covers;
    const LibraryStore *store;
    Player *player;
    const Theme *theme;
    const Settings *settings;
    bool cycling;
    bool has_album;
    uint16_t album;
    uint32_t next_change_ms;
    uint16_t shown_track;
    uint16_t shown_album;
    bool metadata_known;
    bool metadata_track;
    bool tracked;
    uint16_t cover_album;
    bool cover_tried;
    bool pic_loaded;
    bool pic_tried;
    uint8_t ring_bars[HOME_RING_BARS];
    uint32_t ring_ms;
    char title[96];
    char artist[96];
    char album_name[96];
    uint8_t module;
    bool unavailable;
} HomeArt;

void home_art_init(HomeArt *art, CoverCache *covers, const LibraryStore *store, Player *player,
                   const Theme *theme);
void home_art_update(void *context, uint32_t now_ms);
void home_art_draw(void *context, Canvas *canvas, Rect area);

void home_art_draw_backdrop(Canvas *canvas, Rect area, const Theme *theme);
