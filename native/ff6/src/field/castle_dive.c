/* castle_dive.c: the map on which Figaro Castle draws in its wings and sinks into the sand.
 *
 * The wings slide as layer 1 scrolls by itself, and at the end the castle sinks as that layer goes down. The original
 * had pieces of the whole castle on both layers, and its script changed only those that its screen was about to show:
 * beside that the castle stood in pieces, and some of its joints were open on the screen too. Here only what moves is
 * on layer 1, and layer 2 has all the rest, whole: the castle as the everyday map has it, on this map's sand. So the
 * tiles that the script changes are not seen; they tell how far it has got.
 *
 * Where a piece that a layer could not show in one tile lies over another, the two are made into one.
 */
#include <string.h>

#include "field/field_map.h"

enum { MAP_DIVE = 54, MAP_EVERYDAY = 55 };
enum { COLUMNS = 64, ROWS = 64, DIVE_ROWS = 32 };
enum { SAND = 0xD9 };

/* What the script is at: the map opens, the left wing comes in, then the right one, then all of it goes down. */
typedef enum DivePart { DIVE_OPENS, DIVE_LEFT_WING, DIVE_RIGHT_WING, DIVE_SINKS } DivePart;
static DivePart part_shown;

/* The first and the last column and row of something. */
typedef struct Area { u8 left, right, top, foot; } Area;
static const Area keep = { 20, 36, 0, 42 };
static const Area keep_top = { 20, 36, 0, 13 };         /* its roof is made ready on the dive's own map */
static const Area outer_towers[] = { { 14, 18, 8, 12 }, { 4, 8, 18, 22 }, { 42, 46, 8, 12 }, { 52, 56, 18, 22 } };
/* The wings on layer 1's layout, and the walls between them and the keep, that go in under its corner towers. */
static const Area wings[] = { { 9, 15, 14, 30 }, { 37, 43, 14, 30 } };
static const Area walls[] = { { 16, 19, 20, 25 }, { 33, 36, 20, 25 } };
static const Area corners[] = { { 20, 23, 20, 25 }, { 33, 36, 20, 25 } };
enum { LEFT, RIGHT, WAY_IN = 4 };                       /* the tiles that a wing goes */

static bool inside(const Area *area, int column, int row)
{
    return column >= area->left && column <= area->right && row >= area->top && row <= area->foot;
}

static bool is_dive(void)
{
    return map_number == MAP_DIVE;
}

/* The map goes on above and below as far as the everyday one, in place of round after half of it. */
void castle_dive_set_size(void)
{
    if (is_dive()) {
        map_properties.layers[LAYER_1].last_row = ROWS - 1;
        map_properties.layers[LAYER_2].last_row = ROWS - 1;
    }
}

/* ---- two tiles made into one ---- */

typedef struct JoinedTile { Cell over, under; u8 palette; } JoinedTile;
static JoinedTile joined[JOINED_TILES];
static u32 joined_count;

void castle_dive_begin(void)
{
    joined_count = 0;
    part_shown = DIVE_OPENS;
}

static u8 dot_of(Cell cell, unsigned line, unsigned column)
{
    const Tile *tile = tile_at(&field_map_tiles, cell.tile);

    return tile->dots[cell.vflip ? 7 - line : line][cell.hflip ? 7 - column : column];
}

static unsigned dots_seen(Cell cell)
{
    unsigned count = 0;

    for (unsigned dot = 0; dot < 64; dot++) {
        count += dot_of(cell, dot / 8, dot % 8) != 0;
    }
    return count;
}

static bool same_cell(Cell a, Cell b)
{
    return a.tile == b.tile && a.palette == b.palette && a.hflip == b.hflip && a.vflip == b.vflip;
}

/* How far two colours are apart. */
static int colours_apart(u16 a, u16 b)
{
    int apart = 0;

    for (unsigned shift = 0; shift <= 10; shift += 5) {
        int by = (a >> shift & 31) - (b >> shift & 31);

        apart += by * by;
    }
    return apart;
}

/* The colour of a palette that is nearest to one, and how far it is from it. */
static u8 nearest_colour(const u16 *palette, u16 colour, int *apart)
{
    u8 nearest = 1;

    for (u8 n = 2; n < 16; n++) {
        if (colours_apart(palette[n], colour) < colours_apart(palette[nearest], colour)) {
            nearest = n;
        }
    }
    *apart = colours_apart(palette[nearest], colour);
    return nearest;
}

