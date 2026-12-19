#include "now_playing_screen.h"

#include <stddef.h>

#include "app_screens.h"
#include "board_layout.h"
#include "cassette_art.h"
#include "cassette_now_playing.h"
#include "core/deadline.h"
#include "core/format.h"
#include "core/i18n.h"
#include "core/string_builder.h"
#include "fonts/fonts.h"
#include "hal/power.h"
#include "neon_art.h"
#include "playback/spoken.h"
#include "settings/settings.h"
#include "ui/footer_hints.h"
#include "ui/header.h"
#include "ui/icons.h"
#include "ui/label.h"
#include "ui/marquee.h"
#include "ui/message_screen.h"
#include "ui/md3.h"

enum {
    MS_PER_SECOND = 1000,
    ART_SPINE = 3,
    ART_SHADOW = 5,
    ART_PLATE = 4,
    LINE_GAP = 3,
    TRANSPORT_ICON = 12,
    TRANSPORT_GAP = 6,
    TRANSPORT_RULE = 8,
    TIME_CAPACITY = 16,
    BADGE_SIZE = 40,
    BADGE_ICON_SIZE = 18,
    STATUS_CAPACITY = 64,
    BITRATE_CAPACITY = 24,
    RATE_CAPACITY = 16
};

enum {
    SKIP_TOAST_CAPACITY = 32
};

static const char SEPARATOR[] = " \xC2\xB7 ";

const char *now_playing_codec_name(HalAudioCodec codec)
{
    switch (codec) {
    case HAL_AUDIO_CODEC_FLAC:
        return "FLAC";
    case HAL_AUDIO_CODEC_MP3:
        return "MP3";
    case HAL_AUDIO_CODEC_WAV:
        return "WAV";
    case HAL_AUDIO_CODEC_AAC:
        return "AAC";
    case HAL_AUDIO_CODEC_ALAC:
        return "ALAC";
    case HAL_AUDIO_CODEC_VORBIS:
        return i18n_text(STR_CODEC_VORBIS);
    case HAL_AUDIO_CODEC_AIFF:
        return i18n_text(STR_CODEC_AIFF);
    case HAL_AUDIO_CODEC_DSD:
        return i18n_text(STR_CODEC_DSD);
    case HAL_AUDIO_CODEC_WMA:
        return i18n_text(STR_CODEC_WMA);
    case HAL_AUDIO_CODEC_APE:
        return i18n_text(STR_CODEC_APE);
    case HAL_AUDIO_CODEC_OPUS:
        return i18n_text(STR_CODEC_OPUS);
    case HAL_AUDIO_CODEC_UNKNOWN:
        return "";
    }
    return "";
}

void now_playing_stream_text(HalAudioFormat format, char *buffer, size_t capacity)
{
    StringBuilder builder = string_builder_make(buffer, capacity);
    if (format.codec == HAL_AUDIO_CODEC_UNKNOWN || format.sample_rate == 0) {
        return;
    }
    if (format.bits_per_sample > 0) {
        i18n_format_counts(&builder, STR_BIT_DEPTH, format.bits_per_sample, 0);
        string_builder_append(&builder, SEPARATOR);
    }
    char rate[RATE_CAPACITY];
    format_sample_rate(format.sample_rate, rate, sizeof rate);
    string_builder_append(&builder, rate);
}

static void join(StringBuilder *builder, const char *part)
{
    if (part[0] == '\0') {
        return;
    }
    if (builder->length > 0) {
        string_builder_append(builder, SEPARATOR);
    }
    string_builder_append(builder, part);
}

void now_playing_format_text(const PlayerStatus *status, char *buffer, size_t capacity,
                             unsigned parts)
{
    HalAudioFormat format = status->format;
    StringBuilder builder = string_builder_make(buffer, capacity);
    char part[BITRATE_CAPACITY + RATE_CAPACITY];
    if ((parts & NOW_PLAYING_FORMAT_STREAM) != 0) {
        join(&builder, now_playing_codec_name(format.codec));
        now_playing_stream_text(format, part, sizeof part);
        join(&builder, part);
    }
    part[0] = '\0';
    if ((parts & NOW_PLAYING_FORMAT_BITRATE) != 0 && format.codec != HAL_AUDIO_CODEC_UNKNOWN &&
        format.bitrate_kbps > 0) {
        format_bitrate(format.bitrate_kbps, part, sizeof part);
    }
    join(&builder, part);
}

int now_playing_progress_width(uint32_t position_ms, uint32_t duration_ms, int width)
{
    if (duration_ms == 0) {
        return 0;
    }
    if (position_ms >= duration_ms) {
        return width;
    }
    return (int)((uint64_t)position_ms * (uint64_t)width / duration_ms);
}

NowPlayingFeedback now_playing_feedback_for(NowPlayingCommand command, PlayerState after)
{
    switch (command) {
    case NOW_PLAYING_VOLUME_UP:
    case NOW_PLAYING_VOLUME_DOWN:
        return NOW_PLAYING_FEEDBACK_VOLUME;
    case NOW_PLAYING_NEXT:
        return NOW_PLAYING_FEEDBACK_NEXT;
    case NOW_PLAYING_PREVIOUS:
        return NOW_PLAYING_FEEDBACK_PREVIOUS;
    case NOW_PLAYING_TOGGLE_PAUSE:
        return after == PLAYER_PAUSED ? NOW_PLAYING_FEEDBACK_PAUSE : NOW_PLAYING_FEEDBACK_PLAY;
    default:
        return NOW_PLAYING_FEEDBACK_NONE;
    }
}

