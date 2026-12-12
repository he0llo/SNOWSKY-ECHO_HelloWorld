#pragma once

#include "gfx/canvas.h"
#include "player.h"
#include "settings_store.h"
#include "ui/screen.h"
#include "ui/theme.h"

typedef struct VolumeConfig {
    Player *player;
    SettingsStore *store;
    const Theme *theme;
} VolumeConfig;

typedef struct VolumeScreen {
    Screen screen;
    VolumeConfig config;
} VolumeScreen;

Screen *volume_screen_init(VolumeScreen *volume, VolumeConfig config);
ScreenAction volume_screen_open(void *context);
int volume_screen_level(const VolumeScreen *volume);
