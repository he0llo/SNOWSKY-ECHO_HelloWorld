#include "ui/brand_mark.h"

#include "gfx/canvas.h"

enum {
    MARK_SUB = 16,
    MARK_SUB_HALF = 8,
    MARK_ROOT_LIMIT = 4096,
    MARK_MIN_SIZE = 2
};

typedef struct MarkInk {
    uint8_t alpha;
    bool smooth;
} MarkInk;

typedef struct Mark {
    Canvas *canvas;
    MarkInk ink;
    Color face;
    Color letter;
    Color color;
    int left;
    int top;
    int size;
    int stroke;
    int span;
} Mark;

static int root_of(int value)
{
    int root = MARK_SUB;
    while (root < MARK_ROOT_LIMIT && root * root < value) {
        root *= 2;
    }
    while (root > 1) {
        int next = (root + value / root) / 2;
        if (next >= root) {
            break;
        }
        root = next;
    }
    return root;
}

static uint8_t cover_alpha(const MarkInk *ink, int cover)
{
    if (cover <= 0 || (!ink->smooth && cover * 2 < MARK_SUB)) {
        return 0;
    }
    int weight = ink->smooth ? cover : MARK_SUB;
    unsigned scaled = (unsigned)ink->alpha * (unsigned)weight * COLOR_ALPHA_OPAQUE /
                      ((unsigned)MARK_SUB * UINT8_MAX);
    return (uint8_t)scaled;
}

static void paint_pixel(Mark *mark, int x, int y, int cover)
{
    uint8_t alpha = cover_alpha(&mark->ink, cover);
    if (alpha == 0) {
        return;
    }
    canvas_blend_pixel(mark->canvas, (Point){x, y}, mark->color, alpha);
}

static void paint_span(Mark *mark, int from, int to, int row)
{
    for (int column = from / MARK_SUB; column <= (to - 1) / MARK_SUB; column++) {
        int edge = column * MARK_SUB;
        int low = edge > from ? edge : from;
        int high = edge + MARK_SUB < to ? edge + MARK_SUB : to;
        paint_pixel(mark, column, row, high - low);
    }
}

static void paint_block(Mark *mark, Rect block)
{
    for (int y = block.y; y < block.y + block.height; y++) {
        for (int x = block.x; x < block.x + block.width; x++) {
            paint_pixel(mark, x, y, MARK_SUB);
        }
    }
}

static void paint_disc(Mark *mark)
{
    int middle = (2 * mark->top + mark->size) * MARK_SUB_HALF;
    int centre = (2 * mark->left + mark->size) * MARK_SUB_HALF;
    int radius = mark->size * MARK_SUB_HALF;
    mark->color = mark->face;
    for (int row = mark->top; row < mark->top + mark->size; row++) {
        int offset = middle - (row * MARK_SUB + MARK_SUB_HALF);
        int half = root_of(radius * radius - offset * offset);
        paint_span(mark, centre - half, centre + half, row);
    }
}

static void paint_letter(Mark *mark)
{
    int left = mark->left + (mark->size - mark->span) / 2;
    int top = mark->top + (mark->size - mark->span) / 2;
    mark->color = mark->letter;
    paint_block(mark, (Rect){left, top, mark->stroke, mark->span});
    paint_block(mark, (Rect){left + mark->span - mark->stroke, top, mark->stroke, mark->span});
    paint_block(mark, (Rect){left, top + (mark->span - mark->stroke) / 2, mark->span, mark->stroke});
}

static int letter_span(int size)
{
    int span = brand_mark_units(size, BRAND_MARK_LETTER_UNITS);
    return (size - span) % 2 == 0 ? span : span + 1;
}

static Mark make_mark(Canvas *canvas, BrandMark mark, BrandMarkMotion motion)
{
    int side = mark.area.width < mark.area.height ? mark.area.width : mark.area.height;
    int size = side * motion.scale / BRAND_MARK_FULL;
    bool deep = mark.tile || brand_mark_needs_tile(mark.behind);
    Color face = deep ? BRAND_MARK_GREEN_DEEP : BRAND_MARK_GREEN;
    Color ink = deep ? BRAND_MARK_INK_ON_DEEP : BRAND_MARK_INK_ON_GREEN;
    return (Mark){
        .canvas = canvas,
        .ink = {.alpha = mark.alpha, .smooth = side >= BRAND_MARK_SMOOTH_SIZE},
        .face = face,
        .letter = color_between(face, ink, (int)motion.reveal, BRAND_MARK_FULL),
        .left = mark.area.x + (mark.area.width - size) / 2,
        .top = mark.area.y + (mark.area.height - size) / 2,
        .size = size,
        .stroke = brand_mark_stroke(size),
        .span = letter_span(size),
    };
}

int brand_mark_stroke(int size)
{
    int stroke = size * BRAND_MARK_STROKE_UNITS / BRAND_MARK_UNITS;
    return stroke < 1 ? 1 : stroke;
}

Color brand_mark_sun_row(int row, int size)
{
    if (size < MARK_MIN_SIZE || row < 0 || row >= size) {
        return BRAND_MARK_GREEN;
    }
    int stroke = brand_mark_stroke(size);
    int span = letter_span(size);
    int waist = (size - span) / 2 + (span - stroke) / 2;
    return row >= waist && row < waist + stroke ? BRAND_MARK_INK_ON_GREEN : BRAND_MARK_GREEN;
}

void brand_mark_draw_motion(Canvas *canvas, BrandMark mark, BrandMarkMotion motion)
{
    if (rect_is_empty(mark.area) || mark.alpha == 0 || motion.scale == 0) {
        return;
    }
    int side = mark.area.width < mark.area.height ? mark.area.width : mark.area.height;
    if (side < MARK_MIN_SIZE) {
        return;
    }
    Mark painted = make_mark(canvas, mark, motion);
    if (painted.size < MARK_MIN_SIZE) {
        return;
    }
    paint_disc(&painted);
    paint_letter(&painted);
}

void brand_mark_draw(Canvas *canvas, BrandMark mark)
{
    brand_mark_draw_motion(canvas, mark, (BrandMarkMotion){BRAND_MARK_FULL, BRAND_MARK_FULL});
}
