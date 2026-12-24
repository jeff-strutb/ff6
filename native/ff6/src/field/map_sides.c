/* map_sides.c: what stands in a wide picture beside a map that is narrower than it.
 *
 * A layer's page has room for 128 tiles across, and a small map with edges needs a few of them. In the others its
 * layers go on, made of the map's own columns, or something that belongs there hangs in front of them. They are only
 * seen: nobody walks there, the camera stops where it did, and the original's screen shows what it always showed.
 */
#include <string.h>

#include "field/field_events.h"
#include "field/field_map.h"

enum { MAP_OPERA_CASTLE = 236, MAP_OPERA_HOUSE = 231 };
enum { PAGE_TILES_ACROSS = PAGE_COLUMNS / 2, FIRST_TILE = 1 };  /* the column before the first tile is never seen */

/* The maps whose sides are filled, each with what does it. */
typedef struct MapSides {
    u16 map;
    SideKind kind;
} MapSides;
static const MapSides map_sides[] = {
    { MAP_OPERA_CASTLE, SIDE_CURTAIN },
};

static const MapSides *sides_of_map(void)
{
    for (unsigned n = 0; n < COUNT(map_sides); n++) {
        if (map_sides[n].map == map_number) {
            return &map_sides[n];
        }
    }
    return NULL;
}

bool map_has_sides(void)
{
    return sides_of_map() != NULL;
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
    const MapSides *sides = sides_of_map();
    const Tile *art = map_graphics[map_property_records[MAP_OPERA_HOUSE].graphics[0]];

    if (sides == NULL || sides->kind != SIDE_CURTAIN) {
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
    const MapSides *sides = sides_of_map();
    const u16 *colours = map_palettes[map_property_records[MAP_OPERA_HOUSE].palette];

    if (sides != NULL && sides->kind == SIDE_CURTAIN) {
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

/* The column of the page as one of the map, below 0 left of it. The page goes round half way between the map's ends. */
static int column_on_map(unsigned column)
{
    int middle = (FIRST_TILE + map_properties.edges.x) / 2;

    return (int)((column - (unsigned)middle + PAGE_TILES_ACROSS / 2) % PAGE_TILES_ACROSS) - PAGE_TILES_ACROSS / 2
           + middle;
}

PageColumn map_page_column(unsigned layer, unsigned column)
{
    PageColumn from = { .column = (u8)column & map_last_column(layer) };
    const MapSides *sides = sides_of_map();
    int place;

    if (sides == NULL || layer != LAYER_1) {
        return from;
    }
    place = column_on_map(column);
    if (place < FIRST_TILE || place > map_properties.edges.x) {
        from.side = sides->kind;
    }
    return from;
}

/* The cells that a layer's page has in one of its columns of tiles. */
void map_page_cells(unsigned layer, unsigned column, u8 row, Cell cells[CORNERS])
{
    PageColumn from = map_page_column(layer, column);

    if (from.side == SIDE_CURTAIN) {
        curtain_cells(column, row, cells);
    } else {
        MapTileCells(layer, from.column, row, cells);
    }
}
