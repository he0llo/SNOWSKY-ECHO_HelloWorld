#include <stddef.h>
#include <string.h>

#include "app/app.h"
#include "app_internal.h"
#include "app_screens.h"
#include "check.h"
#include "core/i18n.h"
#include "default_theme.h"
#include "fake_hal.h"
#include "fixture_library.h"
#include "home_art.h"
#include "modules/modules.h"
#include "settings_store.h"
#include "spoken_library.h"

enum {
    START_MS = 1000,
    MUSIC = 0,
    SETTINGS = SETTINGS_HOME_SETTINGS_ITEM,
    MORE_AUDIOBOOKS = 0,
    MORE_PODCASTS = 1,
    MORE_NOW_PLAYING = 2,
    MORE_UP_NEXT = 3,
    MORE_MIXTAPES = 4,
    MORE_LISTENING = 5,
    MORE_USB_MODE = 6,
    MORE_CLOCK = 7
};

static AppScreens screens;
static LibraryStore store;
static Player player;
static CoverCache covers;
static FavoritesStore favorites;
static Toast toast;
static SettingsStore settings;
static PowerPolicy power;
static BluetoothLink bluetooth;
static AppOptions options;
static Theme styled;
static bool rescan_requested;
static bool language_requested;
static uint32_t now_ms;

static void build(void)
{
    uint32_t size = 0;
    const uint8_t *bytes = fixture_bytes(&size);
    fake_hal_reset();
    fake_hal_add_file(LIBRARY_STORE_PATH, bytes, size);
    library_store_open(&store);
    styled = BOARD_THEME;
    player = (Player){.library = &store.library};
    screens = (AppScreens){.context = {.options = &options,
                                       .theme = &BOARD_THEME,
                                       .styled_theme = &styled,
                                       .store = &store,
                                       .player = &player,
                                       .settings = &settings,
                                       .favorites = &favorites,
                                       .power = &power,
                                       .toast = &toast,
                                       .covers = &covers,
                                       .rescan_requested = &rescan_requested,
                                       .language_requested = &language_requested,
                                       .bluetooth = &bluetooth}};
    app_screens_init(&screens, screens.context);
}

static int home_rows(void)
{
    return screens.home.model.count(&screens.home);
}

static bool menu_row_is(const MenuScreen *menu, int row, int item)
{
    return strcmp(menu->model.label(menu, row), i18n_text(APP_HOME_ITEMS[item].label)) == 0;
}

static void the_sidebar_holds_music_more_and_settings(void)
{
    settings.settings = settings_defaults();
    build();
    CHECK_EQUAL(HOME_CHIP_COUNT, home_rows());
    CHECK_EQUAL(3, home_rows());
    CHECK(menu_row_is(&screens.home, 0, MUSIC));
    CHECK(strcmp(i18n_text(STR_MORE), screens.home.model.label(&screens.home, HOME_CHIP_MORE)) == 0);
    CHECK_EQUAL(ICON_HUB, screens.home.model.icon(&screens.home, HOME_CHIP_MORE));
    CHECK(menu_row_is(&screens.home, HOME_CHIP_COUNT - 1, SETTINGS));
    CHECK_EQUAL(ICON_SETTINGS, screens.home.model.icon(&screens.home, HOME_CHIP_COUNT - 1));
}

static void the_sidebar_keeps_its_three_rows_whatever_the_saved_home_order(void)
{
    static const uint8_t ORDER[] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
    settings.settings = settings_defaults();
    memcpy(settings.settings.home_order, ORDER, sizeof ORDER);
    settings.settings.home_hidden = 0x3FF;
    build();
    CHECK_EQUAL(3, home_rows());
    CHECK(menu_row_is(&screens.home, 0, MUSIC));
    CHECK(menu_row_is(&screens.home, HOME_CHIP_COUNT - 1, SETTINGS));
}

static void more_opens_from_the_sidebar(void)
{
    settings.settings = settings_defaults();
    build();
    list_view_select(&screens.home.list, HOME_CHIP_MORE, START_MS);
    ScreenAction action = screens.home.screen.handle_key(
        &screens.home, (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_PRESS}, START_MS);
    CHECK(action.target == &screens.more.screen);
}

