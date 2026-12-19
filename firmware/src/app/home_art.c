#include "home_art.h"

#include "core/audio_visual.h"
#include "core/deadline.h"
#include "core/i18n.h"
#include "core/strings.h"
#include "gfx/image.h"
#include "gfx/text.h"
#include "hal/audio.h"
#include "hal/storage.h"
#include "settings/settings.h"
#include "ui/icons.h"
#include "ui/label.h"
#include "ui/md3.h"

enum {
    CARD_INSET = 12,
    CARD_PADDING = 12,
    CARD_LINE_GAP = 2,
    BAR_GAP = 6,
    COVER_TEXT_GAP = 6,
    TIME_GAP = 5,
    TIMES_BOTTOM = 6,
    COVER_SIZE = 104,
    COVER_SIZE_LARGE_TEXT = 72,
    PORTRAIT_COVER_SIZE = 84,
    COVER_GAP = 12,
    IDLE_ICON_INSET = 26,
    TITLE_LINES = 2,
    TIME_BYTES = 8,
    MINUTES_LIMIT = 999,
    COVER_SHAPE = MD3_SHAPE_MEDIUM
};

typedef struct HomeCard {
    Rect card;
    Rect cover;
    Rect title;
    Rect artist;
    Rect album;
    Rect bar;
    Rect times;
    bool portrait;
    bool tracked;
} HomeCard;

static void read_album_name(const HomeArt *art, uint16_t id, char *out, size_t capacity)
{
    LibraryAlbum album;
    if (library_read_album(&art->store->library, id, &album)) {
        library_read_string(&art->store->library, album.title, out, capacity);
        return;
    }
    out[0] = '\0';
}

static void update_metadata(HomeArt *art)
{
    PlayerStatus status = player_status(art->player);
    art->tracked = status.has_track;
    if (art->metadata_known && art->metadata_track == status.has_track &&
        (status.has_track ? art->shown_track == status.track : art->shown_album == art->album)) {
        return;
    }
    art->metadata_known = true;
    art->metadata_track = status.has_track;
    art->shown_track = status.track;
    art->shown_album = art->album;
    art->title[0] = '\0';
    art->artist[0] = '\0';
    LibraryTrack track;
    LibraryGroup artist;
    const Library *library = &art->store->library;
    bool has_track = status.has_track && library_read_track(library, status.track, &track);
    uint16_t album_id = has_track ? track.album : art->album;
    read_album_name(art, album_id, art->album_name, sizeof art->album_name);
    if (has_track) {
        library_read_string(library, track.title, art->title, sizeof art->title);
    }
    uint16_t id = has_track ? track.artist : 0;
    LibrarySection section = has_track ? LIBRARY_ARTISTS : LIBRARY_ALBUM_ARTISTS;
    if (has_track && library_read_group(library, section, id, &artist)) {
        library_read_string(library, artist.name, art->artist, sizeof art->artist);
    }
}

static void cycle(HomeArt *art, uint32_t count, uint32_t now_ms)
{
    if (!art->cycling) {
        art->cycling = true;
        art->album = (uint16_t)(count - 1);
        art->next_change_ms = now_ms;
    }
    if (deadline_reached(now_ms, art->next_change_ms)) {
        art->album = (uint16_t)((art->album + 1) % count);
        art->next_change_ms = now_ms + HOME_ART_CYCLE_MS;
    }
}

static uint32_t album_count(const HomeArt *art)
{
    return art->store->available ? library_music_count(&art->store->library, LIBRARY_ALBUMS) : 0;
}

static bool playing_album(const HomeArt *art, uint16_t *album)
{
    PlayerStatus status = player_status(art->player);
    LibraryTrack track;
    if (!status.has_track || !library_read_track(&art->store->library, status.track, &track)) {
        return false;
    }
    *album = track.album;
    return true;
}

static uint8_t card_mode(const HomeArt *art)
{
    return art->settings != NULL ? art->settings->home_card_mode : HOME_CARD_SONG;
}

