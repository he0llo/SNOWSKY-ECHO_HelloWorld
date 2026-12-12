#include "default_theme.h"

#include "gfx/color.h"
#include "ui/md3.h"

enum {
    TONE_MAX = 100,
    TONE_SPAN = 255,
    HUE_MAX = 256,
    HUE_SECTORS = 6,
    TONE_ROOM = 2,
    TINT_STEPS = 5,
    SEED_CHROMA = 2,
    SEED_PRIMARY,
    SEED_SECONDARY,
    SEED_NEUTRAL,
    SEED_VARIANT,
    SEED_TERTIARY,
    SEED_SKY,
    SEED_ERROR,
    SEED_SUCCESS,
    SEED_COUNT
};

typedef struct RoleTones {
    uint8_t seed;
    uint8_t dark;
    uint8_t light;
} RoleTones;

static const RoleTones ROLE_TONES[THEME_ROLE_COUNT] = {
    [THEME_ROLE_SURFACE] = {SEED_NEUTRAL, 6, 98},
    [THEME_ROLE_SURFACE_LOW] = {SEED_NEUTRAL, 10, 96},
    [THEME_ROLE_SURFACE_CONTAINER] = {SEED_NEUTRAL, 12, 94},
    [THEME_ROLE_SURFACE_HIGH] = {SEED_NEUTRAL, 17, 92},
    [THEME_ROLE_SURFACE_HIGHEST] = {SEED_NEUTRAL, 22, 90},
    [THEME_ROLE_SURFACE_CONTAINER_LOWEST] = {SEED_NEUTRAL, 4, 100},
    [THEME_ROLE_SURFACE_DIM] = {SEED_NEUTRAL, 6, 87},
    [THEME_ROLE_SURFACE_BRIGHT] = {SEED_NEUTRAL, 24, 98},
    [THEME_ROLE_SURFACE_VARIANT] = {SEED_VARIANT, 26, 90},
    [THEME_ROLE_ON_SURFACE] = {SEED_NEUTRAL, 90, 10},
    [THEME_ROLE_ON_SURFACE_VARIANT] = {SEED_VARIANT, 80, 30},
    [THEME_ROLE_OUTLINE] = {SEED_VARIANT, 60, 38},
    [THEME_ROLE_OUTLINE_VARIANT] = {SEED_VARIANT, 40, 80},
    [THEME_ROLE_PRIMARY] = {SEED_PRIMARY, 82, 36},
    [THEME_ROLE_ON_PRIMARY] = {SEED_PRIMARY, 20, 100},
    [THEME_ROLE_PRIMARY_CONTAINER] = {SEED_PRIMARY, 14, 90},
    [THEME_ROLE_ON_PRIMARY_CONTAINER] = {SEED_PRIMARY, 98, 10},
    [THEME_ROLE_SECONDARY] = {SEED_SECONDARY, 80, 40},
    [THEME_ROLE_ON_SECONDARY] = {SEED_SECONDARY, 20, 100},
    [THEME_ROLE_SECONDARY_CONTAINER] = {SEED_SECONDARY, 14, 90},
    [THEME_ROLE_ON_SECONDARY_CONTAINER] = {SEED_SECONDARY, 98, 10},
    [THEME_ROLE_TERTIARY] = {SEED_TERTIARY, 80, 40},
    [THEME_ROLE_ON_TERTIARY] = {SEED_TERTIARY, 20, 100},
    [THEME_ROLE_TERTIARY_CONTAINER] = {SEED_TERTIARY, 14, 90},
    [THEME_ROLE_ON_TERTIARY_CONTAINER] = {SEED_TERTIARY, 98, 10},
    [THEME_ROLE_ERROR] = {SEED_ERROR, 78, 42},
    [THEME_ROLE_ON_ERROR] = {SEED_ERROR, 20, 100},
    [THEME_ROLE_ERROR_CONTAINER] = {SEED_ERROR, 18, 92},
    [THEME_ROLE_ON_ERROR_CONTAINER] = {SEED_ERROR, 97, 8},
    [THEME_ROLE_SUCCESS] = {SEED_SUCCESS, 76, 28},
    [THEME_ROLE_ON_SUCCESS] = {SEED_SUCCESS, 20, 100},
    [THEME_ROLE_SUCCESS_CONTAINER] = {SEED_SUCCESS, 18, 92},
    [THEME_ROLE_ON_SUCCESS_CONTAINER] = {SEED_SUCCESS, 97, 6},
    [THEME_ROLE_SKY] = {SEED_SKY, 40, 70},
    [THEME_ROLE_SKY_SURFACE] = {SEED_NEUTRAL, 18, 94}
};

