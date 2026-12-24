/* map_sides.c: what stands in a wide picture beside a map that is narrower than it.
 *
 * A layer's page has room for 128 tiles across, and a small map needs a few of them. In the others its layers go on,
 * made of the map's own columns, or something that belongs there hangs in front of them. They are only seen: nobody
 * walks there, the camera stops where it did, and the original's screen shows what it always showed.
 */
#include <string.h>

#include "field/field_events.h"
#include "field/field_map.h"

enum { MAP_OPERA_CASTLE = 236, MAP_OPERA_HOUSE = 231 };
enum { PAGE_TILES_ACROSS = PAGE_COLUMNS / 2, FIRST_TILE = 1 };  /* the column before the first tile is never seen */

/* The maps whose sides are filled, each with what does it at its left and at its right. A number of columns are the
   last ones before the edge, seen as in a mirror and to and fro: so few that no house, well or boat is seen twice, and
   where one is enough, that one over and over. OWN is what the layout itself has in the next few, the last of them over
   and over, for further on there are other rooms; and COLUMN_0 its first column, which is before the first one that
   the original shows. */
enum { OWN = 100, CURTAIN, COLUMN_0 };
typedef struct MapSides {
    u16 map;
    u8 left, right;
} MapSides;
static const MapSides map_sides[] = {
    /* the scenery of the opera */
    { MAP_OPERA_CASTLE, CURTAIN, CURTAIN },
    /* houses in the woods and in the hills */
    { 14, 2, 2 }, { 16, 2, 2 }, { 93, 1, 1 }, { 127, 1, 1 }, { 115, 2, 4 }, { 131, 2, 4 }, { 185, 4, 3 },
    { 297, 1, 1 }, { 396, 3, 3 },
    /* fields, rocks, the beach and the cliff by the sea */
    { 159, 5, 4 }, { 170, 5, 4 }, { 166, 4, 4 }, { 177, 3, 2 }, { 318, 3, 2 }, { 229, 3, 3 }, { 389, 2, 2 },
    { 395, 2, 2 }, { 398, 2, 1 }, { 400, 2, 1 }, { 403, 2, 1 }, { 399, 1, 1 },
    { 71, 1, 1 }, { 99, 1, 1 }, { 101, 1, 1 }, { 108, 1, 1 }, { 129, 2, 2 }, { 156, 2, 2 }, { 181, 2, 2 },
    /* the forest of the ghost train, and the dark at both sides of a clearing in it */
    { 130, 2, 2 }, { 133, 2, 2 }, { 134, 4, 4 }, { 216, 1, 1 },
    /* the ship at the quay, with the water before its bow, and the town of ropes */
    { 91, COLUMN_0, 3 }, { 220, COLUMN_0, 3 }, { 122, 4, 4 },
    /* halls, machines and towers */
    { 230, 2, 1 }, { 258, 1, 1 }, { 259, 4, 4 }, { 260, 1, 1 }, { 266, 1, 1 }, { 337, 4, 4 }, { 409, 4, 4 },
    { 264, OWN, OWN }, { 272, OWN, OWN }, { 152, COLUMN_0, 1 }, { 274, OWN, OWN }, { 9, 1, 1 },
    /* caves, and the tower with what is round its foot */
    { 278, 1, 1 }, { 358, 1, 1 }, { 385, 1, 1 }, { 391, 2, 2 }, { 427, 1, 1 }, { 428, 1, 1 }, { 429, 1, 1 },
    { 359, 1, 1 }, { 360, 1, 1 }, { 361, 1, 1 }, { 362, 1, 3 }, { 363, 1, 1 }, { 364, 1, 1 },
    /* the rooms in a tower */
    { 365, 1, 1 }, { 366, 1, 1 }, { 367, 1, 1 }, { 368, 1, 1 }, { 369, 1, 1 }, { 370, 1, 1 },
};
static bool sides_shown;                /* in this frame there is room for them, and the camera stands right */

static const MapSides *sides_of_map(void)
{
    for (unsigned n = 0; n < COUNT(map_sides); n++) {
        if (map_sides[n].map == map_number) {
            return &map_sides[n];
        }
    }
    return NULL;
}