static void update_ring(HomeArt *art, uint32_t now_ms)
{
    art->ring_ms = now_ms;
    AudioVisualBuffer buf = hal_audio_visual_buffer();
    bool live = buf.words != NULL && buf.count >= HOME_RING_BARS &&
                player_status(art->player).state == PLAYER_PLAYING;
    uint32_t step = live ? buf.count / HOME_RING_BARS : 1u;
    uint32_t phase = now_ms >> 7;
    uint32_t pos = live ? buf.first % buf.frames : 0u;
    for (uint32_t i = 0; i < HOME_RING_BARS; i++) {
        uint32_t target = 18u + (((phase + i) & 7u) * 3u);
        if (live) {
            uint32_t sum = 0;
            uint32_t limit = step < 8u ? step : 8u;
            uint32_t p = pos;
            for (uint32_t s = 0; s < limit; s++) {
                int32_t m = (int16_t)(buf.words[p] & 0xFFFFu);
                sum += (uint32_t)(m < 0 ? -m : m);
                if (++p >= buf.frames) {
                    p = 0;
                }
            }
            pos += step;
            while (pos >= buf.frames) {
                pos -= buf.frames;
            }
            target = (sum >> 7) / limit;
            if (target > 255u) {
                target = 255u;
            }
        }
        uint32_t cur = art->ring_bars[i];
        art->ring_bars[i] =
            (uint8_t)(target > cur ? (cur + target) >> 1 : (cur * 3u + target) >> 2);
    }
}

void home_art_update(void *context, uint32_t now_ms)
{
    HomeArt *art = context;
    if (card_mode(art) == HOME_CARD_SPECTRUM) {
        update_ring(art, now_ms);
        return;
    }
    if (card_mode(art) == HOME_CARD_IMAGE) {
        return;
    }
    uint32_t count = album_count(art);
    art->has_album = count > 0;
    if (art->has_album) {
        uint16_t album;
        if (playing_album(art, &album)) {
            art->cycling = false;
            art->album = album;
        } else {
            cycle(art, count, now_ms);
        }
    }
    update_metadata(art);
}

static Rect inset_area(Rect area, int amount)
{
    return (Rect){area.x + amount, area.y + amount, area.width - 2 * amount,
                  area.height - 2 * amount};
}

static void layout_progress(HomeCard *card, const Theme *theme)
{
    int line = font_line_height(theme->fonts.small);
    int bottom = card->card.y + card->card.height - TIMES_BOTTOM;
    card->times = (Rect){card->card.x + CARD_PADDING, bottom - line,
                         card->card.width - 2 * CARD_PADDING, line};
    card->bar = (Rect){card->times.x, card->times.y - TIME_GAP - MD3_BAR_HEIGHT,
                       card->times.width, MD3_BAR_HEIGHT};
}

static void layout_landscape(HomeCard *card, const Theme *theme)
{
    int size = card->card.height - 2 * CARD_PADDING;
    int widest =
        theme->metrics.text_size == TEXT_SIZE_LARGE ? COVER_SIZE_LARGE_TEXT : COVER_SIZE;
    size = size > widest ? widest : size;
    card->cover = (Rect){card->card.x + CARD_PADDING, card->card.y + CARD_PADDING, size, size};
    int left = card->cover.x + size + COVER_GAP;
    card->title = (Rect){left, card->card.y + CARD_PADDING,
                         card->card.x + card->card.width - CARD_PADDING - left, 0};
}

static void layout_portrait(HomeCard *card, const Theme *theme)
{
    int size = card->card.width - 2 * CARD_PADDING;
    size = size > PORTRAIT_COVER_SIZE ? PORTRAIT_COVER_SIZE : size;
    (void)theme;
    card->cover = (Rect){card->card.x + (card->card.width - size) / 2,
                         card->card.y + CARD_PADDING, size, size};
    card->title = (Rect){card->card.x + CARD_PADDING, card->cover.y + size + COVER_TEXT_GAP,
                         card->card.width - 2 * CARD_PADDING, 0};
}

