/* wide_layers.c: what the battle's layers show beside the original's screen, in the picture's rows.
 *
 * The background goes on at both sides: over again where its two ends fit together, and else as in a mirror, so that no
 * edge is seen. What must not be there twice is left out, and the airship has its own sky beside it (laid_ground.c).
 *
 * The layers for animations are 512 dots round in large tiles and 256 in small ones. What lies there beside the screen
 * was never seen; here a picture in small tiles is shown once, one that fills the screen goes on at the sides, and a
 * layer that was moved out of sight stays out of sight.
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

enum { MAP_COLUMNS = 64, HALF = 32, QUARTER = 16, PART_ROWS = 32 };

/* The four parts of each map, 32 rows each. The windows' is where the battle's own maps have it. Behind them is what a
   tall picture has of the background above and below it, and layer 2 of the next one too. */
enum {
    AS_IT_IS = 0, WINDOWS = WINDOW_ROWS, FOR_SIDES = 64, EMPTY_PART = 96, NEXT_GROUND = 64,
    GROUND_ABOVE = 128, NEXT_ABOVE = 160, GROUND_BELOW = 192, GROUND_BETWEEN = GROUND_BELOW + LAID_ROWS,
    NEXT_BELOW = GROUND_BETWEEN + LAID_ROWS,
    MAP_ROWS = NEXT_BELOW + LAID_ROWS
};

static TileMap wide_maps[3] = {
    MAP(MAP_COLUMNS, NEXT_BELOW), MAP(MAP_COLUMNS, MAP_ROWS), MAP(MAP_COLUMNS, GROUND_ABOVE)
};

