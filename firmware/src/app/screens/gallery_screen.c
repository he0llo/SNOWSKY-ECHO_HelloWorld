#include "screens/gallery_screen.h"

#include <stddef.h>

#include "core/bytes.h"
#include "core/i18n.h"
#include "core/string_builder.h"
#include "gfx/text.h"
#include "hal/audio.h"
#include "hal/clock.h"
#include "hal/storage.h"
#include "hal/system.h"
#include "image/cover_image.h"
#include "image/inflate.h"
#include "store_file.h"
#include "ui/header.h"
#include "ui/icons.h"
#include "ui/label.h"
#include "ui/md3.h"
#include "ui/message_screen.h"
#include "ui/navigation.h"

enum {
    GALLERY_MAX_ENTRIES = 96,
    GALLERY_NAME_CAPACITY = 64,
    BMP_HEADER_MIN = 54,
    BMP_ROW_BUFFER = COVER_HALF_PIXELS * (int)sizeof(Color)
};

typedef struct GalleryEntry {
    bool is_dir;
    char name[GALLERY_NAME_CAPACITY];
} GalleryEntry;

typedef struct GalleryWork {
    bool valid;
    uint16_t count;
    char loaded_dir[GALLERY_PATH_CAPACITY];
    GalleryEntry entries[GALLERY_MAX_ENTRIES];
} GalleryWork;

static GalleryWork gallery_work;

static bool ascii_eq(char a, char b)
{
    if (a >= 'A' && a <= 'Z') {
        a = (char)(a + ('a' - 'A'));
    }
    if (b >= 'A' && b <= 'Z') {
        b = (char)(b + ('a' - 'A'));
    }
    return a == b;
}