static bool has_curtain(void)
{
    const MapSides *sides = sides_of_map();

    return sides != NULL && sides->left == CURTAIN;
}

bool map_has_sides(void)
{
    return sides_shown && sides_of_map() != NULL;
}

/* A picture of the original's width shows the pages as the original had them. A map without edges goes round in the
   original's screen, and has sides only as long as the camera stands where it would with edges. `dot` is the one in
   the first column that the original shows. */
void map_sides_frame(int dot)
{
    enum { TILE = 16 };
    int round = (map_last_column(LAYER_1) + 1) * TILE;
    bool shown = view.margin > 0 && (map_properties.edges.x != 0 || dot % round == FIRST_TILE * TILE);

    if (shown != sides_shown) {
        sides_shown = shown;
        if (sides_of_map() != NULL) {
            MapDrawAllLayers();
        }
    }
}

/* ---- the opera's curtain ---- */

/* The castle of the opera is a piece of scenery on the stage. The curtain of the opera house hangs at both sides of it,
   before everything else, so that who leaves the stage goes behind it. It is the piece between the curtain's two
   gathered halves: two tiles and the same two turned round make its folds. The hem is three tiles high, and what hangs
   above it goes on straight up from one line of the folds. */
enum { CURTAIN_TILES_FIRST = 704, CURTAIN_COLOURS = 6 };
enum { CURTAIN_ACROSS = 2, HEM_LINES = 3, CURTAIN_ROWS = HEM_LINES + 1 };       /* the folds, then the hem */

void map_sides_load_tiles(void)
{
    enum { FOLDS = 141, HEM = 157, TILES_A_ROW = 16, LINE_OF_FOLDS = 5 };
    const Tile *art = map_graphics[map_property_records[MAP_OPERA_HOUSE].graphics[0]];

    if (!has_curtain()) {
        return;
    }
    for (unsigned across = 0; across < CURTAIN_ACROSS; across++) {
        Tile folds;

        for (unsigned line = 0; line < COUNT(folds.dots); line++) {
            memcpy(folds.dots[line], art[FOLDS + across].dots[LINE_OF_FOLDS], sizeof folds.dots[line]);
        }
        tiles_write(&field_map_tiles, CURTAIN_TILES_FIRST + across, &folds, 1);
    }
    for (unsigned row = 0; row < HEM_LINES; row++) {
        tiles_write(&field_map_tiles, CURTAIN_TILES_FIRST + (row + 1) * CURTAIN_ACROSS, &art[HEM + row * TILES_A_ROW],
                    CURTAIN_ACROSS);
    }
}

/* Its colours are in a palette that the castle has no use for. */
void map_sides_load_colours(void)
{
    enum { COLOURS = 16, FIRST = CURTAIN_COLOURS * COLOURS };
    const u16 *colours = map_palettes[map_property_records[MAP_OPERA_HOUSE].palette];

    if (has_curtain()) {
        memcpy(&field_colours_kept[FIRST], &colours[FIRST], COLOURS * sizeof *colours);
        memcpy(&field_colours[FIRST], &colours[FIRST], COLOURS * sizeof *colours);
    }
}

/* The four cells of the curtain in a column of the page and a row of the map. The hem ends with the last row seen. */
static void curtain_cells(unsigned column, u8 row, Cell cells[CORNERS])
{
    int foot = map_properties.edges.y * 2 - 1;

    for (unsigned corner = 0; corner < CORNERS; corner++) {
        unsigned across = (column % CURTAIN_ACROSS) * 2 + corner % 2;           /* 0 and 1, then turned round */
        int above_foot = foot - (row * 2 + (int)corner / 2);
        bool turned = across >= CURTAIN_ACROSS;
        unsigned line = above_foot >= 0 && above_foot < HEM_LINES ? HEM_LINES - (unsigned)above_foot : 0;

        cells[corner] = (Cell){
            .tile = (u16)(CURTAIN_TILES_FIRST + line * CURTAIN_ACROSS
                          + (turned ? 2 * CURTAIN_ACROSS - 1 - across : across)),
            .palette = CURTAIN_COLOURS, .priority = 1, .hflip = turned
        };
    }
}

/* ---- the page ---- */