bool now_playing_feedback_visible(NowPlayingFeedback feedback, uint32_t started_ms, uint32_t now_ms)
{
    if (feedback == NOW_PLAYING_FEEDBACK_NONE) {
        return false;
    }
    uint32_t duration = feedback == NOW_PLAYING_FEEDBACK_VOLUME ? NOW_PLAYING_VOLUME_FEEDBACK_MS
                                                                : NOW_PLAYING_BADGE_MS;
    return !deadline_elapsed(now_ms, started_ms, duration);
}

int now_playing_volume_width(uint8_t volume, int width)
{
    uint8_t level = volume < SETTINGS_VOLUME_MAX ? volume : SETTINGS_VOLUME_MAX;
    return level * width / SETTINGS_VOLUME_MAX;
}

static uint32_t clamp_ms(uint32_t value, uint32_t high)
{
    return value > high ? high : value;
}

uint32_t now_playing_scrub_rate(uint32_t duration_ms, uint32_t held_ms)
{
    if (held_ms >= NOW_PLAYING_SCRUB_FAST_AFTER_MS) {
        return clamp_ms(duration_ms / NOW_PLAYING_SCRUB_FAST_DIVISOR,
                        NOW_PLAYING_SCRUB_FAST_MAX_MS_PER_S);
    }
    return clamp_ms(duration_ms / NOW_PLAYING_SCRUB_DIVISOR, NOW_PLAYING_SCRUB_MAX_MS_PER_S);
}

uint32_t now_playing_scrub_distance(uint32_t duration_ms, uint32_t held_ms)
{
    uint32_t slow_ms = clamp_ms(held_ms, NOW_PLAYING_SCRUB_FAST_AFTER_MS);
    uint64_t moved =
        ((uint64_t)now_playing_scrub_rate(duration_ms, 0) * slow_ms +
         (uint64_t)now_playing_scrub_rate(duration_ms, NOW_PLAYING_SCRUB_FAST_AFTER_MS) *
             (held_ms - slow_ms)) /
        MS_PER_SECOND;
    return moved < duration_ms ? (uint32_t)moved : duration_ms;
}

uint32_t now_playing_scrub_preview(const NowPlayingScrub *scrub, uint32_t now_ms)
{
    uint32_t held_ms = now_ms - scrub->started_ms;
    uint32_t distance =
        clamp_ms(now_playing_scrub_distance(scrub->duration_ms, held_ms > INT32_MAX ? 0 : held_ms),
                 INT32_MAX);
    return now_playing_scrub_target(scrub->base_ms, scrub->duration_ms,
                                    scrub->back ? -(int32_t)distance : (int32_t)distance);
}

static void scrub_begin(NowPlayingScreen *now_playing, bool back)
{
    PlayerStatus status;
    if (!now_playing_scrub_status(now_playing, &status, now_playing->now_ms)) {
        return;
    }
    uint32_t base = now_playing_scrub_target(status.position_ms, status.duration_ms, 0);
    now_playing->scrub = (NowPlayingScrub){.started_ms = now_playing->now_ms,
                                           .base_ms = base,
                                           .target_ms = base,
                                           .shown_ms = base,
                                           .duration_ms = status.duration_ms,
                                           .token = player_token(now_playing->config.player),
                                           .active = true,
                                           .back = back,
                                           .cable = hal_power_cable()};
}

static ScreenAction run_command(NowPlayingScreen *now_playing, NowPlayingCommand command)
{
    switch (command) {
    case NOW_PLAYING_SEEK_FORWARD_START:
    case NOW_PLAYING_SEEK_BACK_START:
        scrub_begin(now_playing, command == NOW_PLAYING_SEEK_BACK_START);
        break;
    case NOW_PLAYING_LEAVE:
        return screen_action_pop();
    case NOW_PLAYING_QUICK_SETTINGS:
        return now_playing->config.quick_settings != NULL
                   ? screen_action_push(now_playing->config.quick_settings)
                   : screen_action_none();
    case NOW_PLAYING_LYRICS:
        return now_playing->config.lyrics != NULL ? screen_action_push(now_playing->config.lyrics)
                                                  : screen_action_none();
    case NOW_PLAYING_HOME:
        return screen_action_pop_to_root();
    default:
        now_playing_player_command(now_playing, command, now_playing->now_ms);
        break;
    }
    return screen_action_none();
}

static void load_cover(NowPlayingScreen *now_playing, uint16_t album)
{
    CoverCache *covers = now_playing->config.covers;
    Image image;
    now_playing->cover_album = album;
    if (covers != NULL && cover_cache_full(covers, album, &image) != COVER_LOADED) {
        cover_cache_load_full(covers, album);
    }
}

static void load_texts(NowPlayingScreen *now_playing, uint16_t track_index)
{
    const Library *library = now_playing->config.library;
    LibraryTrack track;
    LibraryAlbum album;
    LibraryGroup artist;
    now_playing->title[0] = '\0';
    now_playing->artist[0] = '\0';
    now_playing->album[0] = '\0';
    if (!library_read_track(library, track_index, &track)) {
        return;
    }
    load_cover(now_playing, track.album);
    library_read_string(library, track.title, now_playing->title, NOW_PLAYING_TEXT_CAPACITY);
    if (library_read_group(library, LIBRARY_ARTISTS, track.artist, &artist)) {
        library_read_string(library, artist.name, now_playing->artist, NOW_PLAYING_TEXT_CAPACITY);
    }
    if (library_read_album(library, track.album, &album)) {
        library_read_string(library, album.title, now_playing->album, NOW_PLAYING_TEXT_CAPACITY);
    }
}