static size_t text_len(const char *s)
{
    size_t n = 0;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static bool has_suffix(const char *name, const char *suffix)
{
    size_t nl = text_len(name);
    size_t sl = text_len(suffix);
    if (nl < sl) {
        return false;
    }
    for (size_t i = 0; i < sl; i++) {
        if (!ascii_eq(name[nl - sl + i], suffix[i])) {
            return false;
        }
    }
    return true;
}

static bool is_image_name(const char *name)
{
    return has_suffix(name, ".jpg") || has_suffix(name, ".jpeg") || has_suffix(name, ".png") ||
           has_suffix(name, ".bmp");
}

static bool same_text(const char *a, const char *b)
{
    size_t i = 0;
    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return a[i] == b[i];
}

static void copy_text(char *dst, size_t cap, const char *src)
{
    StringBuilder b = string_builder_make(dst, cap);
    string_builder_append(&b, src);
}

static int compare_entry(const GalleryEntry *a, const GalleryEntry *b)
{
    if (a->is_dir != b->is_dir) {
        return a->is_dir ? -1 : 1;
    }
    for (size_t i = 0; i < GALLERY_NAME_CAPACITY; i++) {
        char ca = a->name[i];
        char cb = b->name[i];
        if (ca >= 'A' && ca <= 'Z') {
            ca = (char)(ca + ('a' - 'A'));
        }
        if (cb >= 'A' && cb <= 'Z') {
            cb = (char)(cb + ('a' - 'A'));
        }
        if (ca != cb) {
            return ca < cb ? -1 : 1;
        }
        if (ca == '\0') {
            return 0;
        }
    }
    return 0;
}

static void sort_entries(void)
{
    for (uint16_t i = 1; i < gallery_work.count; i++) {
        GalleryEntry key = gallery_work.entries[i];
        uint16_t j = i;
        while (j > 0 && compare_entry(&key, &gallery_work.entries[j - 1]) < 0) {
            gallery_work.entries[j] = gallery_work.entries[j - 1];
            j--;
        }
        gallery_work.entries[j] = key;
    }
}

static int model_count(const void *context)
{
    (void)context;
    return (int)gallery_work.count;
}

static const char *model_label(const void *context, int index)
{
    (void)context;
    return gallery_work.entries[index].name;
}

static bool model_opens(const void *context, int index)
{
    (void)context;
    return gallery_work.entries[index].is_dir;
}

static IconId model_icon(const void *context, int index)
{
    (void)context;
    return gallery_work.entries[index].is_dir ? ICON_FOLDER : ICON_COVER_FLOW;
}

static const ListModel GALLERY_MODEL = {
    .count = model_count,
    .label = model_label,
    .opens = model_opens,
    .icon = model_icon,
    .wraps = true,
};

static void scan_dir(GalleryScreen *gallery, uint32_t now_ms)
{
    gallery_work.valid = true;
    gallery_work.count = 0;
    copy_text(gallery_work.loaded_dir, sizeof gallery_work.loaded_dir, gallery->dir_path);
    HalDir dir;
    if (hal_dir_open(&dir, gallery->dir_path)) {
        HalDirEntry entry;
        while (gallery_work.count < GALLERY_MAX_ENTRIES && hal_dir_next(&dir, &entry)) {
            if (entry.hidden || entry.name[0] == '.') {
                continue;
            }
            if (!entry.directory && !is_image_name(entry.name)) {
                continue;
            }
            GalleryEntry *dst = &gallery_work.entries[gallery_work.count++];
            dst->is_dir = entry.directory;
            copy_text(dst->name, sizeof dst->name, entry.name);
        }
        hal_dir_close(&dir);
        sort_entries();
    }
    gallery->count = gallery_work.count;
    list_view_init(&gallery->list, &GALLERY_MODEL, gallery->config.theme, now_ms);
}

static void ensure_dir(GalleryScreen *gallery, uint32_t now_ms)
{
    if (!gallery_work.valid || !same_text(gallery_work.loaded_dir, gallery->dir_path)) {
        scan_dir(gallery, now_ms);
    }
}

static void build_child_path(const char *dir, const char *name, char *out, size_t cap)
{
    StringBuilder b = string_builder_make(out, cap);
    string_builder_append(&b, dir);
    size_t len = text_len(dir);
    if (len == 0 || dir[len - 1] != '/') {
        string_builder_append_char(&b, '/');
    }
    string_builder_append(&b, name);
}

static bool pop_parent_dir(char *path)
{
    size_t len = text_len(path);
    if (len <= 1) {
        return false;
    }
    while (len > 1 && path[len - 1] == '/') {
        len--;
    }
    while (len > 1 && path[len - 1] != '/') {
        len--;
    }
    if (len > 1) {
        len--;
    }
    path[len] = '\0';
    return true;
}

static bool decode_bmp(HalFile file, Color *out, uint8_t *row_buf)
{
    uint8_t hdr[BMP_HEADER_MIN];
    if (file.size < BMP_HEADER_MIN || !hal_file_read(file, 0, hdr, sizeof hdr)) {
        return false;
    }
    if (hdr[0] != 'B' || hdr[1] != 'M') {
        return false;
    }
    uint32_t data_off = bytes_le32(hdr + 10);
    int32_t w = (int32_t)bytes_le32(hdr + 18);
    int32_t h_raw = (int32_t)bytes_le32(hdr + 22);
    uint16_t bpp = (uint16_t)bytes_le16(hdr + 28);
    uint32_t comp = bytes_le32(hdr + 30);
    if (comp != 0 || w <= 0 || h_raw == 0 || (bpp != 24 && bpp != 32)) {
        return false;
    }
    bool top_down = h_raw < 0;
    uint32_t h = (uint32_t)(top_down ? -h_raw : h_raw);
    uint32_t stride = (((uint32_t)w * (uint32_t)(bpp / 8) + 3u) & ~3u);
    if (stride > BMP_ROW_BUFFER || data_off + stride * h > file.size) {
        return false;
    }
    uint32_t bpp_bytes = (uint32_t)(bpp / 8);
    uint32_t last_src = UINT32_MAX;
    for (uint32_t dy = 0; dy < COVER_FULL_SIZE; dy++) {
        hal_system_keep_alive();
        uint32_t sy = dy * h / COVER_FULL_SIZE;
        uint32_t file_row = top_down ? sy : (h - 1u - sy);
        if (file_row != last_src) {
            if (!hal_file_read(file, data_off + file_row * stride, row_buf, stride)) {
                return false;
            }
            last_src = file_row;
        }
        Color *dst = out + dy * COVER_FULL_SIZE;
        for (uint32_t dx = 0; dx < COVER_FULL_SIZE; dx++) {
            uint32_t sx = dx * (uint32_t)w / COVER_FULL_SIZE;
            const uint8_t *px = row_buf + sx * bpp_bytes;
            dst[dx] = COLOR_RGB(px[2], px[1], px[0]);
        }
    }
    return true;
}

static bool gallery_read_file(void *context, uint32_t offset, void *bytes, uint32_t length)
{
    hal_system_keep_alive();
    return store_file_read_open(context, offset, bytes, length);
}

typedef struct PngFast {
    ImageReader *reader;
    uint32_t idat_left;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t color;
    uint32_t channels;
    uint32_t pixel_bytes;
    uint32_t row_bytes;
    uint32_t start_x;
    uint32_t start_y;
    uint32_t span;
    uint32_t row;
    uint32_t next_dy;
    uint32_t filled;
    uint32_t palette_size;
    uint8_t palette[256][3];
    uint8_t *cur;
    uint8_t *prev;
    Color *out;
    bool done;
    bool corrupt;
    Inflate inflate;
} PngFast;

static uint8_t png_paeth(uint8_t a, uint8_t b, uint8_t c)
{
    int32_t p = (int32_t)a + b - c;
    int32_t pa = p > a ? p - a : a - p;
    int32_t pb = p > b ? p - b : b - p;
    int32_t pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) {
        return a;
    }
    return pb <= pc ? b : c;
}

