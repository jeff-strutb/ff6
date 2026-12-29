/* wide_layers.c: what the battle's layers show beside the original's screen, in the picture's rows.
 *
 * The background goes on at both sides, and beside the windows, as the place that it is: nearly all of them have new
 * scenery there, composed of their own art (ground_pieces.c). What moves past the battle goes round, over and over;
 * some walls and floors are laid from their own tiles (ground_sides.c), and the airship has its own sky beside it
 * (laid_ground.c).
 *
 * The layers for animations are 512 dots round in large tiles and 256 in small ones. What lies there beside the screen
 * was never seen; here a picture in small tiles is shown once, one that fills the screen goes on at the sides, one that
 * was cut off at an edge of the screen goes on there (cut_pictures.c), and a layer that was moved out of sight stays
 * out of sight. One that slides out of the screen or into it takes its sides along and is out of sight only beside the
 * whole picture.
 *
 * The windows lie over the picture, so the background goes on below the original's last line too, beside them and under
 * them, and with it an animation that fills the screen.
 *
 * The layers get maps of their own for it, made from the battle's in each frame. They are 64 cells wide as those are.
 */
#include <string.h>

#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_windows.h"
#include "input/touch.h"
#include "menu/arena_sides.h"

enum { MAP_COLUMNS = 64, HALF = 32, QUARTER = 16, PART_ROWS = 32 };
enum { SIDE_CELLS = CUT_SIDE_CELLS };   /* large tiles that a picture can have beside the screen at each side */

/* The four parts of each map, 32 rows each. The windows' is where the battle's own maps have it. Behind them is what a
   tall picture has of the background above and below it, and layer 2 of the next one too. */
enum {
    AS_IT_IS = 0, WINDOWS = WINDOW_ROWS, FOR_SIDES = 64, EMPTY_PART = 96, NEXT_GROUND = 64,
    GROUND_ABOVE = 128, NEXT_ABOVE = 160, GROUND_BELOW = 192, GROUND_BETWEEN = GROUND_BELOW + LAID_ROWS,
    NEXT_BELOW = GROUND_BETWEEN + LAID_ROWS,
    MAP_ROWS = NEXT_BELOW + LAID_ROWS
};

/* Behind them layers 1 and 3 have two more parts: a picture in large tiles once, with what it has beside the screen;
   and the same without that, for one that is elsewhere. */
enum { CUT_PART = MAP_ROWS, SLIDING_PART = CUT_PART + PART_ROWS, ANIMATION_ROWS = SLIDING_PART + PART_ROWS };

static TileMap wide_maps[3] = {
    MAP(MAP_COLUMNS, ANIMATION_ROWS), SCENE_MAP(MAP_COLUMNS, MAP_ROWS, GROUND_PALETTES),
    MAP(MAP_COLUMNS, ANIMATION_ROWS)
};

/* How each of the two animation layers is shown in this frame. */
typedef struct WideLayer {
    bool big_tiles;
    bool empty[2];                      /* of the halves of a layer in large tiles, each as wide as the screen */
    int fills;                          /* the half that fills the screen while the other is empty, and can stand
                                           beside itself; -1 for none */
    bool any_fills;                     /* one of them does, whatever the other has */
    int alone;                          /* the half that has a picture while the other is empty; -1 for none */
} WideLayer;
static WideLayer wide_layers[3];

static void put_row(TileMap *map, u32 row, const Cell *cells)
{
    Cell *to = map_at(map, 0, row);

    if (memcmp(to, cells, MAP_COLUMNS * sizeof *cells) != 0) {
        memcpy(to, cells, MAP_COLUMNS * sizeof *cells);
        map_changed(map, row, 1);
    }
}

static void put_windows(TileMap *map, TileMap *from)
{
    for (u32 row = 0; row < PART_ROWS; row++) {
        put_row(map, WINDOWS + row, map_at(from, 0, WINDOW_ROWS + row));
    }
}

/* ---- the background ---- */

/* Whether a background's right end goes on in its left one, in this row: skies, and what the battle rides past. Of the
   ride in the cart that is the walls; the cart, below them, stands still. */