/* Draws both into one tile, in the palette that has their colours best. Nearly all are in it as they are. */
static u8 draw_joined(Cell over, Cell under, Tile *to)
{
    static const u8 palettes[] = { 1, 2, 4, 6 };        /* those that the castle and the sand have */
    const u16 *colours = map_palettes[map_properties.palette];
    int least = -1;
    u8 best = 0;

    for (unsigned n = 0; n < COUNT(palettes); n++) {
        Tile drawn;
        int sum = 0;

        for (unsigned dot = 0; dot < 64; dot++) {
            Cell from = dot_of(over, dot / 8, dot % 8) != 0 ? over : under;
            u8 number = dot_of(from, dot / 8, dot % 8);
            int apart = 0;

            drawn.dots[dot / 8][dot % 8] =
                number == 0 ? 0 : nearest_colour(&colours[palettes[n] * 16], colours[from.palette * 16 + number], &apart);
            sum += apart;
        }
        if (least < 0 || sum < least) {
            least = sum;
            best = palettes[n];
            *to = drawn;
        }
    }
    return best;
}

/* One cell that shows a cell over another. */
static Cell join(Cell over, Cell under)
{
    unsigned seen = dots_seen(over);
    u32 n = 0;
    Tile drawn;

    if (seen == 0) {
        return under;
    }
    if (seen == 64 || dots_seen(under) == 0) {
        return over;
    }
    while (n < joined_count && !(same_cell(joined[n].over, over) && same_cell(joined[n].under, under))) {
        n++;
    }
    if (n == joined_count) {
        if (joined_count == COUNT(joined)) {
            return over;
        }
        joined[n] = (JoinedTile){ .over = over, .under = under, .palette = draw_joined(over, under, &drawn) };
        tiles_write(&field_map_tiles, JOINED_TILES_FIRST + n, &drawn, 1);
        joined_count++;
    }
    return (Cell){ .tile = (u16)(JOINED_TILES_FIRST + n), .palette = joined[n].palette, .priority = over.priority };
}

/* ---- what stands where ---- */

/* The tiles of both layers at a place; EMPTY for none. */
enum { EMPTY = 0 };
typedef struct Pair { u8 first, second; } Pair;

static u8 tile_on(unsigned map, unsigned layer, int column, int row)
{
    Bytes layout = block(&map_layouts, map_property_records[map].layers[layer].layout);
    u32 at = (u32)(row * COLUMNS + column);

    return at < layout.size ? layout.at[at] : EMPTY;
}

/* The shadows on the sand. By day the keep and its wings cast them, but the wings are moving now. */
static bool is_shadow(u8 tile)
{
    static const u8 shadows[] = { 0x59, 0x5A, 0x5B, 0x6A, 0x6B, 0xDF, 0xFF };

    return memchr(shadows, tile, sizeof shadows) != NULL;
}

static bool is_sand(u8 tile)
{
    static const u8 marks[] = { SAND, 0xDA, 0xDB, 0xDD, 0xDE, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xFC, 0xFD };

    return is_shadow(tile) || memchr(marks, tile, sizeof marks) != NULL;
}

/* The keep and the sand, with the towers that stand by themselves and the tracks of the wings. */
static Pair ground_at(int column, int row)
{
    enum { NO_TILE = 1, SHADOWS_END = 35, SHADOWS_RIGHT = 41 };
    Pair everyday = { tile_on(MAP_EVERYDAY, LAYER_1, column, row), tile_on(MAP_EVERYDAY, LAYER_2, column, row) };
    u8 sand;

    for (unsigned n = 0; n < COUNT(outer_towers); n++) {
        if (inside(&outer_towers[n], column, row)) {
            return everyday;
        }
    }
    if (inside(&keep_top, column, row)) {
        return (Pair){ tile_on(MAP_DIVE, LAYER_1, column, row), tile_on(MAP_DIVE, LAYER_2, column, row) };
    }
    if (row < DIVE_ROWS - 1 && !inside(&keep, column, row)) {
        sand = tile_on(MAP_DIVE, LAYER_2, column, row);
        return (Pair){ sand == NO_TILE ? SAND : sand, EMPTY };
    }
    if (row <= SHADOWS_END && column >= keep.left && column <= SHADOWS_RIGHT && is_shadow(everyday.first)) {
        everyday.first = SAND;
    }
    return everyday;
}

