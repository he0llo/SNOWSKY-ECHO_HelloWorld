#include <stddef.h>

#include "check.h"
#include "cover_cache.h"
#include "default_theme.h"
#include "fake_hal.h"
#include "fixture_library.h"
#include "gfx/canvas.h"
#include "home_art.h"
#include "library_store.h"
#include "player.h"

enum {
    AREA_WIDTH = 260,
    AREA_HEIGHT = 200,
    RED_ALBUM = 0,
    BARE_ALBUM = 1,
    BLUE_ALBUM = 2,
    RED = 0xF800,
    BLUE = 0x001F,
    BACKDROP = 0x1234,
    PIXEL_COUNT = AREA_WIDTH * AREA_HEIGHT
};

static FixtureLibrary fixture;
static LibraryStore store;
static CoverCache covers;
static Player player;
static uint16_t pixels[PIXEL_COUNT];
static Canvas canvas;

static void set_up(void)
{
    uint32_t size = 0;
    const uint8_t *bytes = fixture_covers_bytes(&size);
    fake_hal_reset();
    fake_hal_add_file("/" FIRMWARE_DATA_DIRECTORY "/covers.bin", bytes, size);
    store = (LibraryStore){.library = *fixture_library_open(&fixture), .available = true};
    cover_cache_open(&covers, &store.library);
    player = (Player){.library = &store.library};
    canvas = canvas_make((Color *)pixels, (Rect){0, 0, AREA_WIDTH, AREA_HEIGHT});
    canvas_clear(&canvas, BACKDROP);
}

static bool canvas_has(Color color)
{
    for (int index = 0; index < PIXEL_COUNT; index++) {
        if (canvas.pixels[index] == color) {
            return true;
        }
    }
    return false;
}

static HomeArt card(bool tracked, uint16_t album)
{
    HomeArt art;
    home_art_init(&art, &covers, &store, &player, &BOARD_THEME);
    art.tracked = tracked;
    art.album = album;
    return art;
}

static void draw(const HomeArt *art)
{
    HomeArt copy = *art;
    home_art_draw(&copy, &canvas, (Rect){0, 0, AREA_WIDTH, AREA_HEIGHT});
}

static void the_card_paints_the_playing_album_cover(void)
{
    set_up();
    HomeArt art = card(true, BLUE_ALBUM);
    draw(&art);
    CHECK(canvas_has(BLUE));
}

static void the_card_paints_the_cover_of_an_album_with_no_track_number(void)
{
    set_up();
    HomeArt art = card(true, RED_ALBUM);
    draw(&art);
    CHECK(canvas_has(RED));
}

static void an_album_without_art_keeps_the_note_icon(void)
{
    set_up();
    HomeArt art = card(true, BARE_ALBUM);
    draw(&art);
    CHECK(!canvas_has(RED));
    CHECK(!canvas_has(BLUE));
}

static void nothing_playing_keeps_the_note_icon(void)
{
    set_up();
    HomeArt art = card(false, BLUE_ALBUM);
    draw(&art);
    CHECK(!canvas_has(BLUE));
}

static void a_new_track_paints_its_own_cover(void)
{
    set_up();
    HomeArt art = card(true, BLUE_ALBUM);
    draw(&art);
    CHECK(canvas_has(BLUE));
    canvas_clear(&canvas, BACKDROP);
    art.album = RED_ALBUM;
    draw(&art);
    CHECK(canvas_has(RED));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_card_paints_the_playing_album_cover),
        TEST_CASE(the_card_paints_the_cover_of_an_album_with_no_track_number),
        TEST_CASE(an_album_without_art_keeps_the_note_icon),
        TEST_CASE(nothing_playing_keeps_the_note_icon),
        TEST_CASE(a_new_track_paints_its_own_cover),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