static void refresh(NowPlayingScreen *now_playing, uint32_t now_ms)
{
    now_playing->now_ms = now_ms;
    now_playing->status = player_status(now_playing->config.player);
    bool changed = !now_playing->has_text || now_playing->text_track != now_playing->status.track;
    if (now_playing->status.has_track && changed) {
        load_texts(now_playing, now_playing->status.track);
        now_playing->has_text = true;
        now_playing->text_track = now_playing->status.track;
        now_playing->text_changed_ms = now_ms;
    }
}

StringId now_playing_skip_outcome(bool next, PlayerStatus before, PlayerStatus after)
{
    if (before.spoken) {
        return next ? STR_JUMPED_FORWARD : STR_JUMPED_BACK;
    }
    bool moved = after.track != before.track || after.place.number != before.place.number;
    bool restarted = !moved && after.position_ms < before.position_ms;
    if (next) {
        return moved || restarted ? STR_SKIPPED_TO_NEXT : STR_SKIPPED_NOTHING;
    }
    if (moved) {
        return STR_SKIPPED_TO_PREVIOUS;
    }
    return restarted ? STR_SKIPPED_TO_START : STRING_COUNT;
}

static void announce_skip(NowPlayingScreen *now_playing, bool next, PlayerStatus before,
                          uint32_t now_ms)
{
    StringId outcome = now_playing_skip_outcome(next, before, now_playing->status);
    if (outcome == STRING_COUNT) {
        return;
    }
    char text[SKIP_TOAST_CAPACITY];
    StringBuilder builder = string_builder_make(text, sizeof text);
    uint32_t jump_ms = next ? SPOKEN_JUMP_FORWARD_MS : SPOKEN_JUMP_BACK_MS;
    i18n_format_counts(&builder, outcome, jump_ms / MS_PER_SECOND, 0);
    toast_show(now_playing->config.toast, text, now_ms);
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    now_playing->now_ms = now_ms;
    NowPlayingCommand command = now_playing_command_for(event);
    PlayerStatus before = player_status(now_playing->config.player);
    ScreenAction action = run_command(now_playing, command);
    refresh(now_playing, now_ms);
    NowPlayingFeedback feedback = now_playing_feedback_for(command, now_playing->status.state);
    if (feedback != NOW_PLAYING_FEEDBACK_NONE) {
        now_playing->feedback = feedback;
        now_playing->feedback_started_ms = now_ms;
    }
    bool skip = command == NOW_PLAYING_NEXT || command == NOW_PLAYING_PREVIOUS;
    if (event.chord && skip && now_playing->config.toast != NULL) {
        announce_skip(now_playing, command == NOW_PLAYING_NEXT, before, now_ms);
    }
    return action;
}

static ScreenAction handle_app_key(void *context, KeyEvent event, uint32_t now_ms)
{
    if (event.key != KEY_PLAY || event.gesture != KEY_GESTURE_LONG_PRESS ||
        event.chord != KEY_CHORD_NONE) {
        return handle_key(context, event, now_ms);
    }
    NowPlayingScreen *now_playing = context;
    refresh(now_playing, now_ms);
    if (!now_playing->status.has_track) {
        return screen_action_none();
    }
    AppScreens *screens = (AppScreens *)((char *)now_playing - offsetof(AppScreens, now_playing));
    Screen *actions = browse_pool_song_actions(&screens->browse, now_playing->status.track,
                                               now_playing->title, now_ms);
    return screen_action_push(actions);
}

static void enter(void *context, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    now_playing->has_text = false;
    now_playing->destination = NULL;
    now_playing->feedback = NOW_PLAYING_FEEDBACK_NONE;
    refresh(now_playing, now_ms);
}

static bool showing(const NowPlayingScreen *now_playing, NowPlayingFeedback feedback)
{
    return now_playing->feedback == feedback &&
           now_playing_feedback_visible(feedback, now_playing->feedback_started_ms,
                                        now_playing->now_ms);
}

static void update(void *context, uint32_t now_ms)
{
    NowPlayingScreen *now_playing = context;
    refresh(now_playing, now_ms);
    if (now_playing->scrub.active) {
        now_playing->scrub.target_ms = now_playing_scrub_preview(&now_playing->scrub, now_ms);
    }
    if (!now_playing->config.player->cassette.flip) {
        now_playing->flip_prompted = false;
    } else if (!now_playing->flip_prompted && now_playing->config.flip != NULL) {
        now_playing->flip_prompted = true;
        now_playing->destination = now_playing->config.flip;
    }
}

static NowPlayingStyle style_of(const NowPlayingScreen *now_playing)
{
    return now_playing->config.settings != NULL
               ? settings_now_playing_style(now_playing->config.settings)
               : NOW_PLAYING_COVER;
}

static bool edge_to_edge(const NowPlayingScreen *now_playing)
{
    return style_of(now_playing) == NOW_PLAYING_EDGE_TO_EDGE;
}

static bool styled(const NowPlayingScreen *now_playing)
{
    return settings_now_playing_uses_stage(style_of(now_playing)) &&
           now_playing->config.cassette_draw != NULL;
}