static bool goes_round(u8 background, int row)
{
    enum { CART_RIDE = 44, CART_FIRST_ROW = 11 };
    static const u8 numbers[] = { 7, 15, 31, CART_RIDE, 46 };

    if (background == CART_RIDE && row >= CART_FIRST_ROW) {
        return false;
    }
    return memchr(numbers, background, sizeof numbers) != NULL;
}

static Cell turned(Cell cell)
{
    cell.hflip = !cell.hflip;
    return cell;
}

/* The cell of a background's row that is `past` cells to the left of its first one, where nothing else is laid. */
static Cell ground_to_left(u8 background, int row, const Cell *from, unsigned past)
{
    return goes_round(background, row) ? from[HALF - 1 - past] : turned(from[past]);
}

/* The street of the town, by night and by day, has at its right end the upper part of an outside staircase, which a
   mirror would make into a point that hangs in the air. It goes on down to the street, one cell to the right in each
   row, made of its own tiles: its side and its rail as they are, and the same side turned round for the far one. The
   brick wall that it stands before fills the rest. The ground is the last two cells of its row over and over. */
static bool has_staircase(u8 background)
{
    enum { STREET_BY_NIGHT = 4, STREET_BY_DAY = 43 };

    return background == STREET_BY_NIGHT || background == STREET_BY_DAY;
}

static Cell staircase_to_right(u8 background, bool next, int row, const Cell *from, unsigned past)
{
    enum { BRICKS = 160, BRICKS_END = 161, WALL_PALETTE = 6, WALL_END = 6, STREET_FIRST = 7, STAIRS_FIRST = 28 };
    static const struct { u16 tile; bool round, on_street; } stairs[] = {
        { 178, false, false }, { 177, false, true }, { 171, false, true }, { 170, false, true },
        { 177, true, true }, { 178, true, false }
    };
    int across = HALF + (int)past - row - STAIRS_FIRST;
    Cell cell = { .tile = row == WALL_END ? BRICKS_END : BRICKS, .palette = WALL_PALETTE };

    if (row <= STREET_FIRST && across >= 0 && across < (int)COUNT(stairs)
        && (row < STREET_FIRST || stairs[across].on_street)) {
        cell.tile = stairs[across].tile;
        cell.hflip = !stairs[across].round;
        cell.vflip = stairs[across].round;
    } else if (row >= STREET_FIRST) {
        return from[HALF - 2 + past % 2];
    }
    return ground_cell(&battle_backgrounds[background], cell, next);
}

/* The same to the right of its last one. */
static Cell ground_to_right(u8 background, bool next, int row, const Cell *from, unsigned past)
{
    if (has_staircase(background)) {
        return staircase_to_right(background, next, row, from, past);
    }
    return goes_round(background, row) ? from[past] : turned(from[HALF - 1 - past]);
}

/* The colosseum's arena is one long oval round whoever fights there. It goes on past the picture's edges as it comes
   towards them, the stands and the wall ever nearer and larger (menu/arena_sides.c), and nothing of it is seen twice.
   Its tiles are drawn once, while it is the background. */
enum { ARENA = 28 };
static bool arena_drawn;

static void draw_arena_sides(void)
{
    static Tile tiles[ARENA_SIDE_TILES];

    if (ground_loaded != ARENA || view.margin == 0) {
        arena_drawn = false;
    } else if (!arena_drawn) {
        arena_sides_draw(tiles);
        battle_tiles_write(TILES_GROUND_EDGES, tiles, ARENA_SIDE_TILES);
        arena_drawn = true;
    }
}

/* The cell `past` cells beside it, at its left or, turned round, at its right. */
static Cell arena_beside(int row, const Cell *from, unsigned past, bool right)
{
    enum { FIRST_PALETTE = COLOURS_GROUND / 16 };
    unsigned sand = arena_sand_column(past);
    Cell cell = from[right ? HALF - 1 - sand : sand];

    if (row >= 0 && row < ARENA_SIDE_ROWS) {
        return (Cell){
            .tile = (u16)(TILES_GROUND_EDGES + (unsigned)row * ARENA_SIDE_COLUMNS + ARENA_SIDE_COLUMNS - 1 - past),
            .palette = FIRST_PALETTE + arena_side_colours(row), .hflip = right
        };
    }
    return arena_sand_turned(past) ? turned(cell) : cell;
}

