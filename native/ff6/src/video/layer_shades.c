/* The gradients in a layer's tiles: a sky that goes from one shade to the next in steps of a few rows is drawn smooth.
   A gradient is found in the layer's map itself, as rows with a long stretch of one colour, or of two in turn from dot
   to dot, each near the row before, in the palettes that the map has for scenery. The lines that show such a row are
   drawn by a list in the layer's place: the smooth shade, and over it an image of what else the row has, as the hills
   before a sky. All other lines have their tiles. */
#include "video/picture.h"
#include "video/picture_lines.h"
#include "video/shades.h"

#include <stdlib.h>
#include <string.h>

enum { TILE_DOTS = 8, SET_ROW = 16 };                   /* tiles from one row of a large tile's to the next */
enum { ROWS_MOST = 8192, COLUMNS_MOST = 2048 };         /* of dots, in a map: a battle's are the tallest */
enum { PART_DOTS = 32, PARTS_MOST = COLUMNS_MOST / PART_DOTS };

/* What makes a gradient of some rows. A picture's stripes and bands are further apart, or shorter. */
enum { STEP_MOST = 5, ROWS_LEAST = 8, STEPS_LEAST = 2, STRETCH_LEAST = 128 };

enum { STRETCHES_MOST = 32 };                           /* on a line, of one gradient each */

/* What a row of the layer's map has in PART_DOTS of its dots: rows may have two skies, one beside the other. `run` is
   whether the gradient that it may belong to has been looked for. */
typedef struct Part {
    bool plain, run, smooth;
    u16 rows;                           /* of that gradient */
    u8 colours[2];                      /* its shade's, which take turns */
    u8 steps[SHADE_PARTS];              /* the shade, in halves of a step */
    float shade[SHADE_PARTS];
} Part;

/* The lines of the picture as they show the layer. A field's value for the screen's line 0 comes MARGIN_ROWS_MOST after
   its first. */
typedef struct Shown { s32 middle[LINES_KEPT], sides[LINES_KEPT]; } Shown;

/* What a layer is drawn with. */
typedef struct Drawn {
    nshvc_draw_list list;
    nshvc_image image;
    int width, height;                  /* of the image, which only grows */
    u8 *dots;
    nshvc_vertex *corners;
    u32 corner_count;
} Drawn;

static Shown scroll_x, scroll_y, mode, tile_size, mosaic;

/* The layer that is looked at, the size of its cells and its map's in dots. */
static const Layer *layer;
static int cell_dots, map_width, map_height;

/* The parts of the map's rows, those of one row after the other. A row's are there once it is known. */
static Part *parts;
static bool known[ROWS_MOST];
static enum RowState { UNSETTLED, NO_GRADIENT, HAS_GRADIENT } settled[ROWS_MOST];

/* The columns of parts that are looked at: those the picture shows, and as many more as the least stretch has. */
static bool looked_at[PARTS_MOST];

static int in_round(int place, int round)
{
    return (place % round + round) % round;
}

/* ---- the map's rows ---- */

static const Cell *cell_at(int x, int row)
{
    return &layer->map->cells[row / cell_dots * layer->map->width + x / cell_dots];
}

/* The number of a dot's colour, 0 for none. */
static u8 colour_at(int x, int row)
{
    const Cell *cell = cell_at(x, row);
    int across = x % cell_dots, down = row % cell_dots;
    int tile;
    u8 dot;

    if (cell->hflip) {
        across = cell_dots - 1 - across;
    }
    if (cell->vflip) {
        down = cell_dots - 1 - down;
    }
    tile = layer->first_tile + cell->tile + across / TILE_DOTS + down / TILE_DOTS * SET_ROW;
    if (tile >= layer->tiles->count) {
        return 0;
    }
    dot = layer->tiles->tiles[tile].dots[down % TILE_DOTS][across % TILE_DOTS];
    return dot == 0 ? 0 : (u8)(layer->tiles->colours == 256 ? dot : cell->palette * layer->tiles->colours + dot);
}

static int apart(int a, int b)
{
    return a < b ? b - a : a - b;
}

