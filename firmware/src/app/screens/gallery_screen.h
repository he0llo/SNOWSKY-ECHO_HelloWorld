#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cover_cache.h"
#include "home_art.h"
#include "player.h"
#include "settings_store.h"
#include "ui/list_view.h"
#include "ui/screen.h"
#include "ui/theme.h"
#include "ui/toast.h"

enum {
    GALLERY_PATH_CAPACITY = 256,
    HOME_PIC_HEADER_BYTES = 4,
    HOME_PIC_RESERVE_BYTES = 102400
};

extern const char HOME_PIC_PATH[];

typedef struct GalleryConfig {
    const Theme *theme;
    CoverCache *covers;
    Player *player;
    SettingsStore *settings;
    Toast *toast;
    HomeArt *home_art;
    const bool *pick_mode;
} GalleryConfig;

typedef struct GalleryScreen {
    Screen screen;
    ListView list;
    GalleryConfig config;
    bool pick_mode;
    bool viewing;
    bool loaded;
    uint16_t count;
    uint16_t current;
    char dir_path[GALLERY_PATH_CAPACITY];
} GalleryScreen;

Screen *gallery_screen_init(GalleryScreen *gallery, GalleryConfig config);
