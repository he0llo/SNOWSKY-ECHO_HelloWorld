#include "check.h"
#include "ui/md3.h"
#include "ui_test_canvas.h"
#include "ui_test_theme.h"

#include "gfx/color.h"

enum {
    SAMPLE_WHITE = 0xFFFF,
    SAMPLE_BLACK = 0x0000,
    LADDER_WIDTH = 40,
    LADDER_HEIGHT = 20
};

static void the_base_surface_is_the_background_itself(void)
{
    CHECK_EQUAL(TEST_THEME.colors.background, md3_surface(&TEST_THEME, MD3_LEVEL_SURFACE));
}

static void every_surface_level_is_at_least_as_lifted_as_the_one_before(void)
{
    int previous = -1;
    for (int level = 0; level < MD3_LEVEL_COUNT; level++) {
        int luma = color_luma(md3_surface(&TEST_THEME, (Md3Level)level));
        CHECK(luma >= previous);
        previous = luma;
    }
    CHECK(color_luma(md3_surface(&TEST_THEME, MD3_LEVEL_SURFACE_HIGHEST)) >
          color_luma(md3_surface(&TEST_THEME, MD3_LEVEL_SURFACE)));
}

static void a_full_shape_radius_is_half_the_shorter_side(void)
{
    CHECK_EQUAL(0, md3_radius((Rect){0, 0, LADDER_WIDTH, LADDER_HEIGHT}, MD3_SHAPE_NONE));
    CHECK_EQUAL(8, md3_radius((Rect){0, 0, LADDER_WIDTH, LADDER_HEIGHT}, MD3_SHAPE_SMALL));
    CHECK_EQUAL(10, md3_radius((Rect){0, 0, LADDER_WIDTH, LADDER_HEIGHT}, MD3_SHAPE_FULL));
    CHECK_EQUAL(5, md3_radius((Rect){0, 0, LADDER_WIDTH, 10}, MD3_SHAPE_FULL));
}

static void every_curve_runs_from_none_to_all(void)
{
    for (int easing = 0; easing < MD3_EASE_COUNT; easing++) {
        CHECK_EQUAL(0, md3_curve((Md3Easing)easing, 0));
        CHECK_EQUAL(MD3_ALPHA_OPAQUE, md3_curve((Md3Easing)easing, MD3_ALPHA_OPAQUE));
    }
}

static void every_curve_climbs_without_going_back(void)
{
    for (int easing = 0; easing < MD3_EASE_COUNT; easing++) {
        int previous = 0;
        for (int time = 0; time <= MD3_ALPHA_OPAQUE; time++) {
            int step = md3_curve((Md3Easing)easing, (uint8_t)time);
            CHECK(step >= previous);
            previous = step;
        }
    }
}

static void progress_is_none_before_the_start_and_all_after_the_end(void)
{
    CHECK_EQUAL(0, md3_progress(999, 1000, MD3_DURATION_MEDIUM2, MD3_EASE_STANDARD));
    CHECK_EQUAL(MD3_ALPHA_OPAQUE,
                md3_progress(1300, 1000, MD3_DURATION_MEDIUM2, MD3_EASE_STANDARD));
    CHECK_EQUAL(MD3_ALPHA_OPAQUE,
                md3_progress(5000, 1000, MD3_DURATION_MEDIUM2, MD3_EASE_STANDARD));
    CHECK_EQUAL(MD3_ALPHA_OPAQUE, md3_progress(1000, 1000, 0, MD3_EASE_STANDARD));
}

static void the_emphasized_decelerate_curve_is_past_half_at_its_midpoint(void)
{
    uint8_t half = md3_progress(150, 0, MD3_DURATION_MEDIUM2, MD3_EASE_EMPHASIZED_DECELERATE);
    CHECK(half > MD3_ALPHA_OPAQUE / 2);
    CHECK(half < MD3_ALPHA_OPAQUE);
    CHECK_EQUAL(MD3_ALPHA_OPAQUE / 2,
                md3_progress(150, 0, MD3_DURATION_MEDIUM2, MD3_EASE_LINEAR) + 0);
}