static bool png_fast_next_byte(void *context, uint8_t *byte)
{
    PngFast *png = context;
    while (png->idat_left == 0) {
        if (!image_reader_skip(png->reader, 4)) {
            return false;
        }
        uint32_t len = image_reader_be32(png->reader);
        uint32_t type = image_reader_be32(png->reader);
        if (png->reader->failed || type != 0x49444154u || len > 0x7FFFFFFFu) {
            return false;
        }
        png->idat_left = len;
    }
    png->idat_left--;
    *byte = image_reader_byte(png->reader);
    return !png->reader->failed;
}

static uint32_t png_sample(const PngFast *png, const uint8_t *row, uint32_t idx)
{
    if (png->depth == 8) {
        return row[idx];
    }
    if (png->depth == 16) {
        return row[idx * 2];
    }
    uint32_t bit = idx * png->depth;
    uint32_t mask = (1u << png->depth) - 1u;
    return ((uint32_t)row[bit >> 3] >> (8u - png->depth - (bit & 7u))) & mask;
}

static void png_fast_emit(PngFast *png)
{
    const uint8_t *row = png->cur + 1;
    while (png->next_dy < COVER_FULL_SIZE) {
        uint32_t target_y = png->start_y + png->next_dy * png->span / COVER_FULL_SIZE;
        if (target_y > png->row) {
            break;
        }
        Color *dst = png->out + png->next_dy * COVER_FULL_SIZE;
        for (uint32_t dx = 0; dx < COVER_FULL_SIZE; dx++) {
            uint32_t sx = png->start_x + dx * png->span / COVER_FULL_SIZE;
            uint32_t first = sx * png->channels;
            uint32_t r = 0;
            uint32_t g = 0;
            uint32_t b = 0;
            if (png->color == 0 || png->color == 4) {
                uint32_t s = png_sample(png, row, first);
                r = png->depth >= 8 ? s : s * 255u / ((1u << png->depth) - 1u);
                g = r;
                b = r;
            } else if (png->color == 3) {
                uint32_t entry = png_sample(png, row, first);
                if (entry < png->palette_size) {
                    r = png->palette[entry][0];
                    g = png->palette[entry][1];
                    b = png->palette[entry][2];
                }
            } else {
                r = png_sample(png, row, first);
                g = png_sample(png, row, first + 1);
                b = png_sample(png, row, first + 2);
            }
            dst[dx] = COLOR_RGB((uint8_t)r, (uint8_t)g, (uint8_t)b);
        }
        png->next_dy++;
    }
}

