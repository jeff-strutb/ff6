/* cut_pictures.c: how an animation's picture goes on past the screen's edge, where it was cut off.
 *
 * What the edge cut off is of several kinds. A beam goes on the way it was going; a pattern comes again at its own
 * distance; a ball has its other side still to come. So each part that reaches the edge is tried in all these ways, by
 * whole cells: moved along by some columns and rows, or turned round on a line inside the picture, where a ball has its
 * middle. Taken is the way whose first column fits the picture's last one best, and whose outline goes on in the
 * direction that the picture's has there; of an area that is filled, the upper edge and the lower one each go their own
 * way. A figure that stands elsewhere in the picture too, a flash of lightning or a bolt, goes on as it does there, and
 * is whole if nothing follows there. A mirror at the edge itself always fits, but bends what goes across it, and so is
 * taken only where every other way is far worse.
 */
#include <string.h>

#include "btlgfx/btlgfx_anim_screen.h"

enum { COLUMNS = CUT_PICTURE_COLUMNS, ROWS = CUT_PICTURE_ROWS, DOTS = 16, SIDE = CUT_SIDE_CELLS };
enum { FURTHEST_ALONG = 6, FURTHEST_DOWN = 8, FURTHEST_IN = 8 };

enum { NO_ROW = -1 };

/* The picture, seen from one of its edges: column 0 of `cells` is the one at the edge. */
typedef struct Picture16 {
    TileSet *tiles;
    Cell cells[ROWS][COLUMNS];
    bool blank[ROWS][COLUMNS], full[ROWS][COLUMNS]; /* shows nothing; has no see-through dot */
    bool right;
    u8 ground;    /* the colour that figures stand on, which counts as see-through; 0 for none */
    int top, end; /* only these rows count; what is full at the first or last of them goes on beyond */
    int middle;   /* the first or last of them, if all beyond it is as full as it is at the edge; or NO_ROW */
} Picture16;

/* A way to go on. Moved: the `along` columns nearest the edge again and again, `down` rows further each time; all of
   them, when the picture goes round. Turned: as in a mirror `in` half columns inside the edge. Twin: as it does beside
   the same figure, which stands `along` columns inside the edge and `down` rows further down. */
typedef enum Going { MOVED, TURNED, TWIN } Going;
typedef struct Way { Going going; s8 along, down, in; } Way;

/* A dot of a cell in the picture. */
static u8 cell_dot(const Picture16 *from, int row, int column, int inward, int y)
{
    enum { TILE = 8, TILES_IN_ROW = 16 };
    Cell cell = from->cells[row][column];
    int x = from->right ? DOTS - 1 - inward : inward, down = cell.vflip ? DOTS - 1 - y : y;
    u32 tile;

    x = cell.hflip ? DOTS - 1 - x : x;
    tile = cell.tile + (u32)(x / TILE) + (u32)(down / TILE) * TILES_IN_ROW;
    if (from->blank[row][column] || tile >= from->tiles->count) {
        return 0;
    }
    x = tile_at(from->tiles, tile)->dots[down % TILE][x % TILE];
    return x != from->ground ? (u8)x : 0;
}

static bool is_full(const Picture16 *from, int row, int column)
{
    for (int n = 0; n < DOTS * DOTS; n++) {
        if (cell_dot(from, row, column, n % DOTS, n / DOTS) == 0) {
            return false;
        }
    }
    return true;
}

/* The cell that one of the picture is taken from: an area that is filled up to its top or foot goes on beyond. */
static bool is_within(const Picture16 *from, int *row, int *column)
{
    if (*row >= from->top && *row < from->end) {
        return true;
    }
    *row = *row < from->top ? from->top : from->end - 1;
    if (*row == from->middle) {
        *column = 0;
    }
    return from->full[*row][*column];
}

