#include <stdbool.h>
#include <string.h>

#include "check.h"
#include "core/i18n.h"
#include "default_theme.h"
#include "fake_hal.h"
#include "hal/display.h"
#include "screen_snapshot.h"
#include "screens/wire_boot.h"
#include "ui/brand_mark.h"
#ifdef ECHO_TEST_GLYPHS
#include "sim_glyphs.h"
#endif

enum {
    THEMES = APPEARANCE_THEME_COUNT,
    FRAMES = 8,
    MARGIN = 6,
    STEPS = 32,
    PIXELS = HAL_DISPLAY_WIDTH * HAL_DISPLAY_HEIGHT,
    DISC_STEP = 60,
    HALF_STEP = WIRE_BOOT_ONE / 2,
    DIM_STEP = WIRE_BOOT_ONE * 5 / 8,
    TITLE_STEP = WIRE_BOOT_ONE / 4
};

static Color pixels[PIXELS];
static Color spare[PIXELS];
static Color backdrop[PIXELS];

static const char *const MARK = "Wire";

static Theme theme_for(int appearance, int orientation)
{
    Theme theme = BOARD_THEME;
    default_theme_set_appearance(&theme, (AppearanceTheme)appearance);
    default_theme_set_orientation(&theme, (Orientation)orientation);
    return theme;
}

static Rect screen_of(const Theme *theme)
{
    return (Rect){0, 0, theme->metrics.screen_width, theme->metrics.screen_height};
}

static Canvas draw_into(Color *buffer, const Theme *theme, WireBootFrame frame)
{
    Canvas canvas = canvas_make(buffer, screen_of(theme));
    canvas_clear(&canvas, 0);
    wire_boot_draw(&canvas, theme, screen_of(theme), frame);
    return canvas;
}

static Canvas draw(const Theme *theme, WireBootFrame frame)
{
    return draw_into(pixels, theme, frame);
}

static void draw_blank(const Theme *theme, uint16_t progress, bool closing)
{
    draw_into(spare, theme, (WireBootFrame){"", progress, closing});
}

static void plain_backdrop(const Theme *theme)
{
    Canvas canvas = canvas_make(backdrop, screen_of(theme));
    canvas_fill_gradient(&canvas, screen_of(theme), theme->colors.backdrop_top,
                         theme->colors.backdrop_bottom);
}

static Color face_of(const Theme *theme)
{
    return brand_mark_needs_tile(theme->colors.backdrop_bottom) ? BRAND_MARK_GREEN_DEEP
                                                                : BRAND_MARK_GREEN;
}

static Color letter_of(const Theme *theme)
{
    return brand_mark_needs_tile(theme->colors.backdrop_bottom) ? BRAND_MARK_INK_ON_DEEP
                                                                : BRAND_MARK_INK_ON_GREEN;
}

static int differing_pixels(const Theme *theme)
{
    Canvas drawn = canvas_make(pixels, screen_of(theme));
    Canvas plain = canvas_make(backdrop, screen_of(theme));
    int count = 0;
    for (int y = 0; y < theme->metrics.screen_height; y++) {
        for (int x = 0; x < theme->metrics.screen_width; x++) {
            count += canvas_pixel_at(&drawn, x, y) != canvas_pixel_at(&plain, x, y) ? 1 : 0;
        }
    }
    return count;
}

static int differing_buffers(const Theme *theme)
{
    Canvas first = canvas_make(pixels, screen_of(theme));
    Canvas second = canvas_make(spare, screen_of(theme));
    int count = 0;
    for (int y = 0; y < theme->metrics.screen_height; y++) {
        for (int x = 0; x < theme->metrics.screen_width; x++) {
            count += canvas_pixel_at(&first, x, y) != canvas_pixel_at(&second, x, y) ? 1 : 0;
        }
    }
    return count;
}

static int count_in(Color *buffer, const Theme *theme, Color color)
{
    Canvas canvas = canvas_make(buffer, screen_of(theme));
    int count = 0;
    for (int y = 0; y < theme->metrics.screen_height; y++) {
        for (int x = 0; x < theme->metrics.screen_width; x++) {
            count += canvas_pixel_at(&canvas, x, y) == color ? 1 : 0;
        }
    }
    return count;
}

static Rect mark_bounds(const Theme *theme)
{
    Canvas drawn = canvas_make(pixels, screen_of(theme));
    Canvas plain = canvas_make(backdrop, screen_of(theme));
    int left = theme->metrics.screen_width;
    int right = -1;
    int top = theme->metrics.screen_height;
    int bottom = -1;
    for (int y = 0; y < theme->metrics.screen_height; y++) {
        for (int x = 0; x < theme->metrics.screen_width; x++) {
            if (canvas_pixel_at(&drawn, x, y) == canvas_pixel_at(&plain, x, y)) {
                continue;
            }
            left = x < left ? x : left;
            right = x > right ? x : right;
            top = y < top ? y : top;
            bottom = y > bottom ? y : bottom;
        }
    }
    if (right < left || bottom < top) {
        return (Rect){0, 0, 0, 0};
    }
    return (Rect){left, top, right - left + 1, bottom - top + 1};
}