/* Whether two colours that take turns look as one. A colour that changes from line to line has no shade of its own. */
static bool one_shade(const u8 colours[2])
{
    if (colours[0] == 0 || colours[1] == 0 || line_on[NSHVC_LINE_PALETTE + colours[0]]
        || line_on[NSHVC_LINE_PALETTE + colours[1]]) {
        return false;
    }
    for (unsigned part = 0; part < SHADE_PARTS; part++) {
        if (apart(picture.colours[colours[0]] >> 5 * part & SHADE_PART,
                  picture.colours[colours[1]] >> 5 * part & SHADE_PART) > STEP_MOST) {
            return false;
        }
    }
    return true;
}

/* How far the stretch goes that has two colours in turn at `x` and after it: the first place that is not of it, `way` 1
   to the right or -1 to the left. A mirrored cell may have them the other way round. */
static int stretch_side(int x, int row, const u8 colours[2], int way)
{
    unsigned turned = (unsigned)x;      /* odd or even as the places that have the first colour */

    for (; x >= 0 && x < map_width && looked_at[x / PART_DOTS]; x += way) {
        bool seam = (way > 0 ? x : x + 1) % cell_dots == 0;

        if (seam && colour_at(x, row) != colours[((unsigned)x ^ turned) & 1]) {
            turned ^= 1;
        }
        if (colour_at(x, row) != colours[((unsigned)x ^ turned) & 1]) {
            break;
        }
    }
    return x;
}

static int parts_in_row(void)
{
    return map_width / PART_DOTS;
}

/* A stretch gives its shade to the parts of the row that it has more of than any other. */
static void stretch_put(Part *row, int covered[PARTS_MOST], int from, int end, const u8 colours[2])
{
    for (int n = from / PART_DOTS; n * PART_DOTS < end; n++) {
        int first = n * PART_DOTS, last = first + PART_DOTS;
        int dots = (end < last ? end : last) - (from > first ? from : first);

        if (dots <= covered[n]) {
            continue;
        }
        covered[n] = dots;
        row[n].plain = true;
        memcpy(row[n].colours, colours, sizeof row[n].colours);
        for (unsigned part = 0; part < SHADE_PARTS; part++) {
            row[n].steps[part] = (u8)((picture.colours[colours[0]] >> 5 * part & SHADE_PART)
                                      + (picture.colours[colours[1]] >> 5 * part & SHADE_PART));
        }
    }
}

/* The long stretches of a row. Each goes over a place that is a multiple of half the least length, so that it is enough
   to look there. */
static void row_find(int number)
{
    enum { EVERY = STRETCH_LEAST / 2 };
    Part *row = &parts[number * parts_in_row()];
    int covered[PARTS_MOST] = { 0 };

    known[number] = true;
    memset(row, 0, (size_t)parts_in_row() * sizeof *row);
    for (int x = 0, next; x < map_width; x = next) {
        u8 colours[2] = { colour_at(x, number), colour_at(x + 1, number) };
        int from, end;

        next = x + EVERY;
        if (!looked_at[x / PART_DOTS] || (layer->map->scenery >> cell_at(x, number)->palette & 1) == 0
            || !one_shade(colours)) {
            continue;
        }
        end = stretch_side(x, number, colours, 1);
        from = stretch_side(x, number, colours, -1) + 1;
        if (end - from >= STRETCH_LEAST) {
            stretch_put(row, covered, from, end, colours);
        }
        if (end > next) {
            next = (end + EVERY - 1) / EVERY * EVERY;
        }
    }
}

static Part *part_at(int column, int number)
{
    if (!known[number]) {
        row_find(number);
    }
    return &parts[number * parts_in_row() + column];
}

/* The part that has the next other shade, `way` -1 up or 1 down from this one: NULL if none is within a line's
   height. */
static const Part *other_shade(int column, int number, int way)
{
    enum { LINE_ROWS = 2 };
    const Part *own = part_at(column, number);

    for (int i = 1; i <= LINE_ROWS && number + i * way >= 0 && number + i * way < map_height; i++) {
        const Part *part = part_at(column, number + i * way);

        if (!part->plain) {
            return NULL;
        }
        if (memcmp(part->steps, own->steps, sizeof own->steps) != 0) {
            return part;
        }
    }
    return NULL;
}

/* Whether a part is of a thin line that was drawn, as along a ledge: lighter or darker than what is on both its sides,
   by more than two shades that take turns may be. */