/* A row of a background, and what is beside it. `row` is its number in the background: below 0 for what is laid above,
   and from the background's end on for what is laid below. */
static void put_ground_row(u32 to, const Cell *from, bool next, int row)
{
    u8 background = next ? next_ground_loaded : ground_loaded;
    Cell cells[MAP_COLUMNS];

    memcpy(cells, from, HALF * sizeof *cells);
    if (background == ARENA && !next) {
        for (unsigned past = 0; past < QUARTER; past++) {
            cells[HALF + past] = arena_beside(row, from, past, true);
            cells[MAP_COLUMNS - 1 - past] = arena_beside(row, from, past, false);
        }
    } else if (ground_above(background) == ABOVE_CLOUDS) {
        ground_beside_ship(background, next, row, &cells[HALF]);
    } else {
        for (unsigned past = 0; past < QUARTER; past++) {
            Cell *right = &cells[HALF + past], *left = &cells[MAP_COLUMNS - 1 - past];

            if (!ground_composed_cell(background, next, true, row, past, right)
                && !ground_side_cell(background, next, true, row, past, right)) {
                *right = ground_to_right(background, next, row, from, past);
            }
            if (!ground_composed_cell(background, next, false, row, past, left)
                && !ground_side_cell(background, next, false, row, past, left)) {
                *left = ground_to_left(background, row, from, past);
            }
        }
    }
    put_row(&wide_maps[LAYER_2], to, cells);
}

/* Whether what goes on below a background, and above it, is laid for it. In a wide picture it is laid below those that
   have new scenery beside them, for that goes down to the picture's foot; under the airship, for a mirror would show
   another ship there; and under two that have something running down to their end, which would go on to and fro: the
   foot of the wall in the hall, and the slanting boards. */
static bool is_laid(u8 background)
{
    enum { HALL = 32, BOARDS = 45 };

    return view.margin_rows > 0 || ground_is_composed(background)
           || (view.margin > 0 && (ground_above(background) == ABOVE_CLOUDS || background == HALL
                                   || background == BOARDS));
}

/* Below a stage of the last battle is the stage before (ground_pieces.c), as far as the picture goes. What shaking bares
   further down is the same upside down. */
static void lay_foot(bool next, unsigned rows)
{
    TileMap *map = &wide_maps[LAYER_2];
    u32 first = next ? NEXT_BELOW : GROUND_BELOW;

    for (u32 row = 0; row < rows; row++) {
        Cell cells[MAP_COLUMNS];
        u32 past = row % (2 * GROUND_FOOT_ROWS);

        if (row < GROUND_FOOT_ROWS) {
            put_ground_row(first + row, ground_foot(next, (int)row), next, GROUND_ROWS / 8 + (int)row);
            continue;
        }
        memcpy(cells, map_at(map, 0, first + (past < GROUND_FOOT_ROWS ? past : 2 * GROUND_FOOT_ROWS - 1 - past)),
               sizeof cells);
        for (unsigned column = 0; column < MAP_COLUMNS && past >= GROUND_FOOT_ROWS; column++) {
            cells[column].vflip = !cells[column].vflip;
        }
        put_row(map, first + row, cells);
    }
}

/* What is laid for the background and for the next one. It is laid anew only for another background or a taller
   window. */
typedef struct Laid {
    u8 background;
    u16 rows;                           /* 0: nothing is laid */
    bool composed;                      /* with new scenery beside it */
    Cell top[LAID_TOP_ROWS][HALF];      /* its first rows where they have an edge */
} Laid;
static Laid laid[2];