static bool png_fast_finish_row(PngFast *png, const uint8_t *src_row)
{
    hal_system_keep_alive();
    uint8_t filter = src_row[0];
    const uint8_t *src = src_row + 1;
    uint8_t *dst = png->cur + 1;
    const uint8_t *up = png->prev + 1;
    uint32_t step = png->pixel_bytes;
    uint32_t n = png->row_bytes;
    if (filter == 0) {
        if (src != dst) {
            for (uint32_t i = 0; i < n; i++) {
                dst[i] = src[i];
            }
        }
    } else if (filter == 1) {
        for (uint32_t i = 0; i < n; i++) {
            dst[i] = (uint8_t)(src[i] + (i >= step ? dst[i - step] : 0));
        }
    } else if (filter == 2) {
        for (uint32_t i = 0; i < n; i++) {
            dst[i] = (uint8_t)(src[i] + up[i]);
        }
    } else if (filter == 3) {
        for (uint32_t i = 0; i < n; i++) {
            uint32_t l = i >= step ? dst[i - step] : 0;
            dst[i] = (uint8_t)(src[i] + ((l + up[i]) >> 1));
        }
    } else if (filter == 4) {
        for (uint32_t i = 0; i < n; i++) {
            uint8_t l = i >= step ? dst[i - step] : 0;
            uint8_t ul = i >= step ? up[i - step] : 0;
            dst[i] = (uint8_t)(src[i] + png_paeth(l, up[i], ul));
        }
    } else {
        png->corrupt = true;
        return false;
    }
    png_fast_emit(png);
    uint8_t *tmp = png->prev;
    png->prev = png->cur;
    png->cur = tmp;
    png->filled = 0;
    png->row++;
    if (png->next_dy >= COVER_FULL_SIZE || png->row >= png->height) {
        png->done = true;
        return false;
    }
    return true;
}

static bool png_fast_write(void *context, const uint8_t *bytes, uint32_t length)
{
    PngFast *png = context;
    uint32_t whole = png->row_bytes + 1;
    uint32_t idx = 0;
    while (idx < length) {
        if (png->done) {
            return false;
        }
        if (png->filled == 0 && length - idx >= whole) {
            if (!png_fast_finish_row(png, bytes + idx)) {
                return false;
            }
            idx += whole;
            continue;
        }
        uint32_t want = whole - png->filled;
        uint32_t take = length - idx < want ? length - idx : want;
        for (uint32_t i = 0; i < take; i++) {
            png->cur[png->filled + i] = bytes[idx + i];
        }
        png->filled += take;
        idx += take;
        if (png->filled == whole && !png_fast_finish_row(png, png->cur)) {
            return false;
        }
    }
    return true;
}