/* A wing's tile, when it has come so many tiles from where layer 1's layout has it. */
static u8 wing_at(unsigned side, int moved, int column, int row, bool with_wall)
{
    column -= moved;
    if (inside(&wings[side], column, row) || (with_wall && inside(&walls[side], column, row))) {
        return tile_on(MAP_DIVE, LAYER_1, column, row);
    }
    return EMPTY;
}

static Cell cell_of(unsigned layer, u8 tile, unsigned corner)
{
    return map_tile_sets[map_properties.tile_sets[layer]].tiles[tile][corner];
}

/* Both layers' tiles as they lie over each other: layer 1's before layer 2's, but for those of the second that stand
   before people when the first's do not. */
static Cell pair_cell(Pair pair, unsigned corner)
{
    Cell first = cell_of(LAYER_1, pair.first, corner), second = cell_of(LAYER_2, pair.second, corner);

    return second.priority > first.priority ? join(second, first) : join(first, second);
}

/* Layer 1: what moves. */
static Cell moving_cell(int column, int row, unsigned corner)
{
    Pair pair;
    u8 wing;

    if (part_shown != DIVE_SINKS) {
        return cell_of(LAYER_1, wing_at(part_shown == DIVE_RIGHT_WING ? RIGHT : LEFT, 0, column, row, true), corner);
    }
    wing = wing_at(LEFT, WAY_IN, column, row, false);
    wing = wing != EMPTY ? wing : wing_at(RIGHT, 0, column, row, false);
    if (wing != EMPTY || !inside(&keep, column, row)) {
        return cell_of(LAYER_1, wing, corner);
    }
    pair = ground_at(column, row);
    pair.first = is_sand(pair.first) ? EMPTY : pair.first;
    pair.second = is_sand(pair.second) ? EMPTY : pair.second;
    return pair_cell(pair, corner);
}

/* Layer 2: what stands still, the other wing with it. */
static Cell still_cell(int column, int row, unsigned corner)
{
    Cell cell;
    u8 wing;

    if (part_shown == DIVE_SINKS) {
        return inside(&keep, column, row) ? cell_of(LAYER_2, SAND, corner)
                                          : pair_cell(ground_at(column, row), corner);
    }
    cell = pair_cell(ground_at(column, row), corner);
    wing = part_shown == DIVE_RIGHT_WING ? wing_at(LEFT, WAY_IN, column, row, false)
                                         : wing_at(RIGHT, WAY_IN, column, row, true);
    if (wing != EMPTY) {
        cell = join(cell_of(LAYER_1, wing, corner), cell);
    }
    if (inside(&corners[LEFT], column, row) || inside(&corners[RIGHT], column, row)) {
        cell.priority = 1;                              /* the wall goes in behind it */
    }
    return cell;
}

/* The cells of one of the dive's tiles. False on any other map. */
bool castle_dive_cells(unsigned layer, u8 column, u8 row, Cell cells[CORNERS])
{
    if (!is_dive() || layer > LAYER_2) {
        return false;
    }
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        cells[corner] = layer == LAYER_1 ? moving_cell(column, row, corner) : still_cell(column, row, corner);
    }
    return true;
}

/* After the frame's scrolling. When the left wing is in, the script puts the piece of the keep there that its next part
   needs, and the castle sinks as soon as layer 1 goes down. In both moments each piece stands on the other layer just
   where it stood. */
void castle_dive_frame(void)
{
    enum { PIECE_ROW = 19, PIECE_COLUMN = 16 };
    DivePart part = DIVE_LEFT_WING;

    if (!is_dive()) {
        return;
    }
    if (pan_speed[LAYER_1].y != 0 || part_shown == DIVE_SINKS) {
        part = DIVE_SINKS;
    } else if (layer_layouts[LAYER_1][PIECE_ROW][PIECE_COLUMN] != EMPTY) {
        part = DIVE_RIGHT_WING;
    }
    if (part != part_shown) {
        if (part_shown == DIVE_OPENS) {     /* the sand's own tiles came only after the map was drawn */
            joined_count = 0;
        }
        part_shown = part;
        MapDrawAllLayers();
    }
}