static void lay_ground(bool next)
{
    enum { TILE = 8, AT_ONCE = 32, OWN_ROWS = GROUND_ROWS / TILE };
    Laid *it = &laid[next];
    LaidGround ground = { 0 };
    u8 background = next ? next_ground_loaded : ground_loaded;
    unsigned rows = (unsigned)(SCREEN_LINES + 2 * view.margin_rows) / TILE;

    rows = (rows + AT_ONCE - 1) / AT_ONCE * AT_ONCE;
    rows = rows < LAID_ROWS ? rows : LAID_ROWS;
    if (background >= BATTLE_BACKGROUNDS || !is_laid(background)
        || (it->background == background && it->rows == rows && it->composed == ground_is_composed(background))) {
        return;
    }
    if (ground_has_foot(background)) {
        lay_foot(next, rows);
        it->background = background;
        it->rows = (u16)rows;
        it->composed = true;
        return;
    }
    ground_lay(background, next, rows, &ground);
    memcpy(it->top, ground.top, sizeof it->top);
    it->background = background;
    it->rows = (u16)rows;
    it->composed = ground_is_composed(background);
    for (u32 row = 0; row < rows; row++) {
        put_ground_row((next ? NEXT_BELOW : GROUND_BELOW) + row, ground.below[row], next, OWN_ROWS + (int)row);
    }
    for (u32 row = 0; row < rows && !next && ground_parts_at(background) != 0; row++) {
        put_ground_row(GROUND_BETWEEN + row, ground.between[row], next, OWN_ROWS + (int)row);
    }
    for (u32 row = 0; row < CLOUD_ROWS; row++) {
        put_ground_row((next ? NEXT_ABOVE : GROUND_ABOVE) + row, ground.above[row], next, (int)row - CLOUD_ROWS);
    }
}

/* A row of the background as it is seen, which in the dark has an edge of its own: not while the next one is above. */
static const Cell *ground_row_seen(bool next, u32 row)
{
    u32 own = next ? row - NEXT_GROUND_ROW : row;
    u8 background = next ? next_ground_loaded : ground_loaded;

    if (view.margin_rows > 0 && own < LAID_TOP_ROWS && ground_above(background) == ABOVE_DARK
        && (next || !next_background_above)) {
        return laid[next].top[own];
    }
    return map_at(&battle_map_2, next ? NEXT_GROUND_COLUMN : 0, PICTURE_ROWS + row);
}

static void make_ground(void)
{
    draw_arena_sides();
    ground_pieces_put(ground_loaded, false);
    lay_ground(false);
    if (next_background_above) {
        ground_pieces_put(next_ground_loaded, true);
        lay_ground(true);
    }
    for (u32 row = 0; row < PART_ROWS; row++) {
        put_ground_row(AS_IT_IS + row, ground_row_seen(false, row), false, (int)row);
        if (next_background_above) {
            put_ground_row(NEXT_GROUND + row, ground_row_seen(true, row), true,
                           (int)row - NEXT_GROUND_ROW);
        }
    }
    put_windows(&wide_maps[LAYER_2], &battle_map_2);
}

/* The backgrounds end with row GROUND_ROWS - 1, for the windows covered what is below. Beside the windows of a wide
   picture they go on as in a mirror, back to this row and down again from there: far enough down that nothing which
   stands on the ground, or lies at its far end, is seen a second time. 0 for the skies, whose maps are full and go
   round. In a tall picture the lines still move by these rows, but what is seen is laid (laid_ground.c), and so is the
   airship's deck in a wide one. */
static const u8 ground_turns[BATTLE_BACKGROUNDS] = {
    80, 80, 80, 80, 80, 80, 80, 0, 104, 80, 80, 80, 80, 128, 96, 112,
    136, 80, 80, 104, 80, 80, 80, 96, 104, 96, 96, 88, 88, 88, 112, 0,
    144, 104, 88, 96, 100, 80, 128, 100, 80, 80, 80, 88, 80, 88, 88, 80,
    80, 80, 80, 80, 80, 80, 112, 80
};

int wide_ground_row(u8 background, int row)
{
    enum { MAP_DOTS = 256 };
    int turn = ground_turns[background], rows = GROUND_ROWS - turn, past;

    if (row < GROUND_ROWS) {
        return row;
    }
    if (turn == 0) {
        return row % MAP_DOTS;
    }
    past = (row - GROUND_ROWS) % (2 * rows);
    return past < rows ? GROUND_ROWS - 1 - past : turn + past - rows;
}

static s16 ground_lower;                /* the figures stand so many rows further down on the ground */