static void the_opening_starts_as_the_plain_backdrop(void)
{
    for (int appearance = 0; appearance < THEMES; appearance++) {
        Theme theme = theme_for(appearance, ORIENTATION_LANDSCAPE);
        draw(&theme, (WireBootFrame){MARK, 0, false});
        plain_backdrop(&theme);
        CHECK_EQUAL(0, differing_pixels(&theme));
    }
}

static void the_disc_arrives_before_its_letter(void)
{
    Theme theme = theme_for(APPEARANCE_GRAPHITE, ORIENTATION_LANDSCAPE);
    draw_blank(&theme, DISC_STEP, false);
    CHECK(count_in(spare, &theme, face_of(&theme)) > 0);
    CHECK_EQUAL(0, count_in(spare, &theme, letter_of(&theme)));
    draw_blank(&theme, WIRE_BOOT_ONE, false);
    CHECK(count_in(spare, &theme, letter_of(&theme)) > 0);
}

static void the_disc_grows_while_it_arrives(void)
{
    Theme theme = theme_for(APPEARANCE_SEA_GLASS, ORIENTATION_LANDSCAPE);
    draw(&theme, (WireBootFrame){"", DISC_STEP, false});
    plain_backdrop(&theme);
    Rect early = mark_bounds(&theme);
    draw(&theme, (WireBootFrame){"", WIRE_BOOT_ONE, false});
    plain_backdrop(&theme);
    Rect full = mark_bounds(&theme);
    CHECK(early.height > 0);
    CHECK(early.height < full.height);
    CHECK(early.width < full.width);
}

static void the_disc_stays_centred(void)
{
    for (int orientation = 0; orientation < 2; orientation++) {
        Theme theme = theme_for(APPEARANCE_CLASSIC, orientation);
        draw(&theme, (WireBootFrame){"", WIRE_BOOT_ONE, false});
        plain_backdrop(&theme);
        Rect bounds = mark_bounds(&theme);
        int left = bounds.x;
        int right = theme.metrics.screen_width - (bounds.x + bounds.width);
        CHECK(bounds.width > 0);
        CHECK(left - right <= 1);
        CHECK(right - left <= 1);
    }
}

static int first_emblem(const Theme *theme)
{
    for (int step = 0; step <= STEPS; step++) {
        uint16_t progress = (uint16_t)(step * WIRE_BOOT_ONE / STEPS);
        draw(theme, (WireBootFrame){"", progress, false});
        plain_backdrop(theme);
        if (differing_pixels(theme) > 0) {
            return progress;
        }
    }
    return -1;
}

static int first_title(const Theme *theme)
{
    for (int step = 0; step <= STEPS; step++) {
        uint16_t progress = (uint16_t)(step * WIRE_BOOT_ONE / STEPS);
        draw(theme, (WireBootFrame){MARK, progress, false});
        draw_blank(theme, progress, false);
        if (differing_buffers(theme) > 0) {
            return progress;
        }
    }
    return -1;
}

static void the_title_arrives_after_the_disc(void)
{
    for (int orientation = 0; orientation < 2; orientation++) {
        Theme theme = theme_for(APPEARANCE_SUNSET, orientation);
        int emblem = first_emblem(&theme);
        int title = first_title(&theme);
        CHECK(emblem >= 0);
        CHECK(title >= 0);
        CHECK(emblem < title);
    }
}

static void the_closing_dims_the_title_before_the_disc(void)
{
    Theme theme = theme_for(APPEARANCE_SUNSET, ORIENTATION_LANDSCAPE);
    draw_blank(&theme, 0, true);
    int before = count_in(spare, &theme, face_of(&theme));
    draw_blank(&theme, TITLE_STEP, true);
    int during = count_in(spare, &theme, face_of(&theme));
    CHECK(before > 0);
    CHECK_EQUAL(before, during);
    draw(&theme, (WireBootFrame){MARK, 0, true});
    draw_blank(&theme, TITLE_STEP, true);
    CHECK(differing_buffers(&theme) > 0);
}

static void the_closing_dims_the_surface_around_the_disc(void)
{
    Theme theme = theme_for(APPEARANCE_NEON_NOIR, ORIENTATION_LANDSCAPE);
    Canvas canvas = draw(&theme, (WireBootFrame){"", DIM_STEP, true});
    plain_backdrop(&theme);
    Canvas plain = canvas_make(backdrop, screen_of(&theme));
    CHECK(canvas_pixel_at(&canvas, 0, 0) != canvas_pixel_at(&plain, 0, 0));
    CHECK(count_in(pixels, &theme, face_of(&theme)) > 0);
}

