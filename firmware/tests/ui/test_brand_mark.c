#include "check.h"
#include "ui/brand_mark.h"
#include "ui/icons.h"

enum {
    SIDE = 140,
    BACKGROUND = 0x0841,
    LIGHT = 0xEF19,
    LARGE = 96,
    HEADER = 14,
    HALF = 128
};

static Color pixels[SIDE * SIDE];

static Canvas blank(Color color)
{
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    canvas_clear(&canvas, color);
    return canvas;
}

static void drawn_size(int size, bool tile)
{
    Canvas canvas = blank(BACKGROUND);
    brand_mark_draw(&canvas, (BrandMark){{0, 0, size, size}, BACKGROUND, UINT8_MAX, tile});
}

static void drawn(int size, BrandMarkMotion motion)
{
    Canvas canvas = blank(BACKGROUND);
    brand_mark_draw_motion(&canvas, (BrandMark){{0, 0, size, size}, BACKGROUND, UINT8_MAX, false},
                           motion);
}

static int row_ink(const Canvas *canvas, int row, int size)
{
    int count = 0;
    for (int x = 0; x < size; x++) {
        count += canvas_pixel_at(canvas, x, row) != BACKGROUND ? 1 : 0;
    }
    return count;
}

static bool row_has(const Canvas *canvas, int row, int size, Color color)
{
    for (int x = 0; x < size; x++) {
        if (canvas_pixel_at(canvas, x, row) == color) {
            return true;
        }
    }
    return false;
}

static int count_colour(const Canvas *canvas, int size, Color color)
{
    int count = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            count += canvas_pixel_at(canvas, x, y) == color ? 1 : 0;
        }
    }
    return count;
}

static int counted_colours(const Canvas *canvas, int size, Color first, Color second)
{
    int count = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            Color color = canvas_pixel_at(canvas, x, y);
            count += color != BACKGROUND && color != first && color != second ? 1 : 0;
        }
    }
    return count;
}

static Rect bounds_of(const Canvas *canvas, int size, Color skip)
{
    int left = size;
    int right = -1;
    int top = size;
    int bottom = -1;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (canvas_pixel_at(canvas, x, y) == skip) {
                continue;
            }
            left = x < left ? x : left;
            right = x > right ? x : right;
            top = y < top ? y : top;
            bottom = y > bottom ? y : bottom;
        }
    }
    return right < left ? (Rect){0, 0, 0, 0} : (Rect){left, top, right - left + 1, bottom - top + 1};
}

static Color centre_pixel(const Canvas *canvas, int size)
{
    return canvas_pixel_at(canvas, size / 2, size / 2);
}

static int mirror_error(const Canvas *canvas, int size)
{
    int error = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size / 2; x++) {
            error += canvas_pixel_at(canvas, x, y) != canvas_pixel_at(canvas, size - 1 - x, y) ? 1 : 0;
        }
    }
    return error;
}

static void the_stroke_never_falls_below_one_pixel(void)
{
    int previous = 0;
    for (int size = 8; size <= BRAND_MARK_UNITS + 32; size += 8) {
        int stroke = brand_mark_stroke(size);
        CHECK(stroke >= 1);
        CHECK(stroke >= previous);
        previous = stroke;
    }
    CHECK(brand_mark_stroke(LARGE) > brand_mark_stroke(HEADER));
    CHECK(brand_mark_stroke(LARGE) < LARGE);
}

static void the_disc_fills_its_box_without_squaring_it(void)
{
    for (int size = 8; size <= LARGE; size += 8) {
        drawn_size(size, false);
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        CHECK_EQUAL(size, row_ink(&canvas, size / 2, size));
        CHECK(canvas_pixel_at(&canvas, 0, 0) == BACKGROUND);
        CHECK(canvas_pixel_at(&canvas, size - 1, size - 1) == BACKGROUND);
        CHECK(canvas_pixel_at(&canvas, size / 2, 1) != BACKGROUND);
    }
}

static void a_mark_at_no_reveal_shows_only_the_disc(void)
{
    for (int size = 8; size <= LARGE; size += 8) {
        drawn(size, (BrandMarkMotion){BRAND_MARK_FULL, 0});
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        CHECK(centre_pixel(&canvas, size) == BRAND_MARK_GREEN);
        CHECK_EQUAL(0, count_colour(&canvas, size, BRAND_MARK_INK_ON_GREEN));
    }
}

static void the_row_ink_of_the_middle_row_is_the_letter(void)
{
    for (int size = HEADER; size <= LARGE; size += 10) {
        drawn_size(size, false);
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        CHECK(centre_pixel(&canvas, size) == brand_mark_sun_row(size / 2, size));
    }
}