static bool is_line(int column, int number)
{
    enum { LEAST = 3 };
    const Part *own = part_at(column, number);
    const Part *above = other_shade(column, number, -1), *below = other_shade(column, number, 1);

    for (unsigned part = 0; above != NULL && below != NULL && part < SHADE_PARTS; part++) {
        int to_above = own->steps[part] - above->steps[part], to_below = own->steps[part] - below->steps[part];

        if ((to_above >= LEAST && to_below >= LEAST) || (to_above <= -LEAST && to_below <= -LEAST)) {
            return true;
        }
    }
    return false;
}

/* Whether a part goes on from the one above it, in the same gradient. */
static bool goes_on(int column, int number)
{
    const Part *own, *above;

    if (number <= 0 || number >= map_height) {
        return false;
    }
    own = part_at(column, number);
    above = part_at(column, number - 1);
    if (!own->plain || !above->plain || is_line(column, number) || is_line(column, number - 1)) {
        return false;
    }
    for (unsigned part = 0; part < SHADE_PARTS; part++) {
        if (apart(own->steps[part], above->steps[part]) > 2 * STEP_MOST) {
            return false;
        }
    }
    return true;
}

/* The shades of the whole gradient that the part belongs to, if it is one. */
static void run_find(int column, int number)
{
    static u8 steps[ROWS_MOST];
    static float shade[ROWS_MOST];
    int start = number, end = number + 1, changes = 0;

    while (goes_on(column, start)) {
        start--;
    }
    while (goes_on(column, end)) {
        end++;
    }
    for (int i = start; i < end; i++) {
        Part *part = part_at(column, i);

        part->run = true;
        changes += i > start && memcmp(part->steps, part_at(column, i - 1)->steps, sizeof part->steps) != 0;
    }
    if (end - start < ROWS_LEAST || changes < STEPS_LEAST) {
        return;
    }
    for (unsigned n = 0; n < SHADE_PARTS; n++) {
        for (int i = start; i < end; i++) {
            steps[i - start] = part_at(column, i)->steps[n];
        }
        shade_between(steps, end - start, 1, false, shade);
        for (int i = start; i < end; i++) {
            part_at(column, i)->shade[n] = shade[i - start] / 2;
            part_at(column, i)->smooth = true;
            part_at(column, i)->rows = (u16)(end - start);
        }
    }
}

/* The part of a row with the most rows of a gradient among those that look the same as this one. */
static const Part *longest(const Part *row, const Part *part)
{
    const Part *best = part;

    for (int n = 0; n < parts_in_row(); n++) {
        if (row[n].rows > best->rows && memcmp(row[n].steps, part->steps, sizeof part->steps) == 0) {
            best = &row[n];
        }
    }
    return best;
}

/* What is seen of a sky between hills may be too short for a stretch. A part without a gradient has the nearest one's,
   for those of its dots that are of it. */
static void gaps_fill(Part *row)
{
    int count = parts_in_row(), last = -1;

    for (int n = 0, next = 0; n < count; n++) {
        const Part *nearest;

        if (row[n].rows > 0) {
            last = n;
            continue;
        }
        while (next < count && (next < n || row[next].rows == 0)) {
            next++;
        }
        nearest = &row[last < 0 || (next < count && next - n < n - last) ? next : last];
        memcpy(row[n].colours, nearest->colours, sizeof row[n].colours);
        memcpy(row[n].shade, nearest->shade, sizeof row[n].shade);
        row[n].smooth = true;
    }
}

/* Finds the gradients of a row. Where a cloud hangs into a sky the gradient begins lower than beside it, and would have
   another shade there: all parts that look the same have that of the one with the most rows. */
static void row_settle(int number)
{
    Part *row = part_at(0, number);
    bool any = false;

    settled[number] = NO_GRADIENT;
    for (int n = 0; n < parts_in_row(); n++) {
        if (row[n].plain && !row[n].run) {
            run_find(n, number);
        }
        any = any || row[n].smooth;
    }
    if (!any) {
        return;
    }
    settled[number] = HAS_GRADIENT;
    for (int n = 0; n < parts_in_row(); n++) {
        const Part *best;

        if (!row[n].plain) {
            continue;
        }
        if (n > 0 && row[n - 1].plain && memcmp(row[n].steps, row[n - 1].steps, sizeof row[n].steps) == 0) {
            best = &row[n - 1];
        } else {
            best = longest(row, &row[n]);
        }
        memcpy(row[n].shade, best->shade, sizeof row[n].shade);
        row[n].rows = best->rows;
        row[n].smooth = best->smooth;
    }
    gaps_fill(row);
}