/* A dot of the picture, `inward` dots from the edge: 0 where it is see-through. */
static u8 dot_at(const Picture16 *from, int inward, int y)
{
    int row = y >= 0 ? y / DOTS : -1, column = inward / DOTS;

    if (inward < 0 || column >= COLUMNS || !is_within(from, &row, &column)) {
        return 0;
    }
    return cell_dot(from, row, column, inward % DOTS, (y + DOTS * DOTS) % DOTS);
}

/* Where a cell past the edge has its picture. */
static bool source_of(const Picture16 *from, const Way *way, int past, int row, int *from_row, int *from_column)
{
    if (way->going == TURNED) {
        *from_column = past + way->in;
        *from_row = row;
    } else if (way->going == TWIN) {
        *from_column = way->along - 1 - past;
        *from_row = row + way->down;
    } else {
        *from_column = way->along - 1 - past % way->along;
        *from_row = row - way->down * (past / way->along + 1);
    }
    return *from_column >= 0 && *from_column < COLUMNS && is_within(from, from_row, from_column);
}

/* A dot past the edge, `out` dots from it. */
static u8 dot_past(const Picture16 *from, const Way *way, int out, int y)
{
    int in = way->going == TURNED ? way->in * DOTS + out : way->along * DOTS - 1 - out;
    int down = way->going == TURNED ? 0 : way->going == TWIN ? -way->down : way->down;

    return dot_at(from, in, y - down * DOTS);
}

static bool is_empty(const Picture16 *from, int row)
{
    for (int column = 0; column < COLUMNS; column++) {
        if (!from->blank[row][column]) {
            return false;
        }
    }
    return true;
}

/* What a column of dots shows. A thin line does not always come to the last one, so the two at the edge count as one. */
enum { MOST_DOTS = (ROWS + 1) * DOTS };
typedef struct Strip { u8 dots[MOST_DOTS]; int top, foot; } Strip;

static void strip_put(Strip *strip, int n, u8 dot)
{
    strip->dots[n] = dot;
    if (dot != 0) {
        strip->top = n < strip->top ? n : strip->top;
        strip->foot = n;
    }
}

static Strip no_strip(int many)
{
    return (Strip){ .top = many, .foot = -1 };
}

/* The part of the picture that reaches the edge in some rows: its last column, and two that are further in. */
enum { NEAR_STEP = 4, FAR_STEP = 15 };
typedef struct Edge { int top, many; Strip last, near, far; } Edge;

static u8 either(u8 dot, u8 other)
{
    return dot != 0 ? dot : other;
}

static Edge edge_of(const Picture16 *from, int first, int end)
{
    int many = (end - first + 1) * DOTS;
    Edge edge = { first * DOTS - DOTS / 2, many, no_strip(many), no_strip(many), no_strip(many) };

    for (int n = 0; n < many; n++) {
        strip_put(&edge.last, n, either(dot_at(from, 0, edge.top + n), dot_at(from, 1, edge.top + n)));
        strip_put(&edge.near, n, dot_at(from, NEAR_STEP, edge.top + n));
        strip_put(&edge.far, n, dot_at(from, FAR_STEP, edge.top + n));
    }
    return edge;
}

static int size_of(int number)
{
    return number < 0 ? -number : number;
}

/* How far an outline that went from `before` to `last` is off when it goes on from `next` to `after`. */
static int bent_by(const Strip *before, const Strip *last, const Strip *next, const Strip *after, int many)
{
    enum { MOST = 24 };
    int top = next->top + last->top - before->top, foot = next->foot + last->foot - before->foot, by;

    if (before->foot < 0 || next->foot < 0) {
        return MOST;
    }
    if (after->foot < 0) {
        return foot < DOTS / 2 || top >= many - DOTS / 2 ? 0 : MOST;
    }
    by = size_of(after->top - (top > 0 ? top : 0)) + size_of(after->foot - (foot < many ? foot : many - 1));
    return by < MOST ? by : MOST;
}