static bool staged(const NowPlayingScreen *now_playing)
{
    NowPlayingStyle style = style_of(now_playing);
    return styled(now_playing) && (style == NOW_PLAYING_VU || style == NOW_PLAYING_SPECTRUM);
}

int now_playing_title_lift(const Theme *theme)
{
    if (!theme_is_portrait(theme)) {
        return 0;
    }
    const char *title = i18n_text(STR_NOW_PLAYING);
    const Font *font = theme->fonts.header;
    int width = theme->metrics.screen_width - 2 * theme->metrics.padding;
    if (text_width(font, title) <= header_title_bounds(theme).width) {
        return 0;
    }
    return label_wrap_count(font, title, width) * font_line_height(font);
}

NowPlayingFrame now_playing_frame(const Theme *theme, bool stage)
{
    return board_now_playing_frame(theme, stage, now_playing_title_lift(theme));
}

static bool previewing(const NowPlayingScreen *now_playing)
{
    const NowPlayingScrub *scrub = &now_playing->scrub;
    return scrub->active && now_playing->config.player != NULL &&
           scrub->token == player_token(now_playing->config.player);
}

static void watch_position(const NowPlayingScreen *now_playing, MarqueeBand band, Rect area)
{
    marquee_watch_area(previewing(now_playing) ? MARQUEE_BAND_TEXT : band, area);
}

static uint32_t shown_position(const NowPlayingScreen *now_playing)
{
    const PlayerStatus *status = &now_playing->status;
    if (previewing(now_playing)) {
        return now_playing_scrub_preview(&now_playing->scrub, now_playing->now_ms);
    }
    return status->state == PLAYER_PLAYING && status->position_ms < status->duration_ms
               ? status->position_ms / MS_PER_SECOND * MS_PER_SECOND
               : status->position_ms;
}

static Rect stage_of(const Theme *theme, Rect art)
{
    int width = theme_is_portrait(theme) ? theme->metrics.screen_width
                                         : art.x + art.width + theme->metrics.padding - ART_SPINE;
    return (Rect){0, art.y - theme->metrics.padding, width,
                  art.height + theme->metrics.padding + ART_SHADOW + 2};
}

static bool touches(const Canvas *canvas, Rect area)
{
    return !rect_is_empty(rect_intersection(canvas->clip, area));
}

static void draw_stage(const NowPlayingScreen *now_playing, Canvas *canvas, bool artwork, Rect art)
{
    const Theme *theme = now_playing->config.theme;
    (void)artwork;
    Rect outer = {art.x - ART_PLATE, art.y - ART_PLATE, art.width + 2 * ART_PLATE,
                  art.height + 2 * ART_PLATE};
    Rect inner = {outer.x + 1, outer.y + 1, outer.width - 2, outer.height - 2};
    md3_fill_color(canvas, outer, MD3_SHAPE_LARGE, md3_surface(theme, MD3_LEVEL_SURFACE_HIGHEST));
    md3_fill_color(canvas, inner, MD3_SHAPE_LARGE, md3_surface(theme, MD3_LEVEL_SURFACE_CONTAINER));
}

static bool draw_photo(const NowPlayingScreen *now_playing, Canvas *canvas, Rect art)
{
    const CoverCache *covers = now_playing->config.covers;
    Image image;
    if (covers == NULL ||
        cover_cache_full(covers, now_playing->cover_album, &image) != COVER_LOADED) {
        return false;
    }
    image_draw_quad(canvas, image, (Quad){art.x, art.width, art.y, art.height, art.y, art.height});
    return true;
}

static void draw_art(const NowPlayingScreen *now_playing, Canvas *canvas, bool artwork, Rect art)
{
    const Theme *theme = now_playing->config.theme;
    bool bleed = edge_to_edge(now_playing);
    if (!bleed) {
        draw_stage(now_playing, canvas, artwork, art);
    }
    if (draw_photo(now_playing, canvas, art)) {
        if (!bleed) {
            md3_round_clear(canvas, art, MD3_SHAPE_MEDIUM,
                            md3_surface(theme, MD3_LEVEL_SURFACE_CONTAINER));
        }
        return;
    }
    Color well = bleed ? theme->colors.backdrop_top : md3_surface(theme, MD3_LEVEL_SURFACE_LOW);
    if (bleed) {
        canvas_fill_rect(canvas, art, well);
    } else {
        md3_fill_color(canvas, art, MD3_SHAPE_MEDIUM, well);
    }
    Rect tape = {art.x + (art.width - CASSETTE_WIDTH) / 2,
                 art.y + (art.height - CASSETTE_HEIGHT) / 2, CASSETTE_WIDTH, CASSETTE_HEIGHT};
    watch_position(now_playing, MARQUEE_BAND_TAPE, tape);
    cassette_art_draw(canvas, tape, theme,
                      (CassetteTape){shown_position(now_playing), now_playing->status.duration_ms,
                                     FIRMWARE_SHORT_NAME});
}

typedef struct ColumnFlow {
    const NowPlayingScreen *screen;
    Canvas *canvas;
    Rect area;
} ColumnFlow;

static void draw_scrolling(const NowPlayingScreen *now_playing, Canvas *canvas, Label label,
                           TextStyle style)
{
    int width = text_width(style.font, label.text);
    if (width <= label.area.width) {
        label_draw(canvas, style, label);
        return;
    }
    MarqueeTiming timing = now_playing->config.theme->marquee;
    uint32_t elapsed = now_playing->now_ms - now_playing->text_changed_ms;
    int offset = marquee_offset_in(timing, width, label.area, elapsed);
    label_draw_scrolling(canvas, style, label, (Marquee){.offset = offset, .gap = timing.gap_px});
}