static bool has_gradient(int number)
{
    if (settled[number] == UNSETTLED) {
        row_settle(number);
    }
    return settled[number] == HAS_GRADIENT;
}

/* The part with its shade, or NULL if it is of no gradient. */
static const Part *smooth_part(int column, int number)
{
    return has_gradient(number) && part_at(column, number)->smooth ? part_at(column, number) : NULL;
}

/* ---- the picture's lines ---- */

/* The map's row that a line shows in the screen's middle or beside it: that after the row of its scroll. -1 for a line
   that must keep its tiles. */
static int row_shown(int line, bool beside)
{
    int at = line + MARGIN_ROWS_MOST;

    if (line < -picture_rows_above() || line >= SCREEN_LINES + picture_rows_below() || mode.middle[at] == 7
        || (beside ? mosaic.sides : mosaic.middle)[at] > 1
        || (beside ? tile_size.sides : tile_size.middle)[at] != cell_dots) {
        return -1;
    }
    return in_round(line + 1 + (beside ? scroll_y.sides : scroll_y.middle)[at], map_height);
}

/* The rows of a line and of those before and after it. A layer that sways has rows twice or leaves some out, but a line
   beside this one that shows another place of the map has nothing to do with it. */
typedef struct LineRows { int own, beside[2]; } LineRows;

static LineRows line_rows(int line, bool beside)
{
    enum { NEAR = 4 };
    LineRows shown = { .own = row_shown(line, beside) };

    for (int i = 0; i < 2; i++) {
        int other = row_shown(i == 0 ? line - 1 : line + 1, beside);

        shown.beside[i] = other < 0 || apart(other, shown.own) > NEAR ? shown.own : other;
    }
    return shown;
}

/* A line's colours at its top, in its middle and at its foot: its own shade, and halfway to those of the lines beside
   it. False where it shows no gradient. */
static bool line_colours(int column, const LineRows *shown, u32 colours[3])
{
    const Part *own = smooth_part(column, shown->own);

    for (unsigned i = 0; own != NULL && i < 3; i++) {
        const Part *beside = i == 1 ? own : smooth_part(column, shown->beside[i / 2]);
        float shade[SHADE_PARTS];

        for (unsigned part = 0; part < SHADE_PARTS; part++) {
            shade[part] = (own->shade[part] + (beside != NULL ? beside : own)->shade[part]) / 2;
        }
        colours[i] = 0xFF000000 | shade_colour(shade[0], shade[1], shade[2]);
    }
    return own != NULL;
}

/* A line's stretch of a gradient from column `from` of the picture to `end`. */
static void shade_draw(const u32 colours[3], int from, int end, int top, Drawn *drawn)
{
    static const u8 order[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };

    for (int half = 0; half < 2; half++) {
        for (unsigned i = 0; i < 6; i++) {
            int down = half + order[i][1];

            drawn->corners[drawn->corner_count++] = (nshvc_vertex){
                .x = (float)(order[i][0] ? end : from), .y = (float)top + (float)down / 2, .colour = colours[down]
            };
        }
    }
}

/* Whether a dot is the gradient's own: of one of its two colours, with the other beside it. Their order is not looked
   at, as a mirror image has them at each other's places. */
static bool dot_of_shade(int at, int row, u8 colour)
{
    const u8 *shade = part_at(at / PART_DOTS, row)->colours;
    u8 other = colour == shade[0] ? shade[1] : shade[0];

    if (colour != shade[0] && colour != shade[1]) {
        return false;
    }
    return colour_at(in_round(at - 1, map_width), row) == other || colour_at(in_round(at + 1, map_width), row) == other;
}

/* A line from column `from` of the picture to `end`: the shades where it has a gradient and nothing is see-through, and
   in the image what else is there. Gives where the list lies on this line; off, and the tiles are shown, if there is no
   gradient, or if some of the line lies in front and some behind. */