/* How far off the dot nearest to dot `n` is: 0 up to the allowed difference. */
static int off_by(const Strip *strip, int n, int many)
{
    enum { ALLOWED = 1, MOST = 8 };

    for (int by = 0; by < ALLOWED + MOST; by++) {
        if ((n >= by && strip->dots[n - by] != 0) || (n + by < many && strip->dots[n + by] != 0)) {
            return by > ALLOWED ? by - ALLOWED : 0;
        }
    }
    return MOST;
}

/* A thick part that is not all of one colour. */
static bool is_patterned(const Edge *edge)
{
    enum { THICK = 20 };
    const Strip *last = &edge->last;

    for (int n = last->top + 1; n <= last->foot && last->foot - last->top >= THICK; n++) {
        if (last->dots[n] != last->dots[last->top]) {
            return true;
        }
    }
    return false;
}

/* How badly a way fits there. */
static int misfit(const Picture16 *from, const Way *way, const Edge *edge)
{
    enum { OFF = 40, OTHER_COLOUR = 40, THICK = 20, BENT_NEAR = 6, BENT_FAR = 5 };
    enum { TURNED_AREA = 22, TURNED_LINE = 90, FURTHER = 2, ROUND = 15, STEPPED = 8, AGAIN = 90 };
    int many = edge->many, seen = 0, wrong = 0, other = 0;
    int further = way->going == TURNED ? way->in : way->along + size_of(way->down), bent;
    Strip next = no_strip(many), near = no_strip(many), far = no_strip(many);

    for (int n = 0; n < many; n++) {
        strip_put(&next, n, either(dot_past(from, way, 0, edge->top + n), dot_past(from, way, 1, edge->top + n)));
        strip_put(&near, n, dot_past(from, way, NEAR_STEP, edge->top + n));
        strip_put(&far, n, dot_past(from, way, FAR_STEP, edge->top + n));
    }
    for (int n = 0; n < many; n++) {
        u8 here = edge->last.dots[n], there = next.dots[n];

        seen += (here != 0) + (there != 0);
        wrong += OFF * ((here != 0 ? off_by(&next, n, many) : 0) + (there != 0 ? off_by(&edge->last, n, many) : 0));
        other += here != 0 && there != 0 && here != there ? OTHER_COLOUR : 0;
    }
    bent = BENT_NEAR * bent_by(&edge->near, &edge->last, &next, &near, many);
    if (way->going == MOVED) {
        bent += BENT_FAR * bent_by(&edge->far, &edge->last, &next, &far, many);
        /* A pattern that comes again after a few dots shows. */
        bent += is_patterned(edge) ? AGAIN / (way->along * way->along) : 0;
    } else {
        bent += edge->last.foot - edge->last.top < THICK ? TURNED_LINE : TURNED_AREA;
    }
    if (edge->last.foot - edge->last.top >= THICK && next.foot >= 0) {
        /* A step in the outline of an area shows, however little of the area it is. */
        bent += STEPPED * (size_of(next.top - edge->last.top) + size_of(next.foot - edge->last.foot));
    }
    seen = seen > 0 ? seen : 1;
    return wrong / (seen < THICK ? seen : THICK) + other / seen + bent
           + (way->going == MOVED && way->along == COLUMNS ? ROUND : FURTHER * further);
}

/* A round end that only just touches the edge: nothing of it is missing. */
static bool ends_there(const Edge *edge)
{
    enum { DRAWN_IN = 2, THICK = 8 };
    const Strip *last = &edge->last, *near = &edge->near, *far = &edge->far;
    int tall = far->foot - far->top + 1;

    return tall >= THICK && last->top - near->top >= DRAWN_IN && near->foot - last->foot >= DRAWN_IN
           && near->top >= far->top && near->foot <= far->foot && 2 * (last->foot - last->top + 1) <= tall;
}

static void keep_better(const Picture16 *from, const Edge *edge, Way way, int more, Way *best, int *least)
{
    int by = misfit(from, &way, edge) + more;

    if (by < *least) {
        *least = by;
        *best = way;
    }
}