static bool decode_png_fast(ImageSource source, void *scratch, uint32_t scratch_size, Color *out,
                            bool *interlaced)
{
    *interlaced = false;
    ImageArena arena = image_arena_make(scratch, scratch_size);
    ImageReader reader;
    PngFast *png = image_arena_take(&arena, sizeof *png);
    if (png == NULL || !image_reader_init(&reader, source, &arena)) {
        return false;
    }
    (void)image_reader_grow(&reader, &arena, IMAGE_READER_LARGE_BUFFER);
    uint8_t sig[8];
    if (!image_reader_read(&reader, sig, sizeof sig) || sig[0] != 0x89 || sig[1] != 'P' ||
        sig[2] != 'N' || sig[3] != 'G') {
        return false;
    }
    uint32_t ihdr_len = image_reader_be32(&reader);
    uint32_t ihdr_type = image_reader_be32(&reader);
    *png = (PngFast){.reader = &reader, .out = out};
    png->width = image_reader_be32(&reader);
    png->height = image_reader_be32(&reader);
    png->depth = image_reader_byte(&reader);
    png->color = image_reader_byte(&reader);
    uint32_t methods = image_reader_be16(&reader);
    uint32_t interlace = image_reader_byte(&reader);
    image_reader_skip(&reader, 4);
    if (reader.failed || ihdr_len != 13 || ihdr_type != 0x49484452u || methods != 0 ||
        png->width == 0 || png->height == 0 || png->width > 16384 || png->height > 16384) {
        return false;
    }
    if (interlace != 0) {
        *interlaced = true;
        return false;
    }
    png->channels = png->color == 2   ? 3u
                    : png->color == 6 ? 4u
                    : png->color == 4 ? 2u
                                      : 1u;
    uint32_t bits = png->channels * png->depth;
    if (png->depth != 1 && png->depth != 2 && png->depth != 4 && png->depth != 8 &&
        png->depth != 16) {
        return false;
    }
    png->pixel_bytes = bits < 8 ? 1u : bits / 8u;
    uint64_t rbits = (uint64_t)png->width * bits;
    uint64_t rbytes = (rbits + 7u) / 8u;
    if (rbytes > 65536u) {
        return false;
    }
    png->row_bytes = (uint32_t)rbytes;
    png->span = png->width < png->height ? png->width : png->height;
    png->start_x = (png->width - png->span) / 2u;
    png->start_y = (png->height - png->span) / 2u;
    for (;;) {
        uint32_t len = image_reader_be32(&reader);
        uint32_t type = image_reader_be32(&reader);
        if (reader.failed || type == 0x49454E44u || len > 0x7FFFFFFFu) {
            return false;
        }
        if (type == 0x49444154u) {
            png->idat_left = len;
            break;
        }
        if (type == 0x504C5445u && len % 3 == 0 && len / 3 <= 256) {
            png->palette_size = len / 3;
            for (uint32_t i = 0; i < png->palette_size; i++) {
                (void)image_reader_read(&reader, png->palette[i], 3);
            }
            if (!image_reader_skip(&reader, 4)) {
                return false;
            }
        } else if (!image_reader_skip(&reader, len + 4)) {
            return false;
        }
    }
    png->cur = image_arena_take(&arena, png->row_bytes + 1);
    png->prev = image_arena_take(&arena, png->row_bytes + 1);
    if (png->cur == NULL || png->prev == NULL) {
        return false;
    }
    for (uint32_t i = 0; i < png->row_bytes + 1; i++) {
        png->prev[i] = 0;
    }
    uint8_t cmf = 0;
    uint8_t flg = 0;
    if (!png_fast_next_byte(png, &cmf) || !png_fast_next_byte(png, &flg) || (cmf & 0x0F) != 8 ||
        (cmf >> 4) > 7 || (((uint32_t)cmf << 8) | flg) % 31 != 0 || (flg & 0x20) != 0) {
        return false;
    }
    InflateInput in = {png_fast_next_byte, png};
    InflateOutput out_sink = {png_fast_write, png};
    if (!inflate_init(&png->inflate, in, out_sink, &arena)) {
        return false;
    }
    InflateResult res = inflate_run(&png->inflate);
    return res != INFLATE_ERROR && !png->corrupt && png->done;
}

