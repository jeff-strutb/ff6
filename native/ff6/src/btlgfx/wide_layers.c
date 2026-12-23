/* wide_layers.c: what the battle's layers show beside the original's screen, in the picture's rows.
 *
 * The background goes on at both sides: over again where its two ends fit together, and else as in a mirror, so that no
 * edge is seen. The layers for animations are 512 dots round in large tiles and 256 in small ones. What lies there
 * beside the screen was never seen; here a picture in small tiles is shown once, one that fills the screen goes on at
 * the sides, and a layer that was moved out of sight stays out of sight.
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

enum { MAP_COLUMNS = 64, HALF = 32, QUARTER = 16, PART_ROWS = 32, MAP_ROWS = 128 };

/* The four parts of each map, 32 rows each. The windows' is where the battle's own maps have it. */
enum { AS_IT_IS = 0, WINDOWS = WINDOW_ROWS, FOR_SIDES = 64, EMPTY_PART = 96, NEXT_GROUND = 64 };

static TileMap wide_maps[3] = { MAP(MAP_COLUMNS, MAP_ROWS), MAP(MAP_COLUMNS, MAP_ROWS), MAP(MAP_COLUMNS, MAP_ROWS) };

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
static bool goes_round(u8 background, u32 row)
{
    enum { CART_RIDE = 44, CART_FIRST_ROW = 11 };
    static const u8 numbers[] = {
        2, 7, 11, 12, 14, 15, 16, 21, 22, 23, 24, 26, 27, 28, 29, 31, 33, 35, 36, 37, 40, 44, 45, 46, 47, 53, 54, 55
    };

    if (background == CART_RIDE && row >= CART_FIRST_ROW) {
        return false;
    }
    return memchr(numbers, background, sizeof numbers) != NULL;
}

/* A row of a background, and beside it the same once more or its mirror image. */
static void put_ground_row(u32 row, const Cell *from, bool round)
{
    Cell cells[MAP_COLUMNS];

    memcpy(cells, from, HALF * sizeof *cells);
    for (unsigned column = 0; column < HALF; column++) {
        cells[HALF + column] = from[round ? column : HALF - 1 - column];
        if (!round) {
            cells[HALF + column].hflip = !cells[HALF + column].hflip;
        }
    }
    put_row(&wide_maps[LAYER_2], row, cells);
}

static void make_ground(void)
{
    for (u32 row = 0; row < PART_ROWS; row++) {
        put_ground_row(AS_IT_IS + row, map_at(&battle_map_2, 0, PICTURE_ROWS + row),
                       goes_round(ground_loaded, row));
        if (next_background_above) {
            const Cell *next = map_at(&battle_map_2, NEXT_GROUND_COLUMN, PICTURE_ROWS + row);

            put_ground_row(NEXT_GROUND + row, next, goes_round(next_ground_loaded, row));
        }
    }
    put_windows(&wide_maps[LAYER_2], &battle_map_2);
}

/* The backgrounds end with row GROUND_ROWS - 1, for the windows covered what is below. From there on they go on as in a
   mirror, back to this row and down again from there: far enough down that nothing which stands on the ground, or lies
   at its far end, is seen a second time. 0 for the skies, whose maps are full and go round. */
static const u8 ground_turns[BATTLE_BACKGROUNDS] = {
    80, 80, 80, 80, 80, 80, 80, 0, 100, 80, 80, 80, 80, 128, 96, 112,
    136, 80, 80, 104, 80, 80, 80, 96, 104, 96, 96, 88, 88, 88, 112, 0,
    144, 104, 88, 96, 100, 80, 96, 100, 80, 80, 80, 88, 80, 88, 88, 80,
    80, 80, 80, 80, 80, 80, 112, 80
};

/* In a tall window much more of it is seen, below the windows. What would stand there over and over, as the last battle's
   statues or the light on a stage, is left out by a turn further down. */
static int ground_turn(u8 background)
{
    static const struct { u8 background, turn; } tall[] = {
        { 23, 144 }, { 24, 144 }, { 33, 144 }, { 37, 136 }, { 41, 136 }, { 44, 144 }, { 48, 136 }, { 51, 136 },
        { 52, 144 }, { 53, 144 }, { 54, 128 }, { 55, 128 }
    };

    for (size_t i = 0; view.margin_rows > 0 && i < COUNT(tall); i++) {
        if (tall[i].background == background) {
            return tall[i].turn;
        }
    }
    return ground_turns[background];
}

int wide_ground_row(u8 background, int row)
{
    enum { MAP_DOTS = 256 };
    int turn = ground_turn(background), rows = GROUND_ROWS - turn, past;

    if (row < GROUND_ROWS) {
        return row;
    }
    if (turn == 0) {
        return row % MAP_DOTS;
    }
    past = (row - GROUND_ROWS) % (2 * rows);
    return past < rows ? GROUND_ROWS - 1 - past : turn + past - rows;
}

int wide_ground_line(int line)
{
    enum { PATTERNS_ROUND = 128 };      /* the skies' lines take the first 32 of the layer's over and over */

    if (line < BATTLE_PICTURE_LINES) {
        return line;
    }
    if (ground_turns[ground_loaded] == 0) {
        return line % PATTERNS_ROUND;
    }
    return wide_ground_row(ground_loaded, line + 1) - 1;
}

/* ---- a tall window ---- */

/* The backgrounds on which the battle stands where it is drawn: a stage and its rafters, the decks of the airship, the
   mine cart, the trains, and the last battle's statues, which are enemies. On the others it can be anywhere on the
   ground. */
static bool place_is_drawn(u8 background)
{
    static const u8 numbers[] = { 23, 24, 37, 41, 44, 48, 49, 50, 51, 52, 53, 54 };

    return memchr(numbers, background, sizeof numbers) != NULL;
}

static bool place_kept;                 /* the battle began on one of those */
static s16 ground_lower;                /* the figures stand so many rows further down on the ground */

void wide_layers_start(void)
{
    place_kept = place_is_drawn(battle_request.background);
    wide_layers_stand();
}

int wide_ground_under(int line)
{
    return line + ground_lower;
}

/* The windows are at the picture's foot, over what the screen's lower edge covers, with the touch controls right above
   them. The background begins at the picture's head and its ground goes on down to the foot, and the figures stand in
   the middle of the room this leaves. The message line is on the figures' lines, and must not come under the pause's
   button: where the figures are not far enough down for that, the background goes on above its first row as in a mirror,
   never so far up that its ground is seen hanging from above. */
void wide_layers_stand(void)
{
    enum { MESSAGES_FIRST = 16, SKY_ROWS = 70, UNDER_WINDOWS = SCREEN_LINES - WINDOWS_END_LINE };
    int covered = view_rows_of(nshvc_display_info().safe_bottom) - UNDER_WINDOWS;
    int more = 2 * view.margin_rows - (covered > 0 ? covered : 0), room, sky;

    more = more > 0 ? more : 0;
    room = more - touch_rows_over_windows();
    ground_lower = (s16)(place_kept || room < 0 ? 0 : room / 2);
    sky = touch_rows_to_pause_end() - MESSAGES_FIRST - ground_lower;
    sky = sky < 0 ? 0 : sky < SKY_ROWS ? sky : SKY_ROWS;
    sky = sky < more - ground_lower ? sky : more - ground_lower;
    picture.at_head = true;
    picture.head_rows = (s16)(sky + ground_lower);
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

int wide_next_ground_part(void)
{
    return NEXT_GROUND;
}