typedef struct ThemeScheme {
    ThemeTone primary;
    ThemeTone neutral;
    ThemeTone variant;
    ThemeTone tertiary;
    ThemeTone sky;
    bool light;
    bool horizon;
} ThemeScheme;

static const ThemeTone ERROR_TONE = {.hue = 3, .chroma = 200};
static const ThemeTone SUCCESS_TONE = {.hue = 101, .chroma = 150};

static const ThemeScheme SCHEMES[APPEARANCE_THEME_COUNT] = {
    {.primary = {.hue = 154, .chroma = 172},
     .neutral = {.hue = 156, .chroma = 26},
     .variant = {.hue = 156, .chroma = 42},
     .tertiary = {.hue = 245, .chroma = 130},
     .sky = {.hue = 154, .chroma = 150}},
    {.primary = {.hue = 124, .chroma = 210},
     .neutral = {.hue = 200, .chroma = 44},
     .variant = {.hue = 200, .chroma = 60},
     .tertiary = {.hue = 208, .chroma = 170},
     .sky = {.hue = 208, .chroma = 190},
     .horizon = true},
    {.primary = {.hue = 20, .chroma = 216},
     .neutral = {.hue = 249, .chroma = 40},
     .variant = {.hue = 249, .chroma = 56},
     .tertiary = {.hue = 228, .chroma = 180},
     .sky = {.hue = 228, .chroma = 200},
     .horizon = true},
    {.primary = {.hue = 119, .chroma = 190},
     .neutral = {.hue = 130, .chroma = 34},
     .variant = {.hue = 130, .chroma = 50},
     .tertiary = {.hue = 142, .chroma = 120},
     .sky = {.hue = 119, .chroma = 160}},
    {.primary = {.hue = 17, .chroma = 200},
     .neutral = {.hue = 30, .chroma = 34},
     .variant = {.hue = 30, .chroma = 52},
     .tertiary = {.hue = 142, .chroma = 130},
     .sky = {.hue = 17, .chroma = 140},
     .light = true},
};

static const ThemeTone ACCENT_TONES[ACCENT_COLOR_COUNT] = {
    {.hue = 154, .chroma = 172}, {.hue = 249, .chroma = 200}, {.hue = 20, .chroma = 210},
    {.hue = 101, .chroma = 190}, {.hue = 125, .chroma = 190}, {.hue = 192, .chroma = 200},
    {.hue = 235, .chroma = 200}, {.hue = 156, .chroma = 40},
};

Color default_theme_tone_color(ThemeTone tone, int level)
{
    int tone_level = level < 0 ? 0 : level > TONE_MAX ? TONE_MAX : level;
    int light = tone_level * TONE_SPAN / TONE_MAX;
    int reach = light * 2 - TONE_SPAN;
    int rise = reach < 0 ? -reach : reach;
    int room = TONE_SPAN - rise / TONE_ROOM;
    int limit = TONE_SPAN - rise;
    int span = tone.chroma * room / TONE_SPAN;
    if (span > limit) {
        span = limit;
    }
    int base = light - span / 2;
    int sixth = tone.hue * HUE_SECTORS;
    int sector = sixth / HUE_MAX;
    int step = sixth % HUE_MAX;
    int rising = span * step / HUE_MAX;
    int falling = span * (HUE_MAX - 1 - step) / HUE_MAX;
    int red = 0;
    int green = 0;
    int blue = 0;
    switch (sector) {
    case 0:
        red = span;
        green = rising;
        break;
    case 1:
        red = falling;
        green = span;
        break;
    case 2:
        green = span;
        blue = rising;
        break;
    case 3:
        green = falling;
        blue = span;
        break;
    case 4:
        red = rising;
        blue = span;
        break;
    default:
        red = span;
        blue = falling;
        break;
    }
    return COLOR_RGB(red + base, green + base, blue + base);
}