static u8 line_draw(bool beside, int from, int end, int y, Drawn *drawn)
{
    int line = y - picture_rows_above(), scroll = (beside ? scroll_x.sides : scroll_x.middle)[line + MARGIN_ROWS_MOST];
    LineRows shown = line_rows(line, beside);
    u8 *to = &drawn->dots[y * drawn->width];
    u32 corners_before = drawn->corner_count, own[3] = { 0 }, colours[3] = { 0 };
    int priority = -1, start = from, stretches = 0;
    bool has_shade = false;             /* the part of the row that the dot is in has a shade, `own` */
    bool shaded = false;                /* so has the stretch from `start` on, `colours` */

    if (shown.own < 0 || !has_gradient(shown.own)) {
        return NSHVC_LIST_OFF;
    }
    for (int x = from; x <= end; x++) {
        int at = in_round(x - view.margin + scroll, map_width);
        u8 colour = x < end ? colour_at(at, shown.own) : 0;
        bool goes;

        if (x == from || at % PART_DOTS == 0) {
            has_shade = line_colours(at / PART_DOTS, &shown, own);
        }
        goes = has_shade && colour != 0;
        if (goes != shaded || (goes && memcmp(own, colours, sizeof own) != 0)) {
            if (shaded) {
                if (++stretches > STRETCHES_MOST) {
                    break;
                }
                shade_draw(colours, start, x, y, drawn);
            }
            shaded = goes;
            start = x;
            memcpy(colours, own, sizeof own);
        }
        if (x == end) {
            break;
        }
        to[x] = goes && dot_of_shade(at, shown.own, colour) ? 0 : colour;
        if (colour != 0) {
            if (priority >= 0 && cell_at(at, shown.own)->priority != priority) {
                stretches = STRETCHES_MOST + 1;
                break;
            }
            priority = cell_at(at, shown.own)->priority;
        }
    }
    if (stretches == 0 || stretches > STRETCHES_MOST) {
        drawn->corner_count = corners_before;
        return NSHVC_LIST_OFF;
    }
    return priority == 1 ? NSHVC_LIST_FRONT : NSHVC_LIST_BACK;
}

static void drawn_make(Drawn *drawn, int width, int height)
{
    enum { WHOLE = 64, SPANS = 3, CORNERS = 12 };

    if (drawn->list.id == 0) {
        drawn->list = nshvc_draw_list_create();
    }
    if (width <= drawn->width && height <= drawn->height) {
        return;
    }
    drawn->width = width > drawn->width ? (width + WHOLE - 1) / WHOLE * WHOLE : drawn->width;
    drawn->height = height > drawn->height ? (height + WHOLE - 1) / WHOLE * WHOLE : drawn->height;
    free(drawn->dots);
    free(drawn->corners);
    drawn->dots = calloc((size_t)drawn->width * (size_t)drawn->height, 1);
    drawn->corners = malloc((size_t)drawn->height * SPANS * STRETCHES_MOST * CORNERS * sizeof *drawn->corners);
    if (drawn->dots == NULL || drawn->corners == NULL) {
        abort();
    }
    drawn->image = nshvc_image_create((u32)drawn->width, (u32)drawn->height, NSHVC_IMAGE_INDEXED);
}

static void columns_look_at(int scroll)
{
    int first = (scroll - view.margin - STRETCH_LEAST) / PART_DOTS - 1;
    int count = (SCREEN_WIDTH + 2 * (view.margin + STRETCH_LEAST)) / PART_DOTS + 3;

    for (int n = 0; n < count && n < parts_in_row(); n++) {
        looked_at[in_round(first + n, parts_in_row())] = true;
    }
}

/* The columns that any line shows. */
static void columns_find(void)
{
    memset(looked_at, 0, sizeof looked_at);
    for (int line = -picture_rows_above(); line < SCREEN_LINES + picture_rows_below(); line++) {
        int at = line + MARGIN_ROWS_MOST;
        bool same = line > -picture_rows_above() && scroll_x.middle[at] == scroll_x.middle[at - 1]
            && scroll_x.sides[at] == scroll_x.sides[at - 1];

        if (!same) {
            columns_look_at(scroll_x.middle[at]);
            columns_look_at(scroll_x.sides[at]);
        }
    }
}