static const char *caption_title(const HomeArt *art)
{
    return art->tracked ? art->title : i18n_text(STR_NOTHING_PLAYING);
}

static int caption_lines(const HomeCard *card, const HomeArt *art)
{
    const Theme *theme = art->theme;
    int line_title = font_line_height(theme->fonts.title);
    int room = card->bar.y - BAR_GAP - card->title.y;
    int wanted = label_wrap_count(theme->fonts.title, caption_title(art), card->title.width);
    int room_lines = room / line_title;
    int lines = wanted > room_lines ? room_lines : wanted;
    lines = lines > TITLE_LINES ? TITLE_LINES : lines;
    return lines < 1 ? 1 : lines;
}

static void place_caption(HomeCard *card, const HomeArt *art)
{
    const Theme *theme = art->theme;
    int line_body = font_line_height(theme->fonts.body);
    int line_small = font_line_height(theme->fonts.small);
    int bottom = card->bar.y - BAR_GAP;
    card->title.height = caption_lines(card, art) * font_line_height(theme->fonts.title);
    int top = card->title.y + card->title.height + CARD_LINE_GAP;
    card->artist = (Rect){card->title.x, top, card->title.width, line_body};
    top += line_body + CARD_LINE_GAP;
    card->album = (Rect){card->title.x, top, card->title.width, line_small};
    card->artist.height = card->artist.y + line_body > bottom ? 0 : line_body;
    card->album.height = top + line_small > bottom ? 0 : line_small;
}

static void centre_idle_content(HomeCard *card)
{
    int floor = card->card.y + card->card.height - CARD_PADDING;
    int content = card->cover.y + card->cover.height;
    if (card->title.height > 0) {
        content = card->title.y + card->title.height;
    }
    int slack = floor - content - CARD_PADDING;
    if (slack <= 0) {
        return;
    }
    int shift = slack / 2;
    card->cover.y += shift;
    card->title.y += shift;
    card->artist.y += shift;
    card->album.y += shift;
}

static void layout_card(const HomeArt *art, Rect area, HomeCard *card)
{
    *card = (HomeCard){.portrait = theme_is_portrait(art->theme),
                       .tracked = art->tracked,
                       .card = inset_area(area, CARD_INSET)};
    layout_progress(card, art->theme);
    if (card->portrait) {
        layout_portrait(card, art->theme);
    } else {
        layout_landscape(card, art->theme);
    }
    place_caption(card, art);
    if (!card->tracked && card->portrait) {
        centre_idle_content(card);
    }
}

static void paint_scaled(Canvas *canvas, const Image *image, Rect area)
{
    Rect visible = rect_intersection(canvas->clip, area);
    for (int y = visible.y; y < visible.y + visible.height; y++) {
        Color *line =
            canvas->pixels + (y - canvas->bounds.y) * canvas->bounds.width - canvas->bounds.x;
        int source_y = (y - area.y) * image->height / area.height;
        for (int x = visible.x; x < visible.x + visible.width; x++) {
            line[x] =
                image->pixels[source_y * image->width + (x - area.x) * image->width / area.width];
        }
    }
}

static bool load_photo(HomeArt *art)
{
    if (art->covers == NULL || (art->cover_tried && art->cover_album == art->album)) {
        return false;
    }
    art->cover_tried = true;
    art->cover_album = art->album;
    return cover_cache_load_full(art->covers, art->album);
}

static bool paint_photo(HomeArt *art, Canvas *canvas, Rect area)
{
    if (art->covers == NULL) {
        return false;
    }
    Image image;
    if (cover_cache_full(art->covers, art->album, &image) != COVER_LOADED) {
        load_photo(art);
        if (cover_cache_full(art->covers, art->album, &image) != COVER_LOADED) {
            return false;
        }
    }
    paint_scaled(canvas, &image, area);
    md3_round_clear(canvas, area, COVER_SHAPE, md3_surface(art->theme, MD3_LEVEL_SURFACE_HIGH));
    return true;
}