static void a_header_row_paints_the_ink_its_row_reports(void)
{
    for (int size = HEADER; size < BRAND_MARK_SMOOTH_SIZE; size += 2) {
        drawn_size(size, false);
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        for (int row = 0; row < size; row++) {
            if (row_ink(&canvas, row, size) == 0) {
                continue;
            }
            CHECK(row_has(&canvas, row, size, brand_mark_sun_row(row, size)));
        }
    }
}

static void the_letter_is_the_ink_at_full_reveal(void)
{
    drawn_size(LARGE, false);
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK(count_colour(&canvas, LARGE, BRAND_MARK_INK_ON_GREEN) > 0);
    CHECK(count_colour(&canvas, LARGE, BRAND_MARK_GREEN) > 0);
    Rect letter = bounds_of(&canvas, LARGE, BRAND_MARK_GREEN);
    CHECK(letter.width >= LARGE / 4);
    CHECK(letter.height >= LARGE / 4);
}

static void the_letter_stays_centred_inside_the_disc(void)
{
    for (int size = 32; size <= LARGE; size += 16) {
        drawn_size(size, false);
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        int left = size;
        int right = -1;
        for (int y = 0; y < size; y++) {
            for (int x = 0; x < size; x++) {
                if (canvas_pixel_at(&canvas, x, y) != BRAND_MARK_INK_ON_GREEN) {
                    continue;
                }
                left = x < left ? x : left;
                right = x > right ? x : right;
            }
        }
        CHECK(right > left);
        CHECK(left - (size - 1 - right) <= 1);
        CHECK((size - 1 - right) - left <= 1);
        CHECK(left >= size / 4);
        CHECK(right <= size - 1 - size / 4);
    }
}

static void a_header_mark_has_no_blended_edges(void)
{
    drawn_size(HEADER, false);
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK_EQUAL(0, counted_colours(&canvas, HEADER, BRAND_MARK_GREEN, BRAND_MARK_INK_ON_GREEN));
}

static void a_large_mark_smooths_its_edges(void)
{
    drawn_size(LARGE, false);
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK(counted_colours(&canvas, LARGE, BRAND_MARK_GREEN, BRAND_MARK_INK_ON_GREEN) > 0);
}

static void the_mark_stays_symmetric_about_its_middle(void)
{
    for (int size = 8; size <= LARGE; size += 8) {
        drawn_size(size, false);
        Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
        CHECK_EQUAL(0, mirror_error(&canvas, size));
    }
}

static void the_mark_grows_out_of_nothing(void)
{
    drawn(LARGE, (BrandMarkMotion){0, BRAND_MARK_FULL});
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK_EQUAL(0, row_ink(&canvas, LARGE / 2, LARGE));
    drawn(LARGE, (BrandMarkMotion){HALF, BRAND_MARK_FULL});
    int half = row_ink(&canvas, LARGE / 2, LARGE);
    drawn(LARGE, (BrandMarkMotion){BRAND_MARK_FULL, BRAND_MARK_FULL});
    int full = row_ink(&canvas, LARGE / 2, LARGE);
    CHECK(half > 0);
    CHECK(half < full);
}

static void the_letter_fades_in_as_the_reveal_rises(void)
{
    drawn(LARGE, (BrandMarkMotion){BRAND_MARK_FULL, 0});
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK_EQUAL(0, count_colour(&canvas, LARGE, BRAND_MARK_INK_ON_GREEN));
    drawn(LARGE, (BrandMarkMotion){BRAND_MARK_FULL, HALF});
    Color between = color_between(BRAND_MARK_GREEN, BRAND_MARK_INK_ON_GREEN, HALF, BRAND_MARK_FULL);
    CHECK(count_colour(&canvas, LARGE, between) > 0);
    drawn(LARGE, (BrandMarkMotion){BRAND_MARK_FULL, BRAND_MARK_FULL});
    CHECK(count_colour(&canvas, LARGE, BRAND_MARK_INK_ON_GREEN) > 0);
}

static void a_pale_surface_takes_the_deep_pair(void)
{
    drawn_size(LARGE, true);
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SIDE, SIDE});
    CHECK(count_colour(&canvas, LARGE, BRAND_MARK_GREEN_DEEP) > 0);
    CHECK(count_colour(&canvas, LARGE, BRAND_MARK_INK_ON_DEEP) > 0);
    CHECK_EQUAL(0, count_colour(&canvas, LARGE, BRAND_MARK_GREEN));
}