/* The layer's lines that show a gradient, and for each line where the list lies. False if there are none. */
static bool lines_make(unsigned number, Drawn *drawn)
{
    static s32 places[LINES_KEPT], places_middle[LINES_KEPT];
    int width = SCREEN_WIDTH + 2 * view.margin, height = SCREEN_LINES + 2 * picture_rows_above();
    bool any = false;

    drawn_make(drawn, width, height);
    drawn->corner_count = 0;
    for (int y = 0; y < height; y++) {
        int line = y - picture_rows_above(), at = line + MARGIN_ROWS_MOST;
        int left = view.margin + MIDDLE_LEFT, right = view.margin + MIDDLE_RIGHT + 1;
        bool one = scroll_x.middle[at] == scroll_x.sides[at] && row_shown(line, false) == row_shown(line, true);

        if (one) {
            places[y] = places_middle[y] = line_draw(true, 0, width, y, drawn);
        } else {
            u32 corners = drawn->corner_count;

            places[y] = line_draw(true, 0, left, y, drawn);
            if (line_draw(true, right, width, y, drawn) != places[y]) {
                places[y] = NSHVC_LIST_OFF;
                drawn->corner_count = corners;
            }
            places_middle[y] = line_draw(false, left, right, y, drawn);
        }
        any = any || places[y] != NSHVC_LIST_OFF || places_middle[y] != NSHVC_LIST_OFF;
    }
    if (!any) {
        return false;
    }
    nshvc_lines(0, (u32)height, NSHVC_LINE_DRAW_LIST + number, places);
    for (int y = 0; y < height; y++) {
        if (places_middle[y] != places[y]) {
            nshvc_line_from((u32)y, MIDDLE_LEFT, NSHVC_LINE_DRAW_LIST + number, places_middle[y]);
            nshvc_line_from((u32)y, MIDDLE_RIGHT + 1, NSHVC_LINE_DRAW_LIST + number, places[y]);
        }
    }
    return true;
}

void layer_shades_draw(unsigned number, nshvc_layer *to)
{
    static Drawn all[LAYERS];
    static size_t room;
    Drawn *drawn = &all[number];
    size_t count;

    layer = &picture.layer[number];
    if (layer->tiles->tiles == NULL || layer->map->cells == NULL || layer->map->scenery == 0
        || layer->by_column || picture.mode == 0) {
        return;
    }
    cell_dots = layer->big_tiles ? 2 * TILE_DOTS : TILE_DOTS;
    map_width = layer->map->width * cell_dots;
    map_height = layer->map->height * cell_dots;
    if (map_height > ROWS_MOST || map_width > COLUMNS_MOST) {
        return;
    }
    count = (size_t)parts_in_row() * (size_t)map_height;
    if (count > room) {
        free(parts);
        parts = malloc(count * sizeof *parts);
        if (parts == NULL) {
            abort();
        }
        room = count;
    }
    memset(known, 0, sizeof known);
    memset(settled, 0, sizeof settled);
    picture_lines_seen(NSHVC_LINE_MOSAIC + number, mosaic.middle, mosaic.sides);
    picture_lines_seen(NSHVC_LINE_TILE_SIZE + number, tile_size.middle, tile_size.sides);
    picture_lines_seen(NSHVC_LINE_SCROLL_X + number, scroll_x.middle, scroll_x.sides);
    picture_lines_seen(NSHVC_LINE_SCROLL_Y + number, scroll_y.middle, scroll_y.sides);
    picture_lines_seen(NSHVC_LINE_MODE, mode.middle, mode.sides);
    columns_find();
    if (!lines_make(number, drawn)) {
        return;
    }
    nshvc_image_write(drawn->image, drawn->dots);
    nshvc_draw_list_clear(drawn->list, (u32)(SCREEN_WIDTH + 2 * view.margin),
                          (u32)(SCREEN_LINES + 2 * picture_rows_above()));
    nshvc_draw_tris(drawn->list, drawn->corners, drawn->corner_count, &(nshvc_material){ 0 });
    nshvc_draw_image(drawn->list, drawn->image,
                     &(nshvc_rect){ 0, 0, (float)drawn->width, (float)drawn->height }, NULL);
    to->draw_list = drawn->list;
    to->draw_list_place = NSHVC_LIST_OFF;
}