static Way best_way(const Picture16 *from, const Edge *edge, int *cost)
{
    enum { AT_THE_EDGE = 115, ANY = 1 << 20 };
    Way best = { TURNED, 0, 0, 0 };
    int least = ANY;
    int furthest = edge->last.top == edge->far.top && edge->last.foot == edge->far.foot ? 0 : FURTHEST_DOWN;

    for (int in = 0; in <= FURTHEST_IN; in++) {
        keep_better(from, edge, (Way){ TURNED, 0, 0, (s8)in }, in == 0 ? AT_THE_EDGE : 0, &best, &least);
    }
    for (int along = 1; along <= FURTHEST_ALONG; along++) {
        for (int down = -furthest; down <= furthest; down++) {
            keep_better(from, edge, (Way){ MOVED, (s8)along, (s8)down, 0 }, 0, &best, &least);
        }
    }
    keep_better(from, edge, (Way){ MOVED, COLUMNS, 0, 0 }, 0, &best, &least);
    *cost = least;
    return best;
}

static bool same_cell(const Picture16 *from, int row, int column, int other_row, int other_column)
{
    const Cell *cell = &from->cells[row][column], *other = &from->cells[other_row][other_column];

    return !from->blank[row][column] && !from->blank[other_row][other_column] && cell->tile == other->tile
           && cell->hflip == other->hflip && cell->vflip == other->vflip;
}

/* The figure in the rows `first` up to `end` once more, some columns further in: how many cells of it are the same
   there, from the edge inward. 0 if the edge itself is not. */
static int alike(const Picture16 *from, const Way *way, int first, int end)
{
    int many = 0;

    for (int column = 0; column + way->along < COLUMNS; column++) {
        for (int row = first; row < end; row++) {
            if (from->blank[row][column]) {
                continue;
            }
            if (row + way->down < 0 || row + way->down >= ROWS
                || !same_cell(from, row, column, row + way->down, column + way->along)) {
                return column > 0 ? many : 0;
            }
            many++;
        }
    }
    return many;
}

static bool best_twin(const Picture16 *from, int first, int end, Way *best)
{
    int most = 0;

    for (int along = 1; along < COLUMNS; along++) {
        for (int down = -first; down <= ROWS - end; down++) {
            Way way = { TWIN, (s8)along, (s8)down, 0 };
            int many = alike(from, &way, first, end);

            if (many > most) {
                most = many;
                *best = way;
            }
        }
    }
    return most > 0;
}

/* What goes on past the edge: blank where nothing does. */
typedef struct Beside { Cell cells[ROWS][SIDE]; bool there[ROWS][SIDE], full[ROWS][SIDE]; } Beside;

/* Whether what goes on begins in a row: one of the part's own, or the next one, where a slanting line crosses over. */
static bool begins_in(const Picture16 *from, const Way *way, int row, int first, int end)
{
    enum { CROSSES = 4 };
    int top = row < first ? DOTS - CROSSES : 0, foot = row >= end ? CROSSES : DOTS;

    if (row < first - 1 || row > end) {
        return false;
    }
    for (int y = top; y < foot; y++) {
        if (dot_past(from, way, 0, row * DOTS + y) != 0 || dot_past(from, way, 1, row * DOTS + y) != 0) {
            return true;
        }
    }
    return false;
}

/* Lays what goes on from the rows `first` up to `end`: the cells that hang together with those at the edge. Returns
   how many columns that takes. */
