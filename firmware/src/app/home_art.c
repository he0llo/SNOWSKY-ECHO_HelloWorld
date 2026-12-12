#include "home_art.h"

#include "core/deadline.h"
#include "core/i18n.h"
#include "core/strings.h"
#include "gfx/image.h"
#include "gfx/text.h"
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

void home_art_update(void *context, uint32_t now_ms)
{
    HomeArt *art = context;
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

void home_art_draw(void *context, Canvas *canvas, Rect area)
{
    HomeArt *art = context;
    HomeCard card;
    layout_card(art, area, &card);
    md3_fill(canvas, art->theme, card.card, MD3_SHAPE_LARGE, MD3_LEVEL_SURFACE_HIGH);
    paint_cover(art, canvas, card.cover, card.tracked);
    if (card.tracked) {
        paint_progress(art, canvas, &card);
    }
    paint_caption(art, canvas, &card);
}