static void the_closing_ends_dark(void)
{
    for (int appearance = 0; appearance < THEMES; appearance++) {
        Theme theme = theme_for(appearance, ORIENTATION_PORTRAIT);
        Canvas canvas = draw(&theme, (WireBootFrame){MARK, WIRE_BOOT_ONE, true});
        Rect screen = screen_of(&theme);
        int ink = 0;
        for (int y = 0; y < screen.height; y++) {
            for (int x = 0; x < screen.width; x++) {
                ink += canvas_pixel_at(&canvas, x, y) != 0 ? 1 : 0;
            }
        }
        CHECK_EQUAL(0, ink);
    }
}

static void every_frame_stays_inside_its_area(void)
{
    Theme theme = theme_for(APPEARANCE_CLASSIC, ORIENTATION_LANDSCAPE);
    Rect screen = screen_of(&theme);
    Rect area = {MARGIN, MARGIN, screen.width - 2 * MARGIN, screen.height - 2 * MARGIN};
    Canvas canvas = canvas_make(pixels, screen);
    int outside = 0;
    for (int frame = 0; frame <= FRAMES; frame++) {
        for (int closing = 0; closing < 2; closing++) {
            canvas_clear(&canvas, 1);
            WireBootFrame shown = {MARK, (uint16_t)(frame * WIRE_BOOT_ONE / FRAMES), closing != 0};
            wire_boot_draw(&canvas, &theme, area, shown);
            for (int x = 0; x < screen.width; x++) {
                outside += canvas_pixel_at(&canvas, x, MARGIN - 1) != 1 ? 1 : 0;
                outside += canvas_pixel_at(&canvas, x, screen.height - MARGIN) != 1 ? 1 : 0;
            }
            for (int y = 0; y < screen.height; y++) {
                outside += canvas_pixel_at(&canvas, MARGIN - 1, y) != 1 ? 1 : 0;
                outside += canvas_pixel_at(&canvas, screen.width - MARGIN, y) != 1 ? 1 : 0;
            }
        }
    }
    CHECK_EQUAL(0, outside);
}

static void the_fade_follows_the_clock_and_its_direction(void)
{
    Theme theme = theme_for(APPEARANCE_SEA_GLASS, ORIENTATION_LANDSCAPE);
    static const FadeTiming TIMINGS[] = {{WIRE_BOOT_OPEN_MS, 0, true},
                                         {WIRE_BOOT_CLOSE_MS, 0, false}};
    for (int closing = 0; closing < 2; closing++) {
        Fade fade;
        fake_hal_set_milliseconds(1000);
        fade_start(&fade, 1000, TIMINGS[closing]);
        uint32_t steps[] = {0, TIMINGS[closing].fade_ms / 2, TIMINGS[closing].fade_ms * 2};
        uint16_t expected[] = {0, HALF_STEP, WIRE_BOOT_ONE};
        for (int step = 0; step < 3; step++) {
            fake_hal_set_milliseconds(1000 + steps[step]);
            Canvas canvas = canvas_make(backdrop, screen_of(&theme));
            wire_boot_draw(&canvas, &theme, screen_of(&theme),
                           (WireBootFrame){MARK, expected[step], closing != 0});
            canvas = canvas_make(pixels, screen_of(&theme));
            wire_boot_fade(&canvas, &theme, &fade, MARK);
            CHECK_EQUAL(0, memcmp(pixels, backdrop, sizeof(Color) * (size_t)PIXELS));
        }
    }
}

static void every_theme_and_orientation_draws_both_sequences(void)
{
    for (int appearance = 0; appearance < THEMES; appearance++) {
        for (int orientation = 0; orientation < 2; orientation++) {
            Theme theme = theme_for(appearance, orientation);
            int shot = appearance * 1000 + orientation * 100;
            for (int frame = 0; frame <= FRAMES; frame++) {
                uint16_t progress = (uint16_t)(frame * WIRE_BOOT_ONE / FRAMES);
                Canvas canvas = draw(&theme, (WireBootFrame){FIRMWARE_NAME, progress, false});
                screen_snapshot_write(&canvas, "wire-boot-open", shot + frame);
                canvas = draw(&theme, (WireBootFrame){i18n_text(STR_GOODBYE), progress, true});
                screen_snapshot_write(&canvas, "wire-boot-close", shot + frame);
            }
        }
    }
}

int main(void)
{
#ifdef ECHO_TEST_GLYPHS
    sim_glyphs_attach();
#endif
    static const TestCase cases[] = {
        TEST_CASE(the_opening_starts_as_the_plain_backdrop),
        TEST_CASE(the_disc_arrives_before_its_letter),
        TEST_CASE(the_disc_grows_while_it_arrives),
        TEST_CASE(the_disc_stays_centred),
        TEST_CASE(the_title_arrives_after_the_disc),
        TEST_CASE(the_closing_dims_the_title_before_the_disc),
        TEST_CASE(the_closing_dims_the_surface_around_the_disc),
        TEST_CASE(the_closing_ends_dark),
        TEST_CASE(every_frame_stays_inside_its_area),
        TEST_CASE(the_fade_follows_the_clock_and_its_direction),
        TEST_CASE(every_theme_and_orientation_draws_both_sequences),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
