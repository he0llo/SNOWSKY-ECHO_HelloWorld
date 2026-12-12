#include "volume_screen.h"

#include <stddef.h>

#include "core/i18n.h"
#include "core/string_builder.h"
#include "gfx/text.h"
#include "hal/audio.h"
#include "ui/header.h"
#include "ui/label.h"
#include "ui/md3.h"
#include "ui/navigation.h"

enum { BAR_HEIGHT = 10, NUMBER_BYTES = 8, NUMBER_GAP = 12, BAR_BOTTOM = 18 };

static int level_of(const VolumeScreen *volume)
{
    return (int)player_volume(volume->config.player, player_output());
}

static void draw_number(const VolumeScreen *volume, Canvas *canvas, Rect area)
{
    const Theme *theme = volume->config.theme;
    char text[NUMBER_BYTES];
    StringBuilder builder = string_builder_make(text, sizeof text);
    string_builder_append_unsigned(&builder, (uint32_t)level_of(volume));
    TextStyle style = {.font = theme->fonts.title, .color = theme->colors.text};
    Rect band = {area.x, area.y, area.width, font_line_height(theme->fonts.title) * 3 / 2};
    label_draw(canvas, style, (Label){.area = label_centered_area(theme->fonts.title, band, text),
                                      .text = text});
}

static void draw_bar(const VolumeScreen *volume, Canvas *canvas, Rect area)
{
    const Theme *theme = volume->config.theme;
    int padding = theme->metrics.padding;
    int level = level_of(volume);
    Rect track = {area.x + padding, area.y + area.height - BAR_BOTTOM,
                  area.width - 2 * padding, BAR_HEIGHT};
    md3_fill(canvas, theme, track, MD3_SHAPE_FULL, MD3_LEVEL_SURFACE_HIGHEST);
    int filled = track.width * level / HAL_AUDIO_VOLUME_MAX;
    if (filled > 0) {
        md3_fill_color(canvas, (Rect){track.x, track.y, filled, track.height}, MD3_SHAPE_FULL,
                       theme->colors.accent);
    }
}

static void step_level(VolumeScreen *volume, int direction)
{
    Player *player = volume->config.player;
    PlayerOutput output = player_output();
    int level = (int)player_volume(player, output) + direction;
    if (level < 0) {
        level = 0;
    }
    if (level > HAL_AUDIO_VOLUME_MAX) {
        level = HAL_AUDIO_VOLUME_MAX;
    }
    player_set_volume(player, output, (uint8_t)level);
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    VolumeScreen *volume = context;
    (void)now_ms;
    if (event.key == KEY_BACK) {
        return navigation_exit_action(event);
    }
    if ((event.key != KEY_VOLUME_UP && event.key != KEY_VOLUME_DOWN) ||
        event.chord != KEY_CHORD_NONE || (uint32_t)event.gesture > KEY_GESTURE_REPEAT) {
        return screen_action_none();
    }
    step_level(volume, event.key == KEY_VOLUME_UP ? 1 : -1);
    settings_capture(&volume->config.store->settings, volume->config.player);
    return screen_action_none();
}

static void update(void *context, uint32_t now_ms)
{
    (void)context;
    (void)now_ms;
}

static void draw(void *context, Canvas *canvas)
{
    const VolumeScreen *volume = context;
    const Theme *theme = volume->config.theme;
    Rect content = theme_content_area(theme);
    canvas_fill_rect(canvas, content, theme->colors.background);
    header_draw(canvas, theme, i18n_text(STR_VOLUME));
    Rect band = {content.x, content.y + NUMBER_GAP, content.width, content.height - NUMBER_GAP};
    draw_number(volume, canvas, band);
    draw_bar(volume, canvas, content);
}

Screen *volume_screen_init(VolumeScreen *volume, VolumeConfig config)
{
    *volume = (VolumeScreen){.config = config};
    volume->screen = (Screen){
        .title = i18n_text(STR_VOLUME),
        .context = volume,
        .enter = NULL,
        .handle_key = handle_key,
        .update = update,
        .draw = draw,
    };
    return &volume->screen;
}

ScreenAction volume_screen_open(void *context)
{
    return screen_action_push(&((VolumeScreen *)context)->screen);
}

int volume_screen_level(const VolumeScreen *volume)
{
    return level_of(volume);
}