/* A row of the lengthened ground, or a line on it, as one of the background itself. What was laid between its two parts
   counts as the first of the lower one, and is `between` rows down from there; -1: it is none of that. */
static int without_between(int row, int *between)
{
    int parts_at = view.margin_rows > 0 ? ground_parts_at(ground_loaded) : 0;

    *between = -1;
    if (parts_at == 0 || row < parts_at) {
        return row;
    }
    if (row < parts_at + ground_lower) {
        *between = row - parts_at;
        return parts_at;
    }
    return row - ground_lower;
}

int wide_ground_map_row(bool next, int row)
{
    enum { TILE = 8, LAID = LAID_ROWS * TILE, ROUND = CLOUD_ROWS * TILE, NEXT_FIRST = NEXT_GROUND_ROW * TILE };
    u8 background = next ? next_ground_loaded : ground_loaded;
    int first = next ? NEXT_GROUND * TILE + NEXT_FIRST : AS_IT_IS * TILE, past, between = -1;

    if (!next) {
        row = without_between(row, &between);
    }
    if (between >= 0) {
        return GROUND_BETWEEN * TILE + between % LAID;
    }
    if (row < 0) {
        switch (is_laid(background) && !ground_is_composed(background) ? ground_above(background) : ABOVE_NOTHING) {
        case ABOVE_CLOUDS:
        case ABOVE_DARK:
            return (next ? NEXT_ABOVE : GROUND_ABOVE) * TILE + ROUND - 1 - (-1 - row) % ROUND;
        case ABOVE_RAYS:
            row = -1 - row;
            break;
        case ABOVE_NOTHING:
            past = (-1 - row) % (2 * GROUND_ROWS);
            return first + (past < GROUND_ROWS ? past : 2 * GROUND_ROWS - 1 - past);
        }
    }
    if (row < GROUND_ROWS || !is_laid(background) || ground_turns[background] == 0) {
        return first + wide_ground_row(background, row);
    }
    past = (row - GROUND_ROWS) % (2 * LAID);
    return (next ? NEXT_BELOW : GROUND_BELOW) * TILE + (past < LAID ? past : 2 * LAID - 1 - past);
}

int wide_ground_line(int line)
{
    enum { PATTERNS_ROUND = 128 };      /* the skies' lines take the first 32 of the layer's over and over */
    int between;

    line = without_between(line, &between);

    if (line < BATTLE_PICTURE_LINES) {
        return line;
    }
    if (ground_turns[ground_loaded] == 0) {
        return line % PATTERNS_ROUND;
    }
    return wide_ground_row(ground_loaded, line + 1) - 1;
}

/* ---- a tall window ---- */

static bool place_kept;                 /* the battle began at a place that is drawn at the foot */

void wide_layers_start(void)
{
    arena_drawn = false;                /* the tiles of the battle before are gone */
    ground_pieces_start();
    memset(laid, 0, sizeof laid);
    place_kept = ground_place_at_foot(battle_request.background);
    wide_layers_stand();
}

int wide_ground_under(int line)
{
    return line + ground_lower;
}

/* The windows are at the picture's foot, over what the screen's lower edge covers, with the touch controls right above
   them. A battle at a place that is drawn stands right above those, with the place. Any other stands in the middle of
   the room there is, on a background that begins at the picture's head and whose ground goes on down to the foot. The
   message line is on the figures' lines, and must not come under the pause's button: where the figures are not far
   enough down for that, the background goes on above its first row, an ordinary one as in a mirror and never so far up
   that its ground is seen hanging from above. */