static void only_a_light_surface_asks_for_the_tile(void)
{
    CHECK(brand_mark_needs_tile(COLOR_RGB(236, 225, 199)));
    CHECK(brand_mark_needs_tile(COLOR_RGB(214, 198, 162)));
    CHECK(!brand_mark_needs_tile(COLOR_RGB(36, 37, 34)));
    CHECK(!brand_mark_needs_tile(COLOR_RGB(22, 23, 27)));
    CHECK(!brand_mark_needs_tile(COLOR_RGB(57, 24, 47)));
}

static void a_mark_at_no_alpha_leaves_the_surface_it_fades_from(void)
{
    Canvas canvas = blank(LIGHT);
    brand_mark_draw(&canvas, (BrandMark){{0, 0, LARGE, LARGE}, LIGHT, 0, false});
    for (int y = 0; y < LARGE; y++) {
        for (int x = 0; x < LARGE; x++) {
            CHECK(canvas_pixel_at(&canvas, x, y) == LIGHT);
        }
    }
}

static void the_mark_draws_only_inside_the_clip(void)
{
    Canvas canvas = blank(BACKGROUND);
    Canvas clipped = canvas_clipped(&canvas, (Rect){0, 30, LARGE, 10});
    brand_mark_draw(&clipped, (BrandMark){{0, 0, LARGE, LARGE}, BACKGROUND, UINT8_MAX, false});
    int inside = 0;
    for (int x = 0; x < LARGE; x++) {
        CHECK(canvas_pixel_at(&canvas, x, 29) == BACKGROUND);
        CHECK(canvas_pixel_at(&canvas, x, 40) == BACKGROUND);
        inside += canvas_pixel_at(&canvas, x, 35) != BACKGROUND ? 1 : 0;
    }
    CHECK(inside > 0);
}

static void the_logo_icon_draws_the_mark_whatever_the_ink(void)
{
    Canvas canvas = blank(BACKGROUND);
    const IconInk ink = {0xFFFF, 0xFFFF};
    icon_draw(&canvas, ICON_LOGO, (Rect){0, 0, HEADER, HEADER}, ink);
    CHECK(centre_pixel(&canvas, HEADER) != BACKGROUND);
    for (int y = 0; y < HEADER; y++) {
        for (int x = 0; x < HEADER; x++) {
            CHECK(canvas_pixel_at(&canvas, x, y) != ink.main);
        }
    }
}

static void the_mark_box_frames_the_disc_in_the_middle(void)
{
    Canvas canvas = blank(BACKGROUND);
    brand_mark_draw(&canvas, (BrandMark){{40, 30, LARGE, LARGE}, BACKGROUND, UINT8_MAX, false});
    for (int x = 0; x < SIDE; x++) {
        if (x >= 40 && x < 40 + LARGE) {
            continue;
        }
        CHECK(canvas_pixel_at(&canvas, x, 30 + LARGE / 2) == BACKGROUND);
    }
    for (int y = 0; y < SIDE; y++) {
        if (y >= 30 && y < 30 + LARGE) {
            continue;
        }
        CHECK(canvas_pixel_at(&canvas, 40 + LARGE / 2, y) == BACKGROUND);
    }
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_stroke_never_falls_below_one_pixel),
        TEST_CASE(the_disc_fills_its_box_without_squaring_it),
        TEST_CASE(a_mark_at_no_reveal_shows_only_the_disc),
        TEST_CASE(the_row_ink_of_the_middle_row_is_the_letter),
        TEST_CASE(a_header_row_paints_the_ink_its_row_reports),
        TEST_CASE(the_letter_is_the_ink_at_full_reveal),
        TEST_CASE(the_letter_stays_centred_inside_the_disc),
        TEST_CASE(a_header_mark_has_no_blended_edges),
        TEST_CASE(a_large_mark_smooths_its_edges),
        TEST_CASE(the_mark_stays_symmetric_about_its_middle),
        TEST_CASE(the_mark_grows_out_of_nothing),
        TEST_CASE(the_letter_fades_in_as_the_reveal_rises),
        TEST_CASE(a_pale_surface_takes_the_deep_pair),
        TEST_CASE(only_a_light_surface_asks_for_the_tile),
        TEST_CASE(a_mark_at_no_alpha_leaves_the_surface_it_fades_from),
        TEST_CASE(the_mark_draws_only_inside_the_clip),
        TEST_CASE(the_logo_icon_draws_the_mark_whatever_the_ink),
        TEST_CASE(the_mark_box_frames_the_disc_in_the_middle),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