static void the_more_shelf_lists_every_other_destination(void)
{
    static const int ORDER[] = {MORE_AUDIOBOOKS, MORE_PODCASTS, MORE_NOW_PLAYING, MORE_UP_NEXT,
                                MORE_MIXTAPES,   MORE_LISTENING, MORE_USB_MODE,   MORE_CLOCK};
    settings.settings = settings_defaults();
    build();
    CHECK_EQUAL(MORE_ITEM_COUNT, screens.more.model.count(&screens.more));
    CHECK_EQUAL(8, screens.more.model.count(&screens.more));
    for (int row = 0; row < MORE_ITEM_COUNT; row++) {
        CHECK(menu_row_is(&screens.more, row, ORDER[row]));
    }
    list_view_select(&screens.more.list, MORE_MIXTAPES, START_MS);
    ScreenAction action = screens.more.screen.handle_key(
        &screens.more, (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_PRESS}, START_MS);
    CHECK(action.target == &screens.modules.views.mixtapes.screen);
}

static void the_settings_row_opens_the_settings_shelf(void)
{
    settings.settings = settings_defaults();
    build();
    list_view_select(&screens.home.list, HOME_CHIP_COUNT - 1, START_MS);
    ScreenAction action = screens.home.screen.handle_key(
        &screens.home, (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_PRESS}, START_MS);
    CHECK(action.target == &screens.modules.settings.settings.menu.screen);
}

static void spoken_shelves_are_reachable_from_music_when_present(void)
{
    settings.settings = settings_defaults();
    build();
    CHECK_EQUAL(MUSIC_ITEM_COUNT, screens.music.model.count(&screens.music));
    SpokenLibrary spoken;
    store.library = *spoken_library_open(&spoken);
    store.available = true;
    app_screens_init(&screens, screens.context);
    CHECK_EQUAL(MUSIC_MENU_ITEM_COUNT, screens.music.model.count(&screens.music));
    CHECK_EQUAL(HOME_CHIP_COUNT, home_rows());
    for (int shelf = 0; shelf < 2; shelf++) {
        int row = MUSIC_ITEM_COUNT + shelf;
        StringId label = shelf == 0 ? STR_AUDIOBOOKS : STR_PODCASTS;
        CHECK(strcmp(i18n_text(label), screens.music.model.label(&screens.music, row)) == 0);
        list_view_select(&screens.music.list, row, 0);
        ScreenAction action = screens.music.screen.handle_key(
            &screens.music, (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_PRESS}, START_MS);
        CHECK(action.target != NULL);
        CHECK(strcmp(i18n_text(label), action.target->title) == 0);
    }
    spoken_library_close(&spoken);
}

static void music_opens_on_search_and_lists_the_shelves_after_it(void)
{
    settings.settings = settings_defaults();
    build();
    static const StringId ORDER[] = {STR_SEARCH,       STR_ALBUMS,       STR_ARTISTS,
                                     STR_FAVORITES,    STR_PLAYLISTS,    STR_FOLDERS,
                                     STR_COVER_FLOW,   STR_SMART_LISTS,  STR_ALL_SONGS,
                                     STR_ALBUM_ARTISTS, STR_GENRES,      STR_PERSONAL_TAGS};
    MenuScreen *music = &screens.music;
    CHECK_EQUAL(0, music->list.selected);
    CHECK_EQUAL((int)(sizeof ORDER / sizeof *ORDER), music->model.count(music));
    for (int row = 0; row < MUSIC_ITEM_COUNT; row++) {
        CHECK(strcmp(i18n_text(ORDER[row]), music->model.label(music, row)) == 0);
    }
    CHECK_EQUAL(ICON_SEARCH, music->model.icon(music, 0));
}

static void every_saved_music_start_screen_builds_its_path(void)
{
    settings.settings = settings_defaults();
    build();
    static const StartScreen starts[] = {START_ALBUMS, START_ARTISTS, START_FAVORITES,
                                         START_PLAYLISTS, START_COVER_FLOW};
    Screen *path[START_PATH_CAPACITY];
    for (unsigned index = 0; index < sizeof starts / sizeof starts[0]; index++) {
        CHECK_EQUAL(START_PATH_CAPACITY, app_screens_start_path(&screens, starts[index], path));
        CHECK(path[0] == &screens.music.screen);
        CHECK(path[1] != NULL);
    }
    store.available = false;
    CHECK_EQUAL(0, app_screens_start_path(&screens, START_ARTISTS, path));
}

static void the_now_playing_start_screen_opens_now_playing(void)
{
    settings.settings = settings_defaults();
    build();
    player.has_track = true;
    Screen *path[START_PATH_CAPACITY];
    CHECK_EQUAL(1, app_screens_start_path(&screens, START_NOW_PLAYING, path));
    CHECK(path[0] == &screens.now_playing.screen);
    CHECK_EQUAL(HOME_CHIP_MORE, screens.home.list.selected);
}

