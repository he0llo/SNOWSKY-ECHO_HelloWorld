#include "modules/modules.h"
#include "screens/gallery_screen.h"

static void bind(AppScreens *screens)
{
    const AppScreensContext *context = &screens->context;
    GalleryConfig config = {
        .theme = context->theme,
        .covers = context->covers,
        .player = context->player,
        .settings = context->settings,
        .toast = context->toast,
        .home_art = &screens->home_art,
        .pick_mode = &screens->gallery_pick_mode,
    };
    gallery_screen_init(&screens->modules.gallery.gallery, config);
}

const ScreenModuleEntry GALLERY_MODULE_ENTRY = SCREEN_MODULE_ENTRY(SCREEN_MODULE_GALLERY, bind);