static void paint_cover(HomeArt *art, Canvas *canvas, Rect area, bool tracked)
{
    const Theme *theme = art->theme;
    if (tracked && paint_photo(art, canvas, area)) {
        return;
    }
    md3_fill(canvas, theme, area, COVER_SHAPE, MD3_LEVEL_SURFACE_HIGHEST);
    IconInk ink = tracked ? (IconInk){theme->colors.text_secondary, theme->colors.accent}
                          : (IconInk){theme->colors.text_tertiary, theme->colors.text_tertiary};
    icon_draw(canvas, ICON_MUSIC, inset_area(area, IDLE_ICON_INSET), ink);
}

static void time_text(char *text, uint32_t millis)
{
    uint32_t seconds = millis / 1000u;
    uint32_t minutes = seconds / 60u;
    uint32_t rest = seconds % 60u;
    int at = 0;
    if (minutes > MINUTES_LIMIT) {
        minutes = MINUTES_LIMIT;
    }
    if (minutes >= 100u) {
        text[at++] = (char)('0' + minutes / 100u);
    }
    if (minutes >= 10u) {
        text[at++] = (char)('0' + (minutes / 10u) % 10u);
    }
    text[at++] = (char)('0' + minutes % 10u);
    text[at++] = ':';
    text[at++] = (char)('0' + rest / 10u);
    text[at++] = (char)('0' + rest % 10u);
    text[at] = '\0';
}

static void paint_progress(const HomeArt *art, Canvas *canvas, const HomeCard *card)
{
    const Theme *theme = art->theme;
    PlayerStatus status = player_status(art->player);
    TextStyle style = {theme->fonts.small, theme->colors.text_secondary, false};
    char text[TIME_BYTES];
    md3_progress_bar(canvas, theme, card->bar,
                     md3_fraction(status.position_ms, status.duration_ms));
    time_text(text, status.position_ms);
    label_draw(canvas, style, (Label){card->times, text});
    time_text(text, status.duration_ms);
    int width = text_width(theme->fonts.small, text);
    Rect right = {card->times.x + card->times.width - width, card->times.y, width,
                  card->times.height};
    label_draw(canvas, style, (Label){right, text});
}

static void draw_line(Canvas *canvas, TextStyle style, Rect area, const char *text, bool centered)
{
    if (area.height <= 0 || text == NULL) {
        return;
    }
    if (centered) {
        label_draw_wrapped(canvas, style, (Label){area, text});
        return;
    }
    label_draw_paragraph(canvas, style, (Label){area, text});
}

static void paint_caption(const HomeArt *art, Canvas *canvas, const HomeCard *card)
{
    const Theme *theme = art->theme;
    const char *title = caption_title(art);
    const char *artist = card->tracked ? art->artist : NULL;
    const char *album = card->tracked ? art->album_name : NULL;
    draw_line(canvas, (TextStyle){theme->fonts.title, theme->colors.text, false}, card->title,
              title, card->portrait);
    draw_line(canvas, (TextStyle){theme->fonts.body, theme->colors.accent, false}, card->artist,
              artist, card->portrait);
    draw_line(canvas, (TextStyle){theme->fonts.small, theme->colors.text_secondary, false},
              card->album, album, card->portrait);
}

static void load_custom_pic(HomeArt *art)
{
    if (art->pic_loaded || art->pic_tried || art->covers == NULL) {
        return;
    }
    art->pic_tried = true;
    HalFile file;
    uint32_t magic = 0;
    uint32_t bytes = COVER_FULL_PIXELS * (uint32_t)sizeof(Color);
    if (!hal_file_open(&file, HOME_PIC_PATH)) {
        return;
    }
    bool ok = file.size >= 4u + bytes && hal_file_read(file, 0, &magic, 4) &&
              magic == 0x43495048u && hal_file_read(file, 4, art->covers->full, bytes);
    hal_file_close(&file);
    if (ok) {
        art->covers->full_state = COVER_EMPTY;
        art->pic_loaded = true;
    }
}