static void missing_screen_modules_return_safe_fallbacks(void)
{
    settings.settings = settings_defaults();
    build();
    Screen *opened = browse_pool_open(&screens.browse, 0, browse_root_query(BROWSE_ALL_SONGS));
    BrowseScreen *browse = opened->context;
    fake_hal_break_module(SCREEN_MODULE_LIBRARY, true);
    CHECK(screens.browse.config.options(screens.browse.config.tools_context, browse) == NULL);
    fake_hal_set_restart_pending(true);
    CHECK(screens.browse.config.play_group(screens.browse.config.tools_context, browse) == NULL);
    CHECK(screens.browse.config.info(screens.browse.config.tools_context, 0) == NULL);
    CHECK(screens.browse.config.tags(screens.browse.config.tools_context, 0) == NULL);
    CHECK_EQUAL(SCREEN_ACTION_NONE,
                screens.music_items[MUSIC_ITEM_COUNT - 2].select(&screens).type);
    CHECK_EQUAL(SCREEN_ACTION_NONE,
                screens.music_items[MUSIC_ITEM_COUNT - 1].select(&screens).type);
    screens.context.toast = NULL;
    CHECK(screens.browse.config.info(screens.browse.config.tools_context, 0) == NULL);
    ScreenAction artist =
        app_screens_artist_keys(&screens.modules.playing.cover_flow,
                                (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_LONG_PRESS}, 0);
    CHECK_EQUAL(SCREEN_ACTION_NONE, artist.type);
    fake_hal_break_module(SCREEN_MODULE_LIBRARY, false);
    fake_hal_break_module(SCREEN_MODULE_VIEWS, true);
    CHECK(screens.browse.config.manage(screens.browse.config.tools_context, 0, SONG_MANAGE_HIDE) ==
          NULL);
    fake_hal_break_module(SCREEN_MODULE_VIEWS, false);
    fake_hal_break_module(SCREEN_MODULE_PLAYING, true);
    CHECK_EQUAL(LIST_SECTION_BEFORE_LETTERS, screens.browse.config.section(browse, 0));
    ListSections sections = screens.browse.config.sections(browse, 0);
    CHECK_EQUAL(0, sections.first);
    CHECK_EQUAL(0, sections.end);
    fake_hal_break_module(SCREEN_MODULE_PLAYING, false);
    fake_hal_break_module(SCREEN_MODULE_SETTINGS, true);
    CHECK(app_screens_usb_modes(&screens, false) == NULL);
    list_view_select(&screens.more.list, MORE_USB_MODE, 0);
    ScreenAction usb = screens.more.screen.handle_key(
        &screens.more, (KeyEvent){.key = KEY_PLAY, .gesture = KEY_GESTURE_PRESS}, 0);
    CHECK_EQUAL(SCREEN_ACTION_NONE, usb.type);
    fake_hal_break_module(SCREEN_MODULE_SETTINGS, false);
}

static void missing_cover_storage_does_not_walk_every_album(void)
{
    static FixtureLibrary fixture;
    Library *library = fixture_library_open(&fixture);
    LibraryStore library_store = {.library = *library, .available = true};
    CoverCache cache = {.library = &library_store.library};
    HomeArt art;
    Player idle = {0};
    home_art_init(&art, &cache, &library_store, &idle, &BOARD_THEME);
    int before = fixture.memory.reads;
    home_art_update(&art, 1000);
    CHECK(fixture.memory.reads - before <= 8);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_sidebar_holds_music_more_and_settings),
        TEST_CASE(the_sidebar_keeps_its_three_rows_whatever_the_saved_home_order),
        TEST_CASE(more_opens_from_the_sidebar),
        TEST_CASE(the_more_shelf_lists_every_other_destination),
        TEST_CASE(the_settings_row_opens_the_settings_shelf),
                                TEST_CASE(spoken_shelves_are_reachable_from_music_when_present),
        TEST_CASE(music_opens_on_search_and_lists_the_shelves_after_it),
        TEST_CASE(every_saved_music_start_screen_builds_its_path),
        TEST_CASE(the_now_playing_start_screen_opens_now_playing),
        TEST_CASE(missing_screen_modules_return_safe_fallbacks),
        TEST_CASE(missing_cover_storage_does_not_walk_every_album),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