static void flow_skip(ColumnFlow *flow, int height)
{
    flow->area.y += height + LINE_GAP;
    flow->area.height -= height + LINE_GAP;
}

static void flow_text(ColumnFlow *flow, TextStyle style, const char *text, int lines)
{
    int line = font_line_height(style.font);
    if (text[0] == '\0') {
        return;
    }
    bool still = styled(flow->screen);
    int count = lines > 1 ? label_wrap_count(style.font, text, flow->area.width) : 1;
    int shown = count < lines ? count : lines;
    bool wrap = count > 1 && (count <= lines || still);
    Label label = {{flow->area.x, flow->area.y, flow->area.width, wrap ? line * shown : line},
                   text};
    if (label.area.height > flow->area.height) {
        flow->area.height = -1;
        return;
    }
    if (wrap) {
        label_draw_paragraph(flow->canvas, style, label);
    } else if (still) {
        label_draw(flow->canvas, style, label);
    } else {
        draw_scrolling(flow->screen, flow->canvas, label, style);
    }
    flow_skip(flow, label.area.height);
}

static void draw_names(ColumnFlow *flow)
{
    const NowPlayingScreen *now_playing = flow->screen;
    const Theme *theme = now_playing->config.theme;
    bool portrait = theme_is_portrait(theme);
    bool cassette_full = now_playing->screen.full_screen && !edge_to_edge(now_playing);
    bool large = board_text_size(theme) == TEXT_SIZE_LARGE && !portrait && !cassette_full;
    bool cassette = styled(now_playing) && style_of(now_playing) == NOW_PLAYING_CASSETTE;
    const Font *album = large ? &FONT_INTER_REGULAR_22 : theme->fonts.small;
    flow_text(flow, (TextStyle){theme->fonts.title, theme->colors.text, false}, now_playing->title,
              portrait || edge_to_edge(now_playing) ? 2 : 1);
    const Font *artist = cassette_full ? theme->fonts.small : theme->fonts.body;
    int reserve = flow->area.y + 2 * (font_line_height(artist) + LINE_GAP);
    flow_text(flow, (TextStyle){artist, theme->colors.accent, false}, now_playing->artist,
              cassette ? 1 : 2);
    int spare = reserve - flow->area.y;
    if (staged(now_playing) && !portrait && spare > 0 &&
        flow->area.height - spare >= font_line_height(album)) {
        flow_skip(flow, spare - LINE_GAP);
    }
    flow_text(flow, (TextStyle){album, theme->colors.text_secondary, false}, now_playing->album, 1);
}

static void flow_pill(ColumnFlow *flow, const Theme *theme, const char *text)
{
    if (text[0] == '\0') {
        return;
    }
    const Font *font = theme->fonts.small;
    int line = font_line_height(font);
    int pill_h = line + 4;
    if (pill_h > flow->area.height) {
        flow_text(flow, (TextStyle){font, theme->colors.text_secondary, false}, text, 1);
        return;
    }
    int tw = text_width(font, text);
    int pw = tw + 14;
    if (pw > flow->area.width) {
        pw = flow->area.width;
    }
    Rect pill = {flow->area.x, flow->area.y + 1, pw, pill_h};
    md3_fill(flow->canvas, theme, pill, MD3_SHAPE_FULL, MD3_LEVEL_SURFACE_HIGH);
    label_draw(flow->canvas, (TextStyle){font, md3_primary(theme), false},
               (Label){{pill.x + 7, pill.y + 2, pill.width - 14, line}, text});
    flow_skip(flow, pill_h + 1);
}

static void draw_format(ColumnFlow *flow)
{
    const NowPlayingScreen *now_playing = flow->screen;
    const Theme *theme = now_playing->config.theme;
    TextStyle style = {theme->fonts.small, theme->colors.text_secondary, false};
    char text[STATUS_CAPACITY];
    now_playing_format_text(&now_playing->status, text, sizeof text, NOW_PLAYING_FORMAT_ALL);
    if (text_width(style.font, text) + 14 <= flow->area.width) {
        flow_pill(flow, theme, text);
        return;
    }
    now_playing_format_text(&now_playing->status, text, sizeof text, NOW_PLAYING_FORMAT_STREAM);
    if (text_width(style.font, text) + 14 <= flow->area.width) {
        flow_pill(flow, theme, text);
    } else {
        flow_text(flow, style, text, 1);
    }
    now_playing_format_text(&now_playing->status, text, sizeof text, NOW_PLAYING_FORMAT_BITRATE);
    flow_text(flow, style, text, 1);
}

static void draw_column(const NowPlayingScreen *now_playing, Canvas *canvas, Rect column)
{
    ColumnFlow flow = {now_playing, canvas, column};
    draw_names(&flow);
    if (!now_playing->screen.full_screen || edge_to_edge(now_playing)) {
        draw_format(&flow);
    }
}