static bool decode_jpeg_png(GalleryScreen *gallery, HalFile file)
{
    Player *player = gallery->config.player;
    bool was_playing = player != NULL && player->state == PLAYER_PLAYING;
    if (was_playing) {
        player_toggle_pause(player);
    }
    if (player != NULL) {
        player_release_output(player);
    }
    hal_audio_release();
    uint32_t prev_mhz = hal_system_clock_mhz();
    hal_system_set_clock_mhz(200);
    hal_system_keep_alive();
    uint32_t scratch_size = 0;
    void *scratch = hal_system_borrow_scratch(&scratch_size);
    bool ok = false;
    if (scratch != NULL && scratch_size > 0) {
        ImageSource source = {.read = gallery_read_file,
                              .context = &file,
                              .offset = 0,
                              .length = file.size};
        uint8_t head[2] = {0, 0};
        bool is_png = hal_file_read(file, 0, head, sizeof head) && head[0] == 0x89 &&
                      head[1] == 'P';
        bool interlaced = false;
        if (is_png) {
            ok = decode_png_fast(source, scratch, scratch_size, gallery->config.covers->full,
                                 &interlaced);
        }
        if (!is_png || interlaced) {
            CoverImageResult res = cover_image_decode(
                source, scratch, scratch_size, gallery->config.covers->full,
                gallery->config.covers->halves[0].pixels);
            ok = res == COVER_IMAGE_OK;
        }
        hal_system_return_scratch();
    }
    hal_system_keep_alive();
    if (prev_mhz > 0 && prev_mhz != hal_system_clock_mhz()) {
        hal_system_set_clock_mhz(prev_mhz);
    }
    if (was_playing) {
        player_toggle_pause(player);
    }
    return ok;
}

static bool load_image_at(GalleryScreen *gallery, uint16_t index)
{
    if (index >= gallery_work.count || gallery_work.entries[index].is_dir) {
        return false;
    }
    char path[GALLERY_PATH_CAPACITY];
    build_child_path(gallery->dir_path, gallery_work.entries[index].name, path, sizeof path);
    HalFile file;
    if (!hal_file_open(&file, path)) {
        return false;
    }
    gallery->config.covers->full_state = COVER_EMPTY;
    gallery->config.covers->halves[0].state = COVER_EMPTY;
    if (gallery->config.home_art != NULL) {
        gallery->config.home_art->pic_loaded = false;
    }
    uint8_t *row_buf = (uint8_t *)gallery->config.covers->halves[0].pixels;
    bool ok = has_suffix(path, ".bmp") ? decode_bmp(file, gallery->config.covers->full, row_buf)
                                       : decode_jpeg_png(gallery, file);
    hal_file_close(&file);
    gallery->loaded = ok;
    gallery->current = index;
    return ok;
}

static bool save_home_picture(GalleryScreen *gallery)
{
    if (!gallery->loaded) {
        return false;
    }
    static const uint8_t MAGIC[HOME_PIC_HEADER_BYTES] = {'H', 'P', 'I', 'C'};
    HalReserveResult res = hal_file_reserve(HOME_PIC_PATH, HOME_PIC_RESERVE_BYTES);
    if (res != HAL_RESERVE_EXISTS && res != HAL_RESERVE_CREATED) {
        return false;
    }
    uint32_t pixels_bytes = COVER_FULL_PIXELS * (uint32_t)sizeof(Color);
    bool ok = hal_file_write_at(HOME_PIC_PATH, 0, MAGIC, sizeof MAGIC) &&
              hal_file_write_at(HOME_PIC_PATH, HOME_PIC_HEADER_BYTES,
                                gallery->config.covers->full, pixels_bytes);
    if (ok && gallery->config.settings != NULL) {
        gallery->config.settings->settings.home_card_mode = HOME_CARD_IMAGE;
        (void)settings_store_save(gallery->config.settings);
    }
    if (ok && gallery->config.home_art != NULL) {
        gallery->config.home_art->pic_loaded = false;
        gallery->config.home_art->pic_tried = false;
    }
    return ok;
}

static void step_image(GalleryScreen *gallery, int delta)
{
    if (gallery_work.count == 0) {
        return;
    }
    int idx = (int)gallery->current;
    for (uint16_t tried = 0; tried < gallery_work.count; tried++) {
        idx = (idx + delta + (int)gallery_work.count) % (int)gallery_work.count;
        if (!gallery_work.entries[idx].is_dir) {
            (void)load_image_at(gallery, (uint16_t)idx);
            return;
        }
    }
}