/* The column after the last one that the original shows. */
static int end_column(void)
{
    enum { SCREEN_TILES = 15 };

    return (map_properties.edges.x < SCREEN_TILES ? SCREEN_TILES : map_properties.edges.x) + 1;
}

/* The column of the page as one of the map, below 0 left of it. The page goes round half way between the map's ends. */
static int column_on_map(unsigned column)
{
    int middle = (FIRST_TILE + end_column()) / 2;

    return (int)((column - (unsigned)middle + PAGE_TILES_ACROSS / 2) % PAGE_TILES_ACROSS) - PAGE_TILES_ACROSS / 2
           + middle;
}

/* Whether a layer keeps its place on the first one, so that it goes on beside the map as that does. */
static bool goes_with_map(unsigned layer)
{
    enum { AS_FAST = 16 };
    const LayerMovement *movement;

    if (layer == LAYER_1) {
        return true;
    }
    movement = &layer_movements[map_properties.movement][layer - LAYER_2];
    return movement->share_x == AS_FAST && movement->pan_x == 0 && map_properties.layers[layer].start.x == 0;
}

/* The pictures of the far distance that end within their layout, where the original's screen never came: the mountains
   go on after so many columns as they began, and the desert's end is a mirror. Beyond are empty columns. A layer that
   starts from its first column shows them in the original's screen too, and keeps them. */
static PageColumn far_column(unsigned layer, u8 column)
{
    static const struct { u16 layout; u8 first, last, again; } pictures[] = {
        { 43, 1, 30, 20 }, { 173, 5, 22, 0 }
    };
    PageColumn from = { .column = column };

    for (unsigned n = 0; n < COUNT(pictures); n++) {
        int first = pictures[n].first, last = pictures[n].last, again = pictures[n].again;

        if (map_properties.layers[layer].layout != pictures[n].layout
            || map_properties.layers[layer].start.x == 0 || (column >= first && column <= last)) {
            continue;
        }
        from.side = SIDE_COLUMN;
        from.turned = again == 0;
        if (column < first) {
            from.column = (u8)(again != 0 ? column + again : 2 * first - 1 - column);
        } else {
            from.column = (u8)(again != 0 ? column - again : 2 * last + 1 - column);
        }
    }
    return from;
}

PageColumn map_page_column(unsigned layer, unsigned column)
{
    PageColumn from = { .column = (u8)column & map_last_column(layer) };
    enum { FEW = 3 };
    const MapSides *sides = sides_of_map();
    int place, past, how;
    bool left;

    if (!map_has_sides()) {
        return from;
    }
    if (!goes_with_map(layer)) {
        return far_column(layer, from.column);
    }
    place = column_on_map(column);
    left = place < FIRST_TILE;
    if (!left && place < end_column()) {
        return from;
    }
    how = left ? sides->left : sides->right;
    if (how == CURTAIN) {
        from.side = layer == LAYER_1 ? SIDE_CURTAIN : SIDE_NONE;
    } else if (how == COLUMN_0) {
        from.side = SIDE_COLUMN;
        from.column = 0;
    } else if (how == OWN) {
        past = left ? FIRST_TILE - FEW : end_column() + FEW - 1;
        from.side = SIDE_COLUMN;
        from.column = (u8)(left == (place > past) ? place : past) & map_last_column(layer);
    } else {
        past = left ? FIRST_TILE - 1 - place : place - end_column();
        from.side = SIDE_COLUMN;
        from.turned = past / how % 2 == 0;
        past = from.turned ? past % how : how - 1 - past % how;
        from.column = (u8)(left ? FIRST_TILE + past : end_column() - 1 - past) & map_last_column(layer);
    }
    return from;
}

/* The cells that a layer's page has in one of its columns of tiles. */
void map_page_cells(unsigned layer, unsigned column, u8 row, Cell cells[CORNERS])
{
    PageColumn from = map_page_column(layer, column);
    Cell own[CORNERS];

    if (from.side == SIDE_CURTAIN) {
        curtain_cells(column, row, cells);
        return;
    }
    MapTileCells(layer, from.column, row, own);
    for (unsigned corner = 0; corner < CORNERS; corner++) {
        cells[corner] = own[from.turned ? corner ^ 1 : corner];
        cells[corner].hflip ^= from.turned;
    }
}