static void draw_progress(const NowPlayingScreen *now_playing, Canvas *canvas, Rect bar)
{
    const Theme *theme = now_playing->config.theme;
    bool preview = previewing(now_playing);
    bool volume = !preview && showing(now_playing, NOW_PLAYING_FEEDBACK_VOLUME);
    int filled = volume ? now_playing_volume_width(now_playing->status.volume, bar.width)
                        : now_playing_progress_width(shown_position(now_playing),
                                                     now_playing->status.duration_ms, bar.width);
    Color fill = volume ? theme->colors.accent_alt : theme->colors.accent;
    watch_position(now_playing, MARQUEE_BAND_TIME,
                   (Rect){bar.x, bar.y - 4, bar.width, bar.height + 8});
    md3_fill_color(canvas, bar, MD3_SHAPE_FULL, md3_surface(theme, MD3_LEVEL_SURFACE_HIGHEST));
    if (filled > 0) {
        int wide = filled < bar.height ? bar.height : filled;
        md3_fill_color(canvas, (Rect){bar.x, bar.y, wide, bar.height}, MD3_SHAPE_FULL, fill);
    }
    int knob = bar.height + 7;
    int left = bar.x + filled - knob / 2;
    left = left < bar.x ? bar.x : left;
    left = left > bar.x + bar.width - knob ? bar.x + bar.width - knob : left;
    Rect ring = {left, bar.y + bar.height / 2 - knob / 2, knob, knob};
    md3_fill_color(canvas, ring, MD3_SHAPE_FULL, md3_primary_container(theme));
    md3_fill_color(canvas, (Rect){ring.x + 2, ring.y + 2, knob - 4, knob - 4}, MD3_SHAPE_FULL,
                   fill);
}

static void draw_aligned(Canvas *canvas, TextStyle style, Rect area, const char *text, int share)
{
    int width = text_width(style.font, text);
    Rect place = {area.x + (area.width - width) * share / 2, area.y, width, area.height};
    label_draw(canvas, style, (Label){.area = place, .text = text});
}

static uint32_t whole_seconds_left(uint32_t position_ms, uint32_t duration_ms)
{
    uint32_t position_s = position_ms / MS_PER_SECOND;
    uint32_t duration_s = duration_ms / MS_PER_SECOND;
    return duration_s > position_s ? (duration_s - position_s) * MS_PER_SECOND : 0;
}

static void draw_place(const NowPlayingScreen *now_playing, Canvas *canvas, TextStyle style,
                       Rect area, const char *left, const char *right)
{
    if (now_playing->status.place.total == 0) {
        return;
    }
    char place[TIME_CAPACITY * 2];
    StringBuilder builder = string_builder_make(place, sizeof place);
    i18n_format_counts(&builder, STR_PLACE, now_playing->status.place.number,
                       now_playing->status.place.total);
    int center = text_width(style.font, place);
    int offset = (area.width - center) / 2;
    int pad = now_playing->config.theme->metrics.padding;
    int left_edge = TRANSPORT_ICON + TRANSPORT_GAP + pad + text_width(style.font, left) + 8;
    int right_edge = area.width - pad - text_width(style.font, right) - 8;
    if (left_edge <= offset && offset + center <= right_edge) {
        const Theme *theme = now_playing->config.theme;
        Rect pill = {area.x + offset - 6, area.y + 1, center + 12, area.height - 2};
        md3_fill(canvas, theme, pill, MD3_SHAPE_FULL, MD3_LEVEL_SURFACE_HIGH);
        label_draw(canvas, style,
                   (Label){.area = {area.x + offset, area.y, center, area.height}, .text = place});
    }
}

static void draw_times(const NowPlayingScreen *now_playing, Canvas *canvas, Rect area)
{
    const Theme *theme = now_playing->config.theme;
    uint32_t position_ms = shown_position(now_playing);
    uint32_t remaining_ms = whole_seconds_left(position_ms, now_playing->status.duration_ms);
    char elapsed[TIME_CAPACITY];
    char remaining[TIME_CAPACITY] = "-";
    format_duration(position_ms, elapsed, sizeof elapsed);
    format_duration(remaining_ms, remaining + 1, sizeof remaining - 1);
    const char *left = elapsed;
    const char *right = remaining;
    bool preview = previewing(now_playing);
    bool volume = !preview && showing(now_playing, NOW_PLAYING_FEEDBACK_VOLUME);
    if (preview) {
        right = i18n_text(STR_SCRUB_PREVIEW);
        marquee_watch(MARQUEE_STEP_MS);
    } else if (volume) {
        left = i18n_text(STR_VOLUME);
        StringBuilder level = string_builder_make(remaining, sizeof remaining);
        string_builder_append_unsigned(&level, now_playing->status.volume);
    }
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.text_secondary};
    watch_position(now_playing, MARQUEE_BAND_TIME, area);
    if (!preview && !volume) {
        draw_place(now_playing, canvas, style, area, left, right);
    }
    int disc = area.height < 18 ? area.height : 18;
    Rect badge = {area.x, area.y + (area.height - disc) / 2, disc, disc};
    md3_fill_color(canvas, badge, MD3_SHAPE_FULL, md3_primary_container(theme));
    Rect icon = {badge.x + (disc - TRANSPORT_ICON) / 2, badge.y + (disc - TRANSPORT_ICON) / 2,
                 TRANSPORT_ICON, TRANSPORT_ICON};
    IconId state = now_playing->status.state == PLAYER_PAUSED ? ICON_PAUSE : ICON_PLAY;
    Color ink = md3_primary(theme);
    icon_draw(canvas, state, icon, (IconInk){ink, ink});
    Rect text = {area.x + disc + TRANSPORT_GAP, area.y, area.width - disc - TRANSPORT_GAP,
                 area.height};
    label_draw(canvas, style, (Label){.area = text, .text = left});
    style.color = preview ? theme->colors.accent : style.color;
    draw_aligned(canvas, style, area, right, 2);
}