void wide_layers_stand(void)
{
    enum { MESSAGES_FIRST = 16, SKY_ROWS = 70, UNDER_WINDOWS = SCREEN_LINES - WINDOWS_END_LINE };
    nshvc_display window = nshvc_display_info();
    float under_picture = (float)(window.height - view.top - view.high);
    int covered = view_rows_of(window.safe_bottom - under_picture) - UNDER_WINDOWS;
    int more = 2 * view.margin_rows - (covered > 0 ? covered : 0), room, stand, sky, most;
    bool drawn = ground_above(ground_loaded) != ABOVE_NOTHING;

    more = more > 0 ? more : 0;
    room = more - touch_rows_over_windows();
    room = room > 0 ? room : 0;
    stand = place_kept ? room : room / 2;
    ground_lower = (s16)(drawn ? 0 : stand);
    most = drawn || more - stand < SKY_ROWS ? more - stand : SKY_ROWS;
    sky = touch_rows_to_pause_end() - MESSAGES_FIRST - stand;
    sky = sky < 0 ? 0 : sky < most ? sky : most;
    picture.at_head = true;
    picture.head_rows = (s16)(stand + sky);
    picture.lowered_first = BATTLE_PICTURE_LINES;
    picture.lowered_end = WINDOWS_END_LINE;
    picture.lowered_by = (s16)(more - picture.head_rows);
}

/* ---- the layers for animations ---- */

static bool tile_blank(TileSet *tiles, u32 number)
{
    static const Tile blank;

    return number >= tiles->count || memcmp(tile_at(tiles, number), &blank, sizeof blank) == 0;
}

/* Whether a cell in large tiles shows nothing: it has the next tile too, and the two a row further down. */
static bool cell_blank(TileSet *tiles, Cell cell)
{
    enum { TILES_IN_ROW = 16 };
    u32 tile = cell.tile;

    return tile == (tiles == picture.layer[LAYER_3].tiles ? EMPTY_LETTER : TILE_EMPTY)
           || (tile_blank(tiles, tile) && tile_blank(tiles, tile + 1) && tile_blank(tiles, tile + TILES_IN_ROW)
               && tile_blank(tiles, tile + TILES_IN_ROW + 1));
}

/* Looks through one half of a layer in large tiles. It fills the screen if there is something in many rows of its
   first column and of its last. */
static void look_at_half(TileMap *map, TileSet *tiles, unsigned half, bool *empty, bool *fills)
{
    enum { MANY = 5 };
    unsigned in_first = 0, in_last = 0;

    *empty = true;
    for (u32 row = 0; row < PART_ROWS; row++) {
        const Cell *cells = map_at(map, half * QUARTER, PICTURE_ROWS + row);

        for (unsigned column = 0; column < QUARTER; column++) {
            if (!cell_blank(tiles, cells[column])) {
                *empty = false;
                in_first += column == 0;
                in_last += column == QUARTER - 1;
            }
        }
    }
    *fills = in_first >= MANY && in_last >= MANY;
}

/* What a picture that the screen's edge cut off has beside it, a beam, a cloud or a wave: at its left and right. */
static Cell cut_ends[2][CUT_PICTURE_ROWS][CUT_SIDE_CELLS];

static void find_cut_ends(WideLayer *wide, TileMap *map, TileSet *tiles, Cell nothing)
{
    Cell cells[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS];
    bool blank[CUT_PICTURE_ROWS][CUT_PICTURE_COLUMNS];

    for (u32 row = 0; row < CUT_PICTURE_ROWS; row++) {
        memcpy(cells[row], map_at(map, (unsigned)wide->alone * QUARTER, PICTURE_ROWS + row), sizeof cells[row]);
        for (unsigned column = 0; column < CUT_PICTURE_COLUMNS; column++) {
            blank[row][column] = cell_blank(tiles, cells[row][column]);
        }
    }
    if (wide->fills >= 0 && picture_goes_round(tiles, cells, blank)) {
        return;
    }
    wide->fills = -1;
    for (int right = 0; right < 2; right++) {
        for (unsigned n = 0; n < CUT_PICTURE_ROWS * CUT_SIDE_CELLS; n++) {
            cut_ends[right][n / CUT_SIDE_CELLS][n % CUT_SIDE_CELLS] = nothing;
        }
        cut_picture_goes_on(tiles, cells, blank, right != 0, cut_ends[right]);
    }
}