static int lay(const Picture16 *from, const Way *way, int first, int end, Beside *to)
{
    bool more = true;
    int columns = 0;

    memset(to->there, 0, sizeof to->there);
    while (more) {
        more = false;
        for (int n = 0; n < SIDE * ROWS; n++) {
            int past = n / ROWS, row = n % ROWS, from_row, from_column;
            bool beside = (past == 0 && begins_in(from, way, row, first, end))
                          || (past > 0 && to->there[row][past - 1]) || (past < SIDE - 1 && to->there[row][past + 1])
                          || (row > 0 && to->there[row - 1][past]) || (row < ROWS - 1 && to->there[row + 1][past]);

            if (to->there[row][past] || !beside || !source_of(from, way, past, row, &from_row, &from_column)
                || from->blank[from_row][from_column]) {
                continue;
            }
            more = true;
            columns = past + 1 > columns ? past + 1 : columns;
            to->there[row][past] = true;
            to->full[row][past] = from->full[from_row][from_column];
            to->cells[row][past] = from->cells[from_row][from_column];
            to->cells[row][past].hflip ^= way->going == TURNED;
        }
    }
    return columns;
}

/* A thick part has an upper edge and a lower one, and each may go its own way: a row in it that is full parts them.
   NO_ROW if it has none. */
static int full_row(const Picture16 *from, int first, int end)
{
    for (int row = first; row < end; row++) {
        if (from->full[row][0]) {
            return row;
        }
    }
    return NO_ROW;
}

/* The part of the picture in the rows `first` up to `end`, of which a half may be looked at. */
typedef struct Part { int first, end, middle; Edge edge; Way way; int cost; } Part;

static void use_part(Picture16 *from, const Part *part, int foot)
{
    from->top = part->middle >= 0 && part->first == part->middle ? part->middle : 0;
    from->end = part->middle >= 0 && part->first != part->middle ? part->middle + 1 : foot;
    from->middle = part->middle;
}

static Part find_part(Picture16 *from, int first, int end, int middle, int foot)
{
    Part part = { .first = first, .end = end, .middle = middle };

    use_part(from, &part, foot);
    part.edge = edge_of(from, first, end);
    part.way = best_way(from, &part.edge, &part.cost);
    return part;
}

static void put(const Beside *upper, const Beside *lower, Cell to[ROWS][SIDE])
{
    for (int n = 0; n < ROWS * SIDE; n++) {
        int row = n / SIDE, past = n % SIDE;

        if (upper->there[row][past] && lower->there[row][past]) {
            to[row][past] = (upper->full[row][past] ? lower : upper)->cells[row][past];
        }
    }
}

/* The rows `first` up to `end` reach the edge: they go on, if anything is missing there. */
static void part_goes_on(Picture16 *from, int first, int end, int foot, Cell to[ROWS][SIDE])
{
    static Beside upper, lower;
    Part whole = find_part(from, first, end, NO_ROW, foot);
    int middle = full_row(from, first, end);
    Way twin;

    if (ends_there(&whole.edge)) {
        return;
    }
    if (middle != NO_ROW) {
        Part above = { .way = { .going = MOVED } }, below;

        /* At the picture's top there is nothing above the full row. */
        if (middle > 0) {
            above = find_part(from, first < middle ? first : middle - 1, middle + 1, middle, foot);
        }
        below = find_part(from, middle, end, middle, foot);
        if (above.way.going == MOVED && below.way.going == MOVED
            && (above.cost > below.cost ? above.cost : below.cost) < whole.cost) {
            use_part(from, &below, foot);
            lay(from, &below.way, middle, end, &lower);
            if (middle > 0) {
                use_part(from, &above, foot);
                lay(from, &above.way, above.first, middle + 1, &upper);
            }
            put(middle > 0 ? &upper : &lower, &lower, to);
            return;
        }
        use_part(from, &whole, foot);
    } else if (best_twin(from, first, end, &twin)) {
        int columns = lay(from, &twin, first, end, &upper);

        /* The twin may be cut off itself. */
        if (columns < twin.along) {
            put(&upper, &upper, to);
            return;
        }
    }
    lay(from, &whole.way, first, end, &upper);
    put(&upper, &upper, to);
}