static void modes_text(const NowPlayingScreen *now_playing, StringBuilder *builder)
{
    const PlayerStatus *status = &now_playing->status;
    const Settings *settings = now_playing->config.settings;
    if (status->repeat != REPEAT_OFF) {
        join(builder, i18n_text(status->repeat == REPEAT_ONE ? STR_REPEAT_ONE : STR_REPEAT_ALL));
    }
    if (settings != NULL && settings->playback_speed != SETTINGS_SPEED_NORMAL &&
        settings->playback_speed < SETTINGS_SPEED_COUNT) {
        join(builder, i18n_text(SETTINGS_SPEED_LABELS[settings->playback_speed]));
    }
}

static void tape_text(const NowPlayingScreen *now_playing, char *buffer, size_t capacity)
{
    const CassetteState *tape = &now_playing->config.player->cassette;
    StringBuilder side = string_builder_make(buffer, capacity);
    if (tape->flip) {
        string_builder_append(
            &side, i18n_text(tape->side == 0 ? STR_SIDE_A_FINISHED : STR_SIDE_B_FINISHED));
        return;
    }
    char entry[16];
    StringBuilder number = string_builder_make(entry, sizeof entry);
    uint32_t first = tape->side == 0 ? 0 : tape->split;
    string_builder_append_unsigned(&number, now_playing->status.place.number - first);
    i18n_format_text(&side, tape->side == 0 ? STR_TAPE_SIDE_A : STR_TAPE_SIDE_B, entry);
}

static void status_text(const NowPlayingScreen *now_playing, char *buffer, size_t capacity)
{
    StringBuilder builder = string_builder_make(buffer, capacity);
    modes_text(now_playing, &builder);
    if (now_playing->config.player != NULL && now_playing->config.player->cassette.active) {
        char tape[STATUS_CAPACITY];
        tape_text(now_playing, tape, sizeof tape);
        join(&builder, tape);
    }
    if (now_playing->status.ab_repeat != 0 ||
        (now_playing->repeat_feedback_ms != 0 &&
         !deadline_elapsed(now_playing->now_ms, now_playing->repeat_feedback_ms,
                           NOW_PLAYING_BADGE_MS))) {
        static const StringId states[] = {STR_AB_OFF, STR_AB_A, STR_AB_LOOP};
        join(&builder, i18n_text(states[now_playing->status.ab_repeat]));
    }
}

static const FooterHint LYRICS_HINT[] = {{FOOTER_KEY_HOLD_MENU, STR_HINT_SHOW_LYRICS}};
static const FooterHints LYRICS_CUE = {
    .items = LYRICS_HINT, .count = 1, .align = FOOTER_ALIGN_START};

static bool lyrics_cued(const NowPlayingScreen *now_playing)
{
    return now_playing->config.lyrics != NULL &&
           (now_playing->config.settings == NULL ||
            (now_playing->config.settings->long_press_action == 0 &&
             settings_button_action(now_playing->config.settings, PLAYBACK_MENU_HOLD) ==
                 BUTTON_ACTION_DEFAULT));
}

static void draw_cue(const NowPlayingScreen *now_playing, Canvas *canvas, Rect area)
{
    const Theme *theme = now_playing->config.theme;
    char modes[STATUS_CAPACITY];
    status_text(now_playing, modes, sizeof modes);
    if (modes[0] == '\0' && lyrics_cued(now_playing)) {
        footer_hints_draw_inline(canvas, theme, area, LYRICS_CUE);
        return;
    }
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.text_secondary};
    draw_aligned(canvas, style, area, modes, theme_is_portrait(theme) ? 1 : 0);
}

static const uint8_t BADGE_ICONS[] = {
    [NOW_PLAYING_FEEDBACK_NEXT] = ICON_NEXT,
    [NOW_PLAYING_FEEDBACK_PREVIOUS] = ICON_PREVIOUS,
    [NOW_PLAYING_FEEDBACK_PAUSE] = ICON_PAUSE,
    [NOW_PLAYING_FEEDBACK_PLAY] = ICON_PLAY,
};

static Rect centred(Rect art, int size)
{
    return (Rect){art.x + (art.width - size) / 2, art.y + (art.height - size) / 2, size, size};
}

static void draw_badge(const NowPlayingScreen *now_playing, Canvas *canvas, Rect art)
{
    NowPlayingFeedback feedback = now_playing->feedback;
    if (feedback == NOW_PLAYING_FEEDBACK_VOLUME || !showing(now_playing, feedback)) {
        return;
    }
    const Theme *theme = now_playing->config.theme;
    Rect outer = centred(art, BADGE_SIZE);
    Rect inner = {outer.x + 1, outer.y + 1, outer.width - 2, outer.height - 2};
    md3_fill_color(canvas, outer, MD3_SHAPE_FULL, md3_primary(theme));
    md3_fill_color(canvas, inner, MD3_SHAPE_FULL, md3_primary_container(theme));
    Color ink = md3_on_primary_container(theme);
    icon_draw(canvas, (IconId)BADGE_ICONS[feedback], centred(art, BADGE_ICON_SIZE),
              (IconInk){ink, ink});
}

static void draw_title(const Theme *theme, Canvas *canvas, int lift)
{
    int padding = theme->metrics.padding;
    Rect area = {padding, theme->metrics.header_height + padding / 2,
                 theme->metrics.screen_width - 2 * padding, lift};
    label_draw_paragraph(canvas, (TextStyle){theme->fonts.header, theme->colors.text, false},
                         (Label){area, i18n_text(STR_NOW_PLAYING)});
}