/* The two parts for a picture whose other half is empty. */
static void put_picture_alone(TileMap *map, u32 row, const WideLayer *wide, const Cell *own,
                              const Cell nothing[MAP_COLUMNS])
{
    Cell once[MAP_COLUMNS], cut[MAP_COLUMNS];

    memcpy(once, nothing, sizeof once);
    if (wide->alone >= 0) {
        own += wide->alone * QUARTER;
        memcpy(once, own, QUARTER * sizeof *once);
        if (wide->fills >= 0) {
            memcpy(&once[QUARTER], own, SIDE_CELLS * sizeof *once);
            memcpy(&once[MAP_COLUMNS - SIDE_CELLS], &own[QUARTER - SIDE_CELLS], SIDE_CELLS * sizeof *once);
        }
    }
    memcpy(cut, once, sizeof cut);
    if (wide->alone >= 0 && wide->fills < 0 && view.margin > 0 && row < CUT_PICTURE_ROWS) {
        for (unsigned past = 0; past < SIDE_CELLS; past++) {
            cut[MAP_COLUMNS - 1 - past] = cut_ends[0][row][past];
            cut[QUARTER + past] = cut_ends[1][row][past];
        }
    }
    put_row(map, SLIDING_PART + row, once);
    put_row(map, CUT_PART + row, cut);
}

static void make_animation_layer(unsigned layer, TileMap *from, bool big_tiles, u16 empty_tile)
{
    WideLayer *wide = &wide_layers[layer];
    TileMap *map = &wide_maps[layer];
    Cell nothing[MAP_COLUMNS];
    bool fills[2] = { false, false };

    for (unsigned column = 0; column < MAP_COLUMNS; column++) {
        nothing[column] = (Cell){ .tile = empty_tile };
    }
    *wide = (WideLayer){ .big_tiles = big_tiles, .fills = -1, .alone = -1 };
    if (big_tiles) {
        for (unsigned half = 0; half < 2; half++) {
            look_at_half(from, picture.layer[layer].tiles, half, &wide->empty[half], &fills[half]);
        }
        for (int half = 0; half < 2; half++) {
            if (fills[half] && wide->empty[1 - half]) {
                wide->fills = half;
            }
            if (!wide->empty[half] && wide->empty[1 - half]) {
                wide->alone = half;
            }
        }
        wide->any_fills = fills[0] || fills[1];
        if (wide->alone >= 0 && view.margin > 0) {
            find_cut_ends(wide, from, picture.layer[layer].tiles, nothing[0]);
        }
    }
    for (u32 row = 0; row < PART_ROWS; row++) {
        const Cell *own = map_at(from, 0, PICTURE_ROWS + row);
        Cell cells[MAP_COLUMNS];

        put_row(map, AS_IT_IS + row, own);
        memcpy(cells, nothing, sizeof cells);
        if (!big_tiles) {               /* the picture once, and an empty half */
            memcpy(cells, own, HALF * sizeof *cells);
            if (layer == LAYER_1 && view.margin > 0) {
                enemies_cut_on_layer(cells, (int)row);
                enemy_beside_on_layer(cells);
            }
        } else if (wide->fills >= 0) {  /* the half that fills the screen, over and over */
            for (unsigned at = 0; at < MAP_COLUMNS; at += QUARTER) {
                memcpy(&cells[at], &own[wide->fills * QUARTER], QUARTER * sizeof *cells);
            }
        }
        put_row(map, FOR_SIDES + row, cells);
        put_row(map, EMPTY_PART + row, nothing);
        if (big_tiles) {
            put_picture_alone(map, row, wide, own, nothing);
        }
    }
    put_windows(map, from);
}

/* The background once more on layer 1, for ripples over it. */
static void make_ground_on_layer_1(void)
{
    wide_layers[LAYER_1] = (WideLayer){ .fills = -1, .alone = -1 };
    for (u32 row = 0; row < PART_ROWS; row++) {
        const Cell *ground = map_at(&wide_maps[LAYER_2], 0, AS_IT_IS + row);

        put_row(&wide_maps[LAYER_1], AS_IT_IS + row, ground);
        put_row(&wide_maps[LAYER_1], FOR_SIDES + row, ground);
    }
    for (u32 row = GROUND_ABOVE; is_laid(ground_loaded) && row < NEXT_BELOW; row++) {
        put_row(&wide_maps[LAYER_1], row, map_at(&wide_maps[LAYER_2], 0, row));
    }
    put_windows(&wide_maps[LAYER_1], &battle_map_1);
}