static void look_from(Picture16 *from, TileSet *tiles, const Cell cells[ROWS][COLUMNS],
                      const bool blank[ROWS][COLUMNS], bool right)
{
    from->tiles = tiles;
    from->right = right;
    from->ground = 0;
    from->top = 0;
    from->end = ROWS;
    from->middle = NO_ROW;
    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            int own = right ? COLUMNS - 1 - column : column;

            from->cells[row][column] = cells[row][own];
            from->blank[row][column] = blank[row][own];
            from->full[row][column] = is_full(from, row, column);
        }
    }
}

static bool is_bare(const Picture16 *from, int row, int column)
{
    for (int n = 0; n < DOTS * DOTS; n++) {
        if (cell_dot(from, row, column, n % DOTS, n / DOTS) != 0) {
            return false;
        }
    }
    return true;
}

/* Figures on a ground of one colour that fills the picture: that colour and a cell of it, or 0. */
static u8 ground_of(const Picture16 *from, Cell *cell)
{
    enum { ABOVE_WINDOWS = 9 };
    u8 ground = 0;

    for (int n = 0; n < ABOVE_WINDOWS * COLUMNS; n++) {
        int row = n / COLUMNS, column = n % COLUMNS, same = 1;
        u8 colour = cell_dot(from, row, column, 0, 0);

        if (!from->full[row][column]) {
            return 0;
        }
        while (same < DOTS * DOTS && cell_dot(from, row, column, same % DOTS, same / DOTS) == colour) {
            same++;
        }
        if (same == DOTS * DOTS && ground == 0) {
            ground = colour;
            *cell = from->cells[row][column];
        }
    }
    return ground;
}

/* In how many rows above the windows two columns of dots differ. */
static int unlike(const Picture16 *from, int one, int other)
{
    enum { ABOVE_WINDOWS = 152 };
    int many = 0;

    for (int y = 0; y < ABOVE_WINDOWS; y++) {
        many += dot_at(from, one, y) != dot_at(from, other, y);
    }
    return many;
}

bool picture_goes_round(TileSet *tiles, const Cell cells[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS],
                        const bool blank[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS])
{
    enum { TILE = 8, SMOOTH = 12, WIDE = COLUMNS * DOTS };
    static Picture16 from;
    int most = SMOOTH, seam;

    look_from(&from, tiles, cells, blank, false);
    seam = unlike(&from, WIDE - 1, 0);
    for (int x = TILE; x < WIDE && most < seam; x += TILE) {
        int by = unlike(&from, x - 1, x);

        most = by > most ? by : most;
    }
    return seam <= most;
}

void cut_picture_goes_on(TileSet *tiles, const Cell cells[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS],
                         const bool blank[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS], bool right,
                         Cell to[CUT_PICTURE_ROWS][CUT_SIDE_CELLS])
{
    enum { HIDDEN = 10 };
    static Picture16 from;
    Cell ground = { 0 };
    int foot = ROWS;
    bool reaches[ROWS + 1] = { false };

    look_from(&from, tiles, cells, blank, right);
    from.ground = ground_of(&from, &ground);
    for (int n = 0; n < ROWS * COLUMNS && from.ground != 0; n++) {
        from.full[n / COLUMNS][n % COLUMNS] = false;
        from.blank[n / COLUMNS][n % COLUMNS] |= is_bare(&from, n / COLUMNS, n % COLUMNS);
    }
    for (int n = 0; n < ROWS * SIDE && from.ground != 0; n++) {
        to[n / SIDE][n % SIDE] = ground;
    }
    for (int n = 0; n < ROWS * DOTS; n++) {
        reaches[n / DOTS] |= dot_at(&from, 0, n) != 0 || dot_at(&from, 1, n) != 0;
    }
    /* The windows hide what is lowest, and some pictures end there. */
    while (foot > HIDDEN && is_empty(&from, foot - 1)) {
        foot--;
    }
    for (int row = 0; row < foot; row++) {
        int end = row;

        while (end < foot && reaches[end]) {
            end++;
        }
        if (end > row) {
            part_goes_on(&from, row, end, foot, to);
            row = end;
        }
    }
}