static void draw_transport(const NowPlayingScreen *now_playing, Canvas *canvas,
                           NowPlayingFrame frame)
{
    const Theme *theme = now_playing->config.theme;
    if (theme_is_portrait(theme)) {
        Rect seam = {frame.progress.x, frame.progress.y - TRANSPORT_RULE, frame.progress.width, 1};
        canvas_fill_rect(canvas, seam, md3_surface(theme, MD3_LEVEL_SURFACE_HIGH));
    }
    draw_progress(now_playing, canvas, frame.progress);
    draw_times(now_playing, canvas, frame.times);
    draw_cue(now_playing, canvas, frame.cue);
}

static NowPlayingFrame edge_to_edge_frame(const Theme *theme)
{
    int wide = theme->metrics.screen_width;
    int high = theme->metrics.screen_height;
    int padding = theme->metrics.padding;
    int side = wide < high ? wide : high;
    if (theme_is_portrait(theme)) {
        int width = wide - 2 * padding;
        int column = side + NOW_PLAYING_COLUMN_GAP;
        return (NowPlayingFrame){{0, 0, side, side},
                                 {padding, column, width, high - 92 - column},
                                 {padding, high - 78, width, 3},
                                 {padding, high - 70, width, 20},
                                 {padding, high - 44, width, 44}};
    }
    int column = side + padding;
    int width = wide - column - padding;
    return (NowPlayingFrame){{0, 0, side, side},
                             {column, padding + 2, width, high - 68 - padding},
                             {column, high - 56, width, 3},
                             {column, high - 48, width, 20},
                             {column, high - 24, width, 22}};
}

static void draw(void *context, Canvas *canvas)
{
    const NowPlayingScreen *now_playing = context;
    const Theme *theme = now_playing->config.theme;
    Rect content = theme_content_area(theme);
    bool full = now_playing->screen.full_screen;
    bool bleed = edge_to_edge(now_playing);
    if (full) {
        canvas_clear(canvas, theme->colors.background);
    }
    bool artwork = !bleed && theme_art_draw(theme, canvas, THEME_ART_NOW_PLAYING, content);
    if (!artwork && !full) {
        canvas_fill_gradient(canvas, content, theme->colors.backdrop_top,
                             theme->colors.backdrop_bottom);
    }
    int lift = full ? 0 : now_playing_title_lift(theme);
    if (!full) {
        header_draw(canvas, theme, lift > 0 ? NULL : i18n_text(STR_NOW_PLAYING));
    }
    if (!now_playing->status.has_track) {
        message_draw(canvas, theme,
                     full ? (Rect){0, 0, theme->metrics.screen_width, theme->metrics.screen_height}
                          : content,
                     i18n_text(STR_NOTHING_PLAYING));
        return;
    }
    NowPlayingFrame frame = bleed ? edge_to_edge_frame(theme)
                                  : board_now_playing_frame(theme, styled(now_playing), lift);
    if (full && !bleed) {
        frame.art = cassette_landscape_body(theme);
        frame.column = cassette_landscape_metadata(frame.art);
    }
    if (styled(now_playing)) {
        if (!staged(now_playing)) {
            watch_position(now_playing, MARQUEE_BAND_TIME, content);
        }
        now_playing->config.cassette_draw(now_playing, canvas);
    } else if (touches(canvas, bleed ? frame.art : stage_of(theme, frame.art))) {
        draw_art(now_playing, canvas, artwork, frame.art);
    }
    if (bleed) {
        Rect panel = theme_is_portrait(theme)
                         ? (Rect){0, frame.art.height, theme->metrics.screen_width,
                                  theme->metrics.screen_height - frame.art.height}
                         : (Rect){frame.art.width, 0, theme->metrics.screen_width - frame.art.width,
                                  theme->metrics.screen_height};
        canvas_fill_gradient(canvas, panel, theme->colors.backdrop_top,
                             theme->colors.backdrop_bottom);
        Rect seam = theme_is_portrait(theme) ? (Rect){0, frame.art.height, frame.art.width, 1}
                                             : (Rect){frame.art.width, 0, 1, frame.art.height};
        canvas_fill_rect(canvas, seam, md3_primary_container(theme));
    }
    if (lift > 0) {
        draw_title(theme, canvas, lift);
    }
    if (touches(canvas, frame.column)) {
        draw_column(now_playing, canvas, frame.column);
    }
    draw_badge(now_playing, canvas, frame.art);
    draw_transport(now_playing, canvas, frame);
}

static void attach(NowPlayingScreen *now_playing)
{
    now_playing->screen.enter = enter;
    now_playing->screen.handle_key = handle_key;
    now_playing->screen.update = update;
    now_playing->screen.draw = draw;
    now_playing->screen.untitled_header = false;
    now_playing->screen.full_screen =
        edge_to_edge(now_playing) || (style_of(now_playing) == NOW_PLAYING_CASSETTE &&
                                      now_playing->config.cassette_draw != NULL &&
                                      !theme_is_portrait(now_playing->config.theme));
}

void now_playing_screen_attach(NowPlayingScreen *now_playing)
{
    attach(now_playing);
    now_playing->screen.handle_key = handle_app_key;
}

Screen *now_playing_screen_init(NowPlayingScreen *now_playing, NowPlayingConfig config)
{
    now_playing_screen_setup(now_playing, config);
    attach(now_playing);
    return &now_playing->screen;
}