static ScreenAction handle_viewing_key(GalleryScreen *gallery, KeyEvent event, uint32_t now_ms)
{
    if (event.gesture != KEY_GESTURE_PRESS) {
        return screen_action_none();
    }
    if (event.key == KEY_BACK) {
        gallery->viewing = false;
        gallery->screen.full_screen = false;
        return screen_action_none();
    }
    if (event.key == KEY_VOLUME_UP) {
        step_image(gallery, 1);
        return screen_action_none();
    }
    if (event.key == KEY_VOLUME_DOWN) {
        step_image(gallery, -1);
        return screen_action_none();
    }
    if (event.key == KEY_MENU || (gallery->pick_mode && event.key == KEY_PLAY)) {
        bool saved = save_home_picture(gallery);
        if (gallery->config.toast != NULL) {
            toast_show(gallery->config.toast,
                       i18n_text(saved ? STR_SET_HOME_PICTURE : STR_SETTINGS_NOT_SAVED), now_ms);
        }
        if (saved && gallery->pick_mode) {
            gallery->viewing = false;
            gallery->screen.full_screen = false;
            return screen_action_pop();
        }
    }
    return screen_action_none();
}

static ScreenAction handle_list_key(GalleryScreen *gallery, KeyEvent event, uint32_t now_ms)
{
    ensure_dir(gallery, now_ms);
    Navigation nav = navigation_from_key(event);
    if (nav.intent == NAVIGATION_NEXT || nav.intent == NAVIGATION_PREVIOUS) {
        list_view_move(&gallery->list, nav.intent == NAVIGATION_NEXT ? 1 : -1, true, now_ms);
        return screen_action_none();
    }
    if (nav.intent == NAVIGATION_BACK) {
        if (pop_parent_dir(gallery->dir_path)) {
            scan_dir(gallery, now_ms);
            return screen_action_none();
        }
        return screen_action_pop();
    }
    if (nav.intent == NAVIGATION_SELECT && gallery_work.count > 0 &&
        gallery->list.selected < gallery_work.count) {
        const GalleryEntry *entry = &gallery_work.entries[gallery->list.selected];
        if (entry->is_dir) {
            char next[GALLERY_PATH_CAPACITY];
            build_child_path(gallery->dir_path, entry->name, next, sizeof next);
            copy_text(gallery->dir_path, sizeof gallery->dir_path, next);
            scan_dir(gallery, now_ms);
            return screen_action_none();
        }
        if (load_image_at(gallery, (uint16_t)gallery->list.selected)) {
            gallery->viewing = true;
            gallery->screen.full_screen = true;
        } else if (gallery->config.toast != NULL) {
            toast_show(gallery->config.toast, i18n_text(STR_NO_IMAGES), now_ms);
        }
    }
    return screen_action_none();
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    GalleryScreen *gallery = context;
    return gallery->viewing ? handle_viewing_key(gallery, event, now_ms)
                            : handle_list_key(gallery, event, now_ms);
}

static void enter(void *context, uint32_t now_ms)
{
    GalleryScreen *gallery = context;
    gallery->pick_mode = gallery->config.pick_mode != NULL && *gallery->config.pick_mode;
    gallery->screen.title = i18n_text(gallery->pick_mode ? STR_HOME_PICTURE : STR_IMAGE_VIEWER);
    if (gallery->dir_path[0] == '\0') {
        copy_text(gallery->dir_path, sizeof gallery->dir_path, "/");
        gallery_work.valid = false;
    }
    ensure_dir(gallery, now_ms);
    gallery->screen.full_screen = gallery->viewing;
}