static void draw_custom_pic(HomeArt *art, Canvas *canvas, Rect card)
{
    const Theme *theme = art->theme;
    load_custom_pic(art);
    if (art->pic_loaded && art->covers != NULL) {
        Image image = {art->covers->full, COVER_FULL_SIZE, COVER_FULL_SIZE};
        paint_scaled(canvas, &image, card);
        md3_round_clear(canvas, card, MD3_SHAPE_LARGE, theme->colors.background);
        return;
    }
    md3_fill(canvas, theme, card, MD3_SHAPE_LARGE, MD3_LEVEL_SURFACE_HIGH);
    Rect icon = {card.x + (card.width - 36) / 2, card.y + (card.height - 36) / 2, 36, 36};
    icon_draw(canvas, ICON_COVER_FLOW, icon,
              (IconInk){md3_primary(theme), md3_on_surface_variant(theme)});
}

static void draw_ring_spectrum(const HomeArt *art, Canvas *canvas, Rect card)
{
    static const int8_t COS24[HOME_RING_BARS] = {
        127, 123, 110, 90,  64,  33,  0,   -33, -64, -90, -110, -123,
        -127, -123, -110, -90, -64, -33, 0,   33,  64,  90,  110,  123};
    const Theme *theme = art->theme;
    md3_fill(canvas, theme, card, MD3_SHAPE_LARGE, MD3_LEVEL_SURFACE_HIGH);
    int cx = card.x + card.width / 2;
    int cy = card.y + card.height / 2;
    int outer = (card.width < card.height ? card.width : card.height) / 2 - 12;
    int inner = outer * 46 / 100;
    int span = outer - inner;
    Color primary = md3_primary(theme);
    Color alt = theme->colors.accent_alt;
    for (int i = 0; i < HOME_RING_BARS; i++) {
        int dx = COS24[i];
        int dy = COS24[i < 6 ? i + 18 : i - 6];
        int len = 4 + ((int)art->ring_bars[i] * span >> 8);
        Color color = color_between(primary, alt, art->ring_bars[i], 255);
        for (int r = inner; r <= inner + len; r += 2) {
            canvas_fill_rect(canvas, (Rect){cx + (dx * r >> 7) - 1, cy + (dy * r >> 7) - 1, 3, 3},
                             color);
        }
    }
    int hub = inner * 2 - 6;
    if (hub > 12) {
        md3_fill(canvas, theme, (Rect){cx - hub / 2, cy - hub / 2, hub, hub}, MD3_SHAPE_FULL,
                 MD3_LEVEL_SURFACE_CONTAINER);
        int isize = hub / 2;
        icon_draw(canvas, ICON_MUSIC, (Rect){cx - isize / 2, cy - isize / 2, isize, isize},
                  (IconInk){primary, primary});
    }
}

void home_art_draw(void *context, Canvas *canvas, Rect area)
{
    HomeArt *art = context;
    uint8_t mode = card_mode(art);
    Rect card_area = inset_area(area, CARD_INSET);
    if (mode == HOME_CARD_IMAGE) {
        draw_custom_pic(art, canvas, card_area);
        return;
    }
    if (mode == HOME_CARD_SPECTRUM) {
        draw_ring_spectrum(art, canvas, card_area);
        return;
    }
    HomeCard card;
    layout_card(art, area, &card);
    md3_fill(canvas, art->theme, card.card, MD3_SHAPE_LARGE, MD3_LEVEL_SURFACE_HIGH);
    paint_cover(art, canvas, card.cover, card.tracked);
    if (card.tracked) {
        paint_progress(art, canvas, &card);
    }
    paint_caption(art, canvas, &card);
}
