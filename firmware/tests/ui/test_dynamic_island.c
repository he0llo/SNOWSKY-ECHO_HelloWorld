#include "check.h"
#include "ui/dynamic_island.h"
#include "ui/md3.h"
#include "ui_test_canvas.h"
#include "ui_test_theme.h"

enum {
    NOW_MS = 1000,
    LANDSCAPE_WIDTH = 480,
    LANDSCAPE_HEIGHT = 222,
    HEADER_H = 30
};

static Color screen_pixels[LANDSCAPE_WIDTH * LANDSCAPE_HEIGHT];

static Theme board_sized_theme(bool portrait)
{
    Theme theme = TEST_THEME;
    theme.metrics.screen_width = portrait ? LANDSCAPE_HEIGHT : LANDSCAPE_WIDTH;
    theme.metrics.screen_height = portrait ? LANDSCAPE_WIDTH : LANDSCAPE_HEIGHT;
    theme.metrics.header_height = HEADER_H;
    theme.metrics.padding = 12;
    theme.metrics.status_icon_size = 14;
    return theme;
}

static Canvas make_canvas(const Theme *theme)
{
    Rect area = {0, 0, theme->metrics.screen_width, theme->metrics.screen_height};
    Canvas canvas = canvas_make(screen_pixels, area);
    canvas_clear(&canvas, theme->colors.background);
    return canvas;
}

static void a_new_island_is_hidden(void)
{
    DynamicIsland island = {0};
    CHECK(!island.visible);
    CHECK(!island.expanded);
}

static void selected_track_shows_compact_island_even_when_paused(void)
{
    DynamicIsland island = {0};
    dynamic_island_sync(&island, false, false, NOW_MS);
    CHECK(!island.visible);
    dynamic_island_sync(&island, true, false, NOW_MS);
    CHECK(island.visible);
    CHECK(!island.expanded);
    CHECK(dynamic_island_animating(&island, NOW_MS));
    CHECK(!dynamic_island_animating(&island, NOW_MS + DYNAMIC_ISLAND_ENTER_MS));
    dynamic_island_sync(&island, true, true, NOW_MS + 300);
    CHECK(island.visible);
    dynamic_island_sync(&island, true, false, NOW_MS + 500);
    CHECK(island.visible);
    dynamic_island_sync(&island, false, false, NOW_MS + 700);
    CHECK(!island.visible);
}

static void expanding_island_is_not_fullscreen_and_stays_open_while_paused(void)
{
    Theme theme = board_sized_theme(false);
    DynamicIsland island = {0};
    dynamic_island_sync(&island, true, true, NOW_MS);
    Rect compact = dynamic_island_bounds(&island, &theme, NOW_MS + DYNAMIC_ISLAND_ENTER_MS);
    dynamic_island_open(&island, NOW_MS + 500);
    CHECK(island.visible);
    CHECK(island.expanded);
    CHECK(dynamic_island_animating(&island, NOW_MS + 500));
    uint32_t settled = NOW_MS + 500 + DYNAMIC_ISLAND_MORPH_MS;
    dynamic_island_settle(&island, false, settled);
    dynamic_island_sync(&island, true, false, settled);
    CHECK(island.visible);
    CHECK(island.expanded);
    Rect expanded = dynamic_island_bounds(&island, &theme, settled);
    CHECK(expanded.width > compact.width);
    CHECK(expanded.height > compact.height);
    CHECK(expanded.width < theme.metrics.screen_width);
    CHECK(expanded.height < theme.metrics.screen_height);
}

static void collapsing_island_returns_to_compact_when_track_selected(void)
{
    DynamicIsland island = {0};
    dynamic_island_open(&island, NOW_MS);
    dynamic_island_settle(&island, true, NOW_MS + DYNAMIC_ISLAND_MORPH_MS);
    dynamic_island_close(&island, NOW_MS + 400);
    CHECK(!island.expanded);
    CHECK(island.visible);
    CHECK(island.morphing);
    dynamic_island_settle(&island, true, NOW_MS + 400 + DYNAMIC_ISLAND_MORPH_MS);
    CHECK(!island.morphing);
    CHECK(island.visible);
    dynamic_island_open(&island, NOW_MS + 800);
    dynamic_island_close(&island, NOW_MS + 900);
    dynamic_island_settle(&island, false, NOW_MS + 900 + DYNAMIC_ISLAND_MORPH_MS);
    CHECK(island.visible);
}

static void feedback_expires_after_its_window(void)
{
    DynamicIsland island = {0};
    dynamic_island_open(&island, NOW_MS);
    uint32_t after = NOW_MS + DYNAMIC_ISLAND_MORPH_MS;
    dynamic_island_settle(&island, true, after);
    dynamic_island_feedback(&island, DYNAMIC_ISLAND_FEEDBACK_NEXT, after);
    CHECK(dynamic_island_animating(&island, after));
    dynamic_island_settle(&island, true, after + DYNAMIC_ISLAND_FEEDBACK_MS);
    CHECK_EQUAL(DYNAMIC_ISLAND_FEEDBACK_NONE, island.feedback);
    CHECK(!dynamic_island_animating(&island, after + DYNAMIC_ISLAND_FEEDBACK_MS));
}

static void compact_and_expanded_render_in_both_orientations(void)
{
    for (int portrait = 0; portrait < 2; portrait++) {
        Theme theme = board_sized_theme(portrait != 0);
        DynamicIsland island = {0};
        dynamic_island_sync(&island, true, true, NOW_MS);
        uint32_t compact_ms = NOW_MS + DYNAMIC_ISLAND_ENTER_MS;
        DynamicIslandView view = {
            .title = "AB",
            .artist = "AB",
            .position_ms = 30000,
            .duration_ms = 120000,
            .now_ms = compact_ms,
            .playing = true,
        };
        Canvas canvas = make_canvas(&theme);
        dynamic_island_draw(&island, &canvas, &theme, &view);
        Rect pill = dynamic_island_bounds(&island, &theme, compact_ms);
        CHECK(pill.x >= 0 && pill.y >= 0);
        CHECK(pill.x + pill.width <= theme.metrics.screen_width);
        CHECK(ui_test_area_has_color(&canvas, pill,
                                     md3_surface(&theme, MD3_LEVEL_SURFACE_HIGHEST)));
        CHECK(ui_test_area_has_color(&canvas, pill, md3_primary(&theme)));
        dynamic_island_open(&island, compact_ms);
        uint32_t open_ms = compact_ms + DYNAMIC_ISLAND_MORPH_MS;
        dynamic_island_settle(&island, true, open_ms);
        view.now_ms = open_ms;
        canvas = make_canvas(&theme);
        dynamic_island_draw(&island, &canvas, &theme, &view);
        Rect card = dynamic_island_bounds(&island, &theme, open_ms);
        CHECK(card.x >= 0 && card.y >= 0);
        CHECK(card.x + card.width <= theme.metrics.screen_width);
        CHECK(card.y + card.height <= theme.metrics.screen_height);
        CHECK(ui_test_area_has_color(&canvas, card, md3_primary_container(&theme)));
        CHECK(ui_test_area_has_color(&canvas, card, md3_on_surface(&theme)));
    }
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_new_island_is_hidden),
        TEST_CASE(selected_track_shows_compact_island_even_when_paused),
        TEST_CASE(expanding_island_is_not_fullscreen_and_stays_open_while_paused),
        TEST_CASE(collapsing_island_returns_to_compact_when_track_selected),
        TEST_CASE(feedback_expires_after_its_window),
        TEST_CASE(compact_and_expanded_render_in_both_orientations),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