/* How each of the two animation layers is shown in this frame. */
typedef struct WideLayer {
    bool big_tiles;
    bool empty[2];                      /* of the halves of a layer in large tiles, each as wide as the screen */
    int fills;                          /* the half that fills the screen while the other is empty; -1 for none */
    bool any_fills;                     /* one of them does, whatever the other has */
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

/* Whether a background's right end goes on in its left one, in this row. The others would show a seam. Of the ride in
   the cart only the walls do, which move past; the cart, below them, stands still. */
static bool goes_round(u8 background, int row)
{
    enum { CART_RIDE = 44, CART_FIRST_ROW = 11 };
    static const u8 numbers[] = {
        2, 7, 12, 15, 16, 21, 23, 24, 27, 28, 29, 31, 33, 35, 44, 46, 47, 54
    };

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

/* A row's first cells as they are seen between two mirrors, one at each end of them: to and fro. */
static Cell between_mirrors(const Cell *row, unsigned cells, unsigned past)
{
    past %= 2 * cells;
    return past < cells ? turned(row[past]) : row[2 * cells - 1 - past];
}

/* The cell of a background's row that is `past` cells to the left of its first one. A mirror at the edge would show
   some things twice that are there only once: a tree in the field, and the figures of the last battle's three statues.
   Beside those is what the same picture has elsewhere: the hills without the tree, the lights in the dark, the clouds
   before the first torch. */
static Cell ground_to_left(u8 background, int row, const Cell *from, unsigned past)
{
    enum { FIELD = 6, TREE_FIRST = 4, TREE_END = 9, HILLS = 1 };
    enum { STATUE_1 = 51, LIGHTS_1 = 17, LOW_ROW = 11, LOW_LIGHTS_1 = 30, STATUE_2 = 52, LIGHTS_2 = 26 };
    enum { STATUE_3 = 53, CLOUDS_3 = 6 };
    enum { TOWN = 36 };                 /* a rock is at its right end, and can stand before the houses at its left */

    switch (background) {
    case FIELD:
        return between_mirrors(from, row >= TREE_FIRST && row < TREE_END ? HILLS : HALF, past);
    case STATUE_1:
        return between_mirrors(from, HALF, past + (row < LOW_ROW ? LIGHTS_1 : LOW_LIGHTS_1));
    case STATUE_2:
        return between_mirrors(from, HALF, past + LIGHTS_2);
    case STATUE_3:
        return between_mirrors(from, CLOUDS_3, past);
    case TOWN:
        return from[HALF - 1 - past];
    default:
        return goes_round(background, row) ? from[HALF - 1 - past] : between_mirrors(from, HALF, past);
    }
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

/* The same to the right of its last one. Of the second statue only the lights before it are seen again. */
static Cell ground_to_right(u8 background, bool next, int row, const Cell *from, unsigned past)
{
    enum { STATUE_2 = 52, LIGHTS = 8 };

    if (has_staircase(background)) {
        return staircase_to_right(background, next, row, from, past);
    }
    if (background == STATUE_2 && past >= LIGHTS) {
        return from[HALF - 2 * LIGHTS + past];
    }
    return goes_round(background, row) ? from[past] : turned(from[HALF - 1 - past]);
}

/* A row of a background, and what is beside it. `row` is its number in the background: below 0 for what is laid above,
   and from the background's end on for what is laid below. */
static void put_ground_row(u32 to, const Cell *from, bool next, int row)
{
    u8 background = next ? next_ground_loaded : ground_loaded;
    Cell cells[MAP_COLUMNS];

    memcpy(cells, from, HALF * sizeof *cells);
    if (ground_above(background) == ABOVE_CLOUDS) {
        ground_beside_ship(background, next, row, &cells[HALF]);
    } else {
        for (unsigned past = 0; past < QUARTER; past++) {
            cells[HALF + past] = ground_to_right(background, next, row, from, past);
            cells[MAP_COLUMNS - 1 - past] = ground_to_left(background, row, from, past);
        }
    }
    put_row(&wide_maps[LAYER_2], to, cells);
}

/* Whether what goes on below a background, and above it, is laid for it. In a wide picture only the airship's deck and
   its clouds are, for a mirror would show another ship there, and the ground of two that have a dark shape running down
   to their end, which would go on to and fro: the steps down from the beach and the foot of the wall in the hall. */
static bool is_laid(u8 background)
{
    enum { STEPS_DOWN = 13, HALL = 32 };

    return view.margin_rows > 0
           || (view.margin > 0 && (ground_above(background) == ABOVE_CLOUDS || background == STEPS_DOWN
                                   || background == HALL));
}

/* What is laid for the background and for the next one. It is laid anew only for another background or a taller
   window. */
typedef struct Laid {
    u8 background;
    u16 rows;                           /* 0: nothing is laid */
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
        || (it->background == background && it->rows == rows)) {
        return;
    }
    ground_lay(background, next, rows, &ground);
    memcpy(it->top, ground.top, sizeof it->top);
    it->background = background;
    it->rows = (u16)rows;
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
    lay_ground(false);
    if (next_background_above) {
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
    80, 80, 80, 80, 80, 80, 80, 0, 100, 80, 80, 80, 80, 128, 96, 112,
    136, 80, 80, 104, 80, 80, 80, 96, 104, 96, 96, 88, 88, 88, 112, 0,
    144, 104, 88, 96, 100, 80, 96, 100, 80, 80, 80, 88, 80, 88, 88, 80,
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
        switch (is_laid(background) ? ground_above(background) : ABOVE_NOTHING) {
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

static void make_animation_layer(unsigned layer, TileMap *from, bool big_tiles, u16 empty_tile)
{
    WideLayer *wide = &wide_layers[layer];
    TileMap *map = &wide_maps[layer];
    Cell nothing[MAP_COLUMNS];
    bool fills[2] = { false, false };

    for (unsigned column = 0; column < MAP_COLUMNS; column++) {
        nothing[column] = (Cell){ .tile = empty_tile };
    }
    *wide = (WideLayer){ .big_tiles = big_tiles, .fills = -1 };
    if (big_tiles) {
        for (unsigned half = 0; half < 2; half++) {
            look_at_half(from, picture.layer[layer].tiles, half, &wide->empty[half], &fills[half]);
        }
        for (int half = 0; half < 2; half++) {
            if (fills[half] && wide->empty[1 - half]) {
                wide->fills = half;
            }
        }
        wide->any_fills = fills[0] || fills[1];
    }
    for (u32 row = 0; row < PART_ROWS; row++) {
        const Cell *own = map_at(from, 0, PICTURE_ROWS + row);
        Cell cells[MAP_COLUMNS];

        put_row(map, AS_IT_IS + row, own);
        memcpy(cells, nothing, sizeof cells);
        if (!big_tiles) {               /* the picture once, and an empty half */
            memcpy(cells, own, HALF * sizeof *cells);
            if (layer == LAYER_1 && view.margin > 0) {
                enemy_beside_on_layer(cells);
            }
        } else if (wide->fills >= 0) {  /* the half that fills the screen, over and over */
            for (unsigned at = 0; at < MAP_COLUMNS; at += QUARTER) {
                memcpy(&cells[at], &own[wide->fills * QUARTER], QUARTER * sizeof *cells);
            }
        }
        put_row(map, FOR_SIDES + row, cells);
        put_row(map, EMPTY_PART + row, nothing);
    }
    put_windows(map, from);
}

/* The background once more on layer 1, for ripples over it. */
static void make_ground_on_layer_1(void)
{
    wide_layers[LAYER_1] = (WideLayer){ .fills = -1 };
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

int wide_layer_part(unsigned layer, s32 *scroll_x)
{
    enum { NEAR = 24, SCREEN = 256 };   /* waves and shaking move a layer no further than that */
    const WideLayer *wide = &wide_layers[layer];
    int past = from_beginning(*scroll_x, SCREEN);
    unsigned half = (unsigned)((*scroll_x - past) / SCREEN) & 1;

    if (layer == LAYER_2) {
        return AS_IT_IS;
    }
    if (past < -NEAR || past > NEAR) {
        return AS_IT_IS;
    }
    if (!wide->big_tiles) {
        if (layer != LAYER_1 || !layer_1_shows_ground) {
            *scroll_x = past;
        }
        return FOR_SIDES;
    }
    if (past == 0 && wide->empty[half]) {
        return EMPTY_PART;
    }
    if (wide->fills == (int)half) {
        *scroll_x = past;
        return FOR_SIDES;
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
