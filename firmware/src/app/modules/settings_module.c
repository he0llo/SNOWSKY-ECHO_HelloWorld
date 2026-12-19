#include "app/app.h"
#include "modules/modules.h"
#include "settings_actions.h"

#include <stddef.h>

#include "core/i18n.h"
#include "core/string_builder.h"
#include "hal/clock.h"
#include "language_source.h"

static Screen *pick_home_picture(void *context)
{
    return app_screens_prepare_gallery(context, true);
}

static void bind(AppScreens *screens)
{
    const AppScreensContext *context = &screens->context;
    SettingsModuleScreens *own = &screens->modules.settings;
    SettingsContext settings = {
        .store = context->settings,
        .equalizer = &screens->modules.equalizer.browser.choice.screen,
        .graphic = &screens->modules.equalizer.graphic.screen,
        .parametric = &screens->modules.equalizer.parametric.screen,
        .card_format = &screens->modules.format.card.screen,
        .format_prepare = app_release_audio,
        .reload = app_reload,
        .headphones = context->headphones,
        .player = context->player,
        .power = context->power,
        .toast = context->toast,
        .rescan_requested = context->rescan_requested,
        .covers_requested = context->covers_requested,
        .language_requested = context->language_requested,
        .library = context->store,
        .bluetooth = &own->bluetooth,
        .theme = context->styled_theme,
        .pick_home_picture = pick_home_picture,
        .app_screens = screens,
        .home_art = &screens->home_art,
    };
    bluetooth_screen_init(&own->bluetooth, context->bluetooth, context->theme);
    own->bluetooth.player = context->player;
    settings_screens_init(&own->settings, settings, context->theme);
    own->settings.about = &app_screens_about(screens)->diagnostics.screen;
}

static Screen *language_row(AppScreens *screens)
{
    SettingsScreens *settings = &screens->modules.settings.settings;
    list_view_select(&settings->menu.list, SETTINGS_GROUP_LANGUAGE, 0);
    return &settings->menu.screen;
}

static Screen *usb_modes(AppScreens *screens, bool prompt)
{
    return settings_screens_usb_modes(&screens->modules.settings.settings, prompt);
}

static ScreenAction menu_hold(AppScreens *screens, uint8_t action)
{
    SettingsScreens *settings = &screens->modules.settings.settings;
    if (action == 4) {
        SettingsContext *context = &settings->context;
        int next =
            settings_action_current_shuffle(context) == SHUFFLE_OFF ? SHUFFLE_SONGS : SHUFFLE_OFF;
        settings_action_choose_shuffle(context, next);
        if (settings_action_current_shuffle(context) == next) {
            StringBuilder message = string_builder_make(context->message, sizeof context->message);
            string_builder_append(&message, i18n_text(STR_SHUFFLE));
            string_builder_append_char(&message, ':');
            string_builder_append_char(&message, ' ');
            string_builder_append(&message,
                                  i18n_text(next == SHUFFLE_OFF ? STR_OFF : STR_SHUFFLE_SONGS));
            toast_show(context->toast, message.buffer, hal_clock_milliseconds());
        }
        return screen_action_pop_to_root();
    }
    if (action == 5) {
        return settings_screens_sleep(settings);
    }
    Screen *screen = action == 2 ? &screens->modules.playing.up_next.screen
                                 : &screens->modules.equalizer.quick_settings.screen;
    return screen_action_push(screen);
}

#ifdef ECHO_DEVICE_OVERLAYS
static void reload(AppScreens *screens)
{
    SettingsScreens *settings = &screens->modules.settings.settings;
    const ScreenStack *stack = screens->context.stack;
    for (int index = 0; stack != NULL && index < stack->depth; index++) {
        if (stack->screens[index] == &settings->language.screen) {
            settings_screens_restore_languages(settings);
            break;
        }
    }
}
#endif

const SettingsModuleEntry SETTINGS_MODULE_ENTRY = {
#ifdef ECHO_DEVICE_OVERLAYS
    .module = SCREEN_MODULE_PLAIN_RELOADING_ENTRY(SCREEN_MODULE_SETTINGS, bind, reload),
#else
    .module = SCREEN_MODULE_PLAIN_ENTRY(SCREEN_MODULE_SETTINGS, bind),
#endif
    .menu_hold = menu_hold,
    .language_row = language_row,
    .usb_modes = usb_modes,
#ifdef ECHO_DEBUG_LOOP
    .choose_tables = &SETTINGS_CHOOSE_TABLES,
#endif
    .dac_headphones = headphone_store_choose_for_dac,
    .file_sound = language_source_file_sound,
};