static void draw_photo(const GalleryScreen *gallery, Canvas *canvas)
{
    const Theme *theme = gallery->config.theme;
    Rect screen = {0, 0, theme->metrics.screen_width, theme->metrics.screen_height};
    canvas_fill_rect(canvas, screen, COLOR_RGB(8, 10, 14));
    if (!gallery->loaded) {
        message_draw(canvas, theme, screen, i18n_text(STR_NO_IMAGES));
        return;
    }
    int side = screen.width < screen.height ? screen.width : screen.height;
    Rect area = {(screen.width - side) / 2, (screen.height - side) / 2, side, side};
    Rect vis = rect_intersection(canvas->clip, area);
    const Color *src = gallery->config.covers->full;
    for (int y = vis.y; y < vis.y + vis.height; y++) {
        Color *row = canvas->pixels + (y - canvas->bounds.y) * canvas->bounds.width -
                     canvas->bounds.x;
        int sy = (y - area.y) * COVER_FULL_SIZE / area.height * COVER_FULL_SIZE;
        for (int x = vis.x; x < vis.x + vis.width; x++) {
            row[x] = src[sy + (x - area.x) * COVER_FULL_SIZE / area.width];
        }
    }
    if (gallery->current < gallery_work.count) {
        const char *name = gallery_work.entries[gallery->current].name;
        int tw = text_width(theme->fonts.small, name);
        int pw = tw + 18;
        if (pw > screen.width - 16) {
            pw = screen.width - 16;
        }
        Rect pill = {(screen.width - pw) / 2, 8, pw, 22};
        md3_fill(canvas, theme, pill, MD3_SHAPE_FULL, MD3_LEVEL_SURFACE_HIGHEST);
        label_draw(canvas, (TextStyle){theme->fonts.small, md3_on_surface(theme), false},
                   (Label){{pill.x + 9, pill.y, pill.width - 18, pill.height}, name});
    }
    const char *hint = i18n_text(STR_SET_HOME_PICTURE);
    int hw = text_width(theme->fonts.small, hint);
    int hpw = hw + 34;
    if (hpw > screen.width - 16) {
        hpw = screen.width - 16;
    }
    Rect bar = {(screen.width - hpw) / 2, screen.height - 28, hpw, 22};
    md3_fill(canvas, theme, bar, MD3_SHAPE_FULL, MD3_LEVEL_SURFACE_HIGHEST);
    icon_draw(canvas, ICON_KEY_MENU, (Rect){bar.x + 8, bar.y + 4, 14, 14},
              (IconInk){md3_primary(theme), md3_primary(theme)});
    label_draw(canvas, (TextStyle){theme->fonts.small, md3_on_surface(theme), false},
               (Label){{bar.x + 26, bar.y, bar.width - 34, bar.height}, hint});
}

static void draw(void *context, Canvas *canvas)
{
    GalleryScreen *gallery = context;
    if (gallery->viewing) {
        draw_photo(gallery, canvas);
        return;
    }
    uint32_t now_ms = hal_clock_milliseconds();
    ensure_dir(gallery, now_ms);
    const Theme *theme = gallery->config.theme;
    const char *title = gallery->dir_path[1] == '\0'
                            ? i18n_text(gallery->pick_mode ? STR_HOME_PICTURE : STR_IMAGE_VIEWER)
                            : gallery->dir_path;
    header_draw(canvas, theme, title);
    Rect content = theme_content_area(theme);
    if (gallery_work.count == 0) {
        canvas_fill_rect(canvas, content, theme->colors.background);
        message_draw(canvas, theme, content, i18n_text(STR_NO_IMAGES));
        return;
    }
    list_view_draw(&gallery->list, canvas, content, now_ms);
}

Screen *gallery_screen_init(GalleryScreen *gallery, GalleryConfig config)
{
    *gallery = (GalleryScreen){
        .screen =
            {
                .context = gallery,
                .title = i18n_text(STR_IMAGE_VIEWER),
                .enter = enter,
                .handle_key = handle_key,
                .draw = draw,
                .fast_list = true,
            },
        .config = config,
    };
    copy_text(gallery->dir_path, sizeof gallery->dir_path, "/");
    return &gallery->screen;
}