static Color role_color(ThemeTone tone, bool light, int dark_level, int light_level)
{
    return default_theme_tone_color(tone, light ? light_level : dark_level);
}

static void apply_roles(ThemeColors *colors, const ThemeTone *seeds, bool light)
{
    for (int index = 0; index < THEME_ROLE_COUNT; ++index) {
        const RoleTones *tones = &ROLE_TONES[index];
        colors->roles[index] = role_color(seeds[tones->seed], light, tones->dark, tones->light);
    }
}

static void apply_named(Theme *theme)
{
    ThemeColors *colors = &theme->colors;
    colors->background = colors->roles[THEME_ROLE_SURFACE];
    colors->text = colors->roles[THEME_ROLE_ON_SURFACE];
    colors->header_text = colors->text;
    colors->text_secondary = colors->roles[THEME_ROLE_ON_SURFACE_VARIANT];
    colors->text_tertiary = colors->roles[THEME_ROLE_OUTLINE];
    colors->accent = colors->roles[THEME_ROLE_PRIMARY];
    colors->accent_alt = colors->roles[THEME_ROLE_TERTIARY];
    colors->danger = colors->roles[THEME_ROLE_ERROR];
    colors->success = colors->roles[THEME_ROLE_SUCCESS];
    Color band = colors->roles[THEME_ROLE_SKY_SURFACE];
    Color sky = colors->roles[THEME_ROLE_SKY];
    colors->backdrop_top = color_between(band, sky, 1, TINT_STEPS);
    colors->backdrop_bottom = colors->roles[THEME_ROLE_SURFACE_CONTAINER_LOWEST];
}

static void apply_scheme(Theme *theme, const ThemeScheme *scheme, int accent)
{
    ThemeTone primary = (unsigned)accent < ACCENT_COLOR_COUNT ? ACCENT_TONES[accent] : scheme->primary;
    ThemeTone seeds[SEED_COUNT];
    seeds[SEED_PRIMARY] = primary;
    seeds[SEED_SECONDARY] =
        (ThemeTone){.hue = primary.hue, .chroma = (uint8_t)(primary.chroma / SEED_CHROMA)};
    seeds[SEED_NEUTRAL] = scheme->neutral;
    seeds[SEED_VARIANT] = scheme->variant;
    seeds[SEED_TERTIARY] = scheme->tertiary;
    seeds[SEED_SKY] = scheme->sky;
    seeds[SEED_ERROR] = ERROR_TONE;
    seeds[SEED_SUCCESS] = SUCCESS_TONE;
    apply_roles(&theme->colors, seeds, scheme->light);
    apply_named(theme);
    theme->horizon = scheme->horizon;
    md3_theme(theme);
}

void default_theme_set_appearance(Theme *theme, AppearanceTheme appearance)
{
    if ((unsigned)appearance >= APPEARANCE_THEME_COUNT) {
        appearance = APPEARANCE_NEON_NOIR;
    }
    if (theme->appearance == appearance) {
        return;
    }
    apply_scheme(theme, &SCHEMES[appearance], -1);
    theme->appearance = (uint8_t)appearance;
}

void default_theme_set_accent(Theme *theme, AccentColor accent)
{
    unsigned appearance = theme->appearance;
    if (appearance != (unsigned)APPEARANCE_GRAPHITE && appearance != (unsigned)APPEARANCE_THEME_COUNT) {
        return;
    }
    int shade = (unsigned)accent < ACCENT_COLOR_COUNT ? (int)accent : -1;
    apply_scheme(theme, &SCHEMES[APPEARANCE_GRAPHITE], shade);
}

void default_theme_invalidate(Theme *theme)
{
    theme->appearance = APPEARANCE_THEME_COUNT;
}