void wide_layers_make(void)
{
    make_ground();
    if (layer_1_shows_ground) {
        make_ground_on_layer_1();
    } else {
        make_animation_layer(LAYER_1, &battle_map_1, battle_look.big_tiles_1, TILE_EMPTY);
    }
    make_animation_layer(LAYER_3, &battle_map_3, battle_look.big_tiles_3, EMPTY_LETTER);
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        picture.layer[layer].map = &wide_maps[layer];
    }
}

/* A scroll as the distance from the nearest place where the layer begins anew. */
static int from_beginning(int scroll, int round)
{
    int past = ((scroll + round / 2) % round + round) % round;

    return past - round / 2;
}

/* How far a picture that was moved so far from its place is moved here. In the original's screen it is gone after 256
   dots; here it must go as much further as the picture is wider, and does so on the last part of the way, where hardly
   anything of it was left to see. Before that it is where the original had it. */
static int slid_by(int moved, bool has_sides)
{
    enum { SCREEN = 256, TRUE_UNTIL = 160, LARGE_TILE = 16 };
    int gone = SCREEN + view.margin + (has_sides ? SIDE_CELLS * LARGE_TILE : 0);
    int size = moved < 0 ? -moved : moved;

    if (size > TRUE_UNTIL) {
        size = TRUE_UNTIL + (size - TRUE_UNTIL) * (gone - TRUE_UNTIL) / (SCREEN - TRUE_UNTIL);
    }
    return moved < 0 ? -size : size;
}

int wide_layer_part(unsigned layer, s32 *scroll_x)
{
    enum { NEAR = 24, SCREEN = 256 };   /* waves and shaking move a layer no further than that */
    enum { ONCE_UNTIL = 120 };
    const WideLayer *wide = &wide_layers[layer];
    int past = from_beginning(*scroll_x, SCREEN);
    unsigned half = (unsigned)((*scroll_x - past) / SCREEN) & 1;
    bool near = past >= -NEAR && past <= NEAR;

    if (layer == LAYER_2 || (layer == LAYER_1 && layer_1_shows_ground)) {
        return layer != LAYER_2 && near ? FOR_SIDES : AS_IT_IS;
    }
    if (!wide->big_tiles) {
        /* Further out it goes round as it did: lines that stream past do that. */
        if (!near && (view.margin == 0 || past < -ONCE_UNTIL || past > ONCE_UNTIL)) {
            return AS_IT_IS;
        }
        *scroll_x = past;
        return FOR_SIDES;
    }
    if (past == 0 && wide->empty[half]) {
        return EMPTY_PART;
    }
    if (near && wide->fills == (int)half) {
        *scroll_x = past;
        return FOR_SIDES;
    }
    if (wide->alone >= 0 && view.margin > 0) {
        if (near && wide->alone == (int)half) {
            *scroll_x = past;
            return CUT_PART;
        }
        *scroll_x = slid_by(from_beginning(*scroll_x - wide->alone * SCREEN, 2 * SCREEN), wide->fills >= 0);
        return SLIDING_PART;
    }
    return AS_IT_IS;
}

bool wide_layer_row_blank(unsigned layer, s32 scroll_x, int row, int tile_dots)
{
    enum { TILE = 8 };
    TileSet *tiles = picture.layer[layer].tiles;
    const Cell *cells = map_at(&wide_maps[layer], 0, (u32)(row / tile_dots));
    u16 empty = layer == LAYER_3 ? EMPTY_LETTER : TILE_EMPTY;
    int round = MAP_COLUMNS * tile_dots;

    for (int column = picture_first_column(); column <= picture_last_column(); column += TILE) {
        Cell cell = cells[((scroll_x + column) % round + round) % round / tile_dots];

        if (tile_dots == TILE ? cell.tile != empty && !tile_blank(tiles, cell.tile) : !cell_blank(tiles, cell)) {
            return false;
        }
    }
    return true;
}

int wide_empty_part(void)
{
    return EMPTY_PART;
}

bool wide_layer_fills_screen(unsigned layer)
{
    return wide_layers[layer].any_fills;
}