static void approach_walks_to_its_target_without_passing_it(void)
{
    CHECK_EQUAL(3, md3_approach(0, 10, 3));
    CHECK_EQUAL(10, md3_approach(8, 10, 3));
    CHECK_EQUAL(7, md3_approach(10, 4, 3));
    CHECK_EQUAL(4, md3_approach(6, 4, 5));
    CHECK_EQUAL(10, md3_approach(10, 10, 5));
}

static void fraction_stays_inside_the_permille_range(void)
{
    CHECK_EQUAL(500, md3_fraction(1, 2));
    CHECK_EQUAL(0, md3_fraction(0, 7));
    CHECK_EQUAL(0, md3_fraction(3, 0));
    CHECK_EQUAL(1000, md3_fraction(7, 5));
}

static void a_rounded_fill_paints_its_middle_and_leaves_the_corner_alone(void)
{
    Canvas canvas = ui_test_canvas();
    Rect area = {2, 2, 20, 10};
    canvas_clear(&canvas, SAMPLE_BLACK);
    md3_fill_color(&canvas, area, MD3_SHAPE_MEDIUM, SAMPLE_WHITE);
    CHECK_EQUAL(SAMPLE_WHITE, canvas_pixel_at(&canvas, area.x + area.width / 2, area.y + 5));
    CHECK_EQUAL(SAMPLE_BLACK, canvas_pixel_at(&canvas, area.x, area.y));
    CHECK_EQUAL(SAMPLE_BLACK, canvas_pixel_at(&canvas, 0, 0));
}

static void a_round_clear_repaints_the_corner_it_takes_away(void)
{
    Canvas canvas = ui_test_canvas();
    Rect area = {2, 2, 20, 10};
    canvas_clear(&canvas, SAMPLE_WHITE);
    md3_round_clear(&canvas, area, MD3_SHAPE_MEDIUM, SAMPLE_BLACK);
    CHECK_EQUAL(SAMPLE_WHITE, canvas_pixel_at(&canvas, area.x + area.width / 2, area.y + 5));
    CHECK_EQUAL(SAMPLE_BLACK, canvas_pixel_at(&canvas, area.x, area.y));
}

static void the_selection_layer_mixes_towards_the_primary_container(void)
{
    Theme theme = TEST_THEME;
    theme.colors.accent = 0x07E0;
    Theme lifted = theme;
    md3_theme(&lifted);
    Canvas canvas = ui_test_canvas();
    Rect area = {2, 2, 20, 10};
    canvas_clear(&canvas, SAMPLE_BLACK);
    md3_selection(&canvas, &lifted, area, MD3_SHAPE_MEDIUM, 0);
    Color at_rest = canvas_pixel_at(&canvas, area.x + area.width / 2, area.y + 5);
    md3_selection(&canvas, &lifted, area, MD3_SHAPE_MEDIUM, MD3_ALPHA_OPAQUE);
    Color at_full = canvas_pixel_at(&canvas, area.x + area.width / 2, area.y + 5);
    CHECK(at_rest != at_full);
    CHECK_EQUAL(md3_primary_container(&lifted), at_full);
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_base_surface_is_the_background_itself),
        TEST_CASE(every_surface_level_is_at_least_as_lifted_as_the_one_before),
        TEST_CASE(a_full_shape_radius_is_half_the_shorter_side),
        TEST_CASE(every_curve_runs_from_none_to_all),
        TEST_CASE(every_curve_climbs_without_going_back),
        TEST_CASE(progress_is_none_before_the_start_and_all_after_the_end),
        TEST_CASE(the_emphasized_decelerate_curve_is_past_half_at_its_midpoint),
        TEST_CASE(approach_walks_to_its_target_without_passing_it),
        TEST_CASE(fraction_stays_inside_the_permille_range),
        TEST_CASE(a_rounded_fill_paints_its_middle_and_leaves_the_corner_alone),
        TEST_CASE(a_round_clear_repaints_the_corner_it_takes_away),
        TEST_CASE(the_selection_layer_mixes_towards_the_primary_container),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
