/* title_sides.c: what is beside the title's sky, and beside the sky of the march, in a wide picture.
 *
 * The title's clouds are few, and its artists had them come again further down, turned or upside down. The sides are
 * made in the same way: each cloud that the screen's edge cut off goes on as it does elsewhere in the sky, and beside
 * them there are others. The bright band over the horizon goes on without its brightest place coming a third time. The
 * cliff at the left has a long slope behind it, and the hill at the right one that goes down and up again; the town is
 * there once. The march is under the same hills.
 *
 * All in dots of the title's sky, its three pieces one under the other.
 */
#include <string.h>

#include "cutscene/scenes.h"
#include "video/scenery.h"

enum { SIDE_ROWS = TITLE_MAP_SIDE + MARCH_SKY_ROWS };    /* the title shows no more of the last piece */

/* { kind, turned, upside_down, out, top, wide, high, from_x, from_y } */
static const SceneryPiece sky_left[] = {
    { PIECE_JOINED, 0, 0, -2, 0, 240, 64, 239, 0 }, { PIECE_JOINED, 0, 0, -2, 56, 44, 62, 169, 56 },
    { PIECE_JOINED, 0, 0, 30, 56, 44, 62, 137, 56 }, { PIECE_JOINED, 0, 0, 62, 56, 44, 62, 191, 56 },
    { PIECE_JOINED, 0, 0, 94, 56, 44, 62, 127, 56 }, { PIECE_JOINED, 0, 0, 126, 56, 44, 62, 181, 56 },
    { PIECE_JOINED, 0, 0, 158, 56, 44, 62, 149, 56 }, { PIECE_JOINED, 0, 0, 190, 56, 44, 62, 193, 56 },
    { PIECE_JOINED, 0, 0, 222, 56, 44, 62, 129, 56 }, { PIECE_JOINED, 0, 0, -2, 106, 60, 44, 129, 118 },
    { PIECE_JOINED, 1, 0, -2, 138, 60, 44, 172, 163 }, { PIECE_JOINED, 1, 0, -2, 170, 60, 26, 150, 135 },
    { PIECE_JOINED, 0, 0, 46, 106, 60, 90, 73, 130 }, { PIECE_JOINED, 0, 0, 94, 106, 60, 90, 175, 115 },
    { PIECE_JOINED, 0, 0, 142, 106, 60, 90, 255, 106 }, { PIECE_JOINED, 0, 0, 190, 106, 60, 90, 119, 114 },
    { PIECE_JOINED, 1, 1, -2, 184, 52, 44, 150, 308 }, { PIECE_JOINED, 1, 0, -2, 216, 52, 44, 38, 288 },
    { PIECE_JOINED, 0, 0, -2, 248, 52, 44, 153, 216 }, { PIECE_JOINED, 1, 1, -2, 280, 52, 44, 202, 489 },
    { PIECE_JOINED, 0, 0, -2, 312, 52, 44, 211, 438 }, { PIECE_JOINED, 1, 1, -2, 344, 52, 44, 204, 300 },
    { PIECE_JOINED, 1, 1, -2, 376, 52, 44, 204, 332 }, { PIECE_JOINED, 1, 0, -2, 408, 52, 44, 182, 372 },
    { PIECE_JOINED, 0, 0, -2, 440, 52, 44, 105, 216 }, { PIECE_JOINED, 0, 0, -2, 472, 52, 44, 177, 230 },
    { PIECE_JOINED, 0, 0, -2, 504, 52, 44, 137, 480 }, { PIECE_JOINED, 0, 0, -2, 536, 52, 24, 207, 348 },
    { PIECE_JOINED, 1, 0, -2, 212, 70, 62, 38, 284 }, { PIECE_JOINED, 0, 0, -2, 494, 40, 40, 157, 291 },
    { PIECE_JOINED, 0, 1, 38, 184, 80, 80, 165, 384 }, { PIECE_JOINED, 1, 0, 38, 252, 80, 80, 10, 350 },
    { PIECE_JOINED, 1, 1, 38, 320, 80, 80, 126, 479 }, { PIECE_JOINED, 0, 0, 38, 388, 80, 80, 183, 327 },
    { PIECE_JOINED, 1, 1, 38, 456, 80, 80, 176, 413 }, { PIECE_JOINED, 1, 1, 38, 524, 80, 36, 176, 389 },
    { PIECE_JOINED, 0, 0, 106, 184, 80, 80, 255, 224 }, { PIECE_JOINED, 0, 0, 106, 252, 80, 80, 255, 292 },
    { PIECE_JOINED, 0, 0, 106, 320, 80, 80, 115, 479 }, { PIECE_JOINED, 0, 0, 106, 388, 80, 80, 97, 207 },
    { PIECE_JOINED, 1, 0, 106, 456, 80, 80, 52, 355 }, { PIECE_JOINED, 1, 0, 106, 524, 80, 36, 52, 423 },
    { PIECE_JOINED, 0, 1, 174, 184, 80, 80, 175, 246 }, { PIECE_JOINED, 1, 1, 174, 252, 80, 80, 154, 368 },
    { PIECE_JOINED, 1, 1, 174, 320, 80, 80, 148, 480 }, { PIECE_JOINED, 1, 0, 174, 388, 80, 80, 10, 279 },
    { PIECE_JOINED, 0, 0, 174, 456, 80, 80, 207, 403 }, { PIECE_JOINED, 0, 1, 174, 524, 80, 36, 79, 523 },
    { PIECE_JOINED, 0, 0, -2, 544, 80, 104, 253, 544 }, { PIECE_JOINED, 0, 0, 66, 544, 90, 104, 195, 546 },
    { PIECE_JOINED, 0, 0, 144, 544, 90, 104, 117, 546 }, { PIECE_JOINED, 0, 0, 222, 544, 90, 104, 167, 546 },
    { PIECE_SET, 0, 0, 77, 472, 34, 44, 35, 395 }, { PIECE_SET, 0, 0, 44, 538, 28, 18, 35, 420 },
};
static const SceneryPiece sky_right[] = {
    { PIECE_JOINED, 0, 0, -2, 0, 240, 64, 10, 0 }, { PIECE_JOINED, 0, 0, -2, 56, 44, 62, 96, 56 },
    { PIECE_JOINED, 0, 0, 30, 56, 44, 62, 128, 56 }, { PIECE_JOINED, 0, 0, 62, 56, 44, 62, 84, 56 },
    { PIECE_JOINED, 0, 0, 94, 56, 44, 62, 150, 56 }, { PIECE_JOINED, 0, 0, 126, 56, 44, 62, 110, 56 },
    { PIECE_JOINED, 0, 0, 158, 56, 44, 62, 142, 56 }, { PIECE_JOINED, 0, 0, 190, 56, 44, 62, 84, 56 },
    { PIECE_JOINED, 0, 0, 222, 56, 44, 62, 116, 56 }, { PIECE_JOINED, 0, 0, -2, 106, 60, 44, 18, 106 },
    { PIECE_JOINED, 1, 0, -2, 138, 60, 44, 59, 158 }, { PIECE_JOINED, 0, 0, -2, 170, 60, 26, 98, 154 },
    { PIECE_JOINED, 0, 0, 46, 106, 60, 90, 162, 127 }, { PIECE_JOINED, 0, 0, 94, 106, 60, 90, 56, 130 },
    { PIECE_JOINED, 0, 0, 142, 106, 60, 90, 112, 115 }, { PIECE_JOINED, 0, 0, 190, 106, 60, 90, 196, 130 },
    { PIECE_JOINED, 1, 1, -2, 184, 52, 44, 51, 372 }, { PIECE_JOINED, 1, 1, -2, 216, 52, 44, 225, 404 },
    { PIECE_JOINED, 1, 1, -2, 248, 52, 44, 225, 372 }, { PIECE_JOINED, 1, 1, -2, 280, 52, 44, 69, 515 },
    { PIECE_JOINED, 0, 0, -2, 312, 52, 44, 70, 516 }, { PIECE_JOINED, 1, 0, -2, 344, 52, 44, 51, 199 },
    { PIECE_JOINED, 1, 0, -2, 376, 52, 44, 51, 404 }, { PIECE_JOINED, 0, 1, -2, 408, 52, 44, 62, 396 },
    { PIECE_JOINED, 1, 0, -2, 440, 52, 44, 183, 231 }, { PIECE_JOINED, 1, 0, -2, 472, 52, 44, 77, 251 },
    { PIECE_JOINED, 0, 0, -2, 504, 52, 44, 74, 244 }, { PIECE_JOINED, 0, 0, -2, 536, 52, 24, 74, 276 },
    { PIECE_JOINED, 1, 1, -2, 366, 70, 70, 225, 228 }, { PIECE_JOINED, 1, 0, -2, 436, 60, 48, 183, 227 },
    { PIECE_JOINED, 0, 1, 38, 184, 80, 80, 86, 349 }, { PIECE_JOINED, 1, 1, 38, 252, 80, 80, 221, 452 },
    { PIECE_JOINED, 1, 1, 38, 320, 80, 80, 79, 294 }, { PIECE_JOINED, 0, 1, 38, 388, 80, 80, 102, 380 },
    { PIECE_JOINED, 1, 1, 38, 456, 80, 80, 241, 294 }, { PIECE_JOINED, 0, 1, 38, 524, 80, 36, 78, 472 },
    { PIECE_JOINED, 0, 0, 106, 184, 80, 80, 54, 203 }, { PIECE_JOINED, 0, 0, 106, 252, 80, 80, 78, 291 },
    { PIECE_JOINED, 0, 0, 106, 320, 80, 80, 66, 480 }, { PIECE_JOINED, 1, 0, 106, 388, 80, 80, 255, 480 },
    { PIECE_JOINED, 1, 0, 106, 456, 80, 80, 79, 341 }, { PIECE_JOINED, 0, 0, 106, 524, 80, 36, 0, 510 },
    { PIECE_JOINED, 0, 1, 174, 184, 80, 80, 162, 294 }, { PIECE_JOINED, 0, 0, 174, 252, 80, 80, 92, 426 },
    { PIECE_JOINED, 1, 1, 174, 320, 80, 80, 95, 176 }, { PIECE_JOINED, 1, 0, 174, 388, 80, 80, 187, 480 },
    { PIECE_JOINED, 1, 0, 174, 456, 80, 80, 165, 304 }, { PIECE_JOINED, 0, 1, 174, 524, 80, 36, 0, 447 },
    { PIECE_JOINED, 0, 0, -2, 544, 64, 104, 64, 543 }, { PIECE_JOINED, 0, 0, 50, 544, 90, 104, 120, 547 },
    { PIECE_JOINED, 0, 0, 128, 544, 90, 104, 2, 549 }, { PIECE_JOINED, 0, 0, 206, 544, 90, 104, 80, 549 },
    { PIECE_OVER, 0, 1, 2, 436, 76, 52, 116, 186 },
};
static const SceneryPiece hills_left[] = {
    { PIECE_JOINED, 0, 0, -2, 636, 130, 92, 242, 636 }, { PIECE_JOINED, 0, 0, 116, 636, 60, 92, 255, 633 },
    { PIECE_JOINED, 0, 0, 164, 636, 60, 92, 197, 636 }, { PIECE_JOINED, 0, 0, 212, 636, 60, 92, 253, 636 },
};
static const SceneryPiece hills_right[] = {
    { PIECE_JOINED, 1, 0, -2, 636, 110, 92, 236, 636 }, { PIECE_JOINED, 1, 0, 36, 636, 52, 83, 150, 645 },
    { PIECE_JOINED, 0, 0, 76, 636, 60, 92, 196, 626 }, { PIECE_JOINED, 0, 0, 124, 636, 60, 92, 178, 626 },
    { PIECE_JOINED, 0, 0, 172, 636, 60, 92, 196, 635 }, { PIECE_JOINED, 0, 0, 220, 636, 60, 92, 128, 627 },
};

/* The colours that the clouds and the hills have when they are not lit up: by these the pieces are fitted together. */
static const u16 *sky_colours(void)
{
    static const struct { u8 row; CutscenePalette colours; } rows[] = {
        { 2, COLOURS_CLOUDS }, { 3, COLOURS_CLOUDS }, { 5, COLOURS_CLOUDS_5 }, { 6, COLOURS_CLOUDS_6 },
        { FLICKER_ROW, COLOURS_FLICKER_1 }
    };
    static u16 colours[256];

    for (unsigned n = 0; n < COUNT(rows); n++) {
        memcpy(&colours[rows[n].row * SCENE_COLOURS], cutscene_palettes[rows[n].colours],
               sizeof cutscene_palettes[0]);
    }
    return colours;
}

static bool of_one_colour(const Tile *tile)
{
    for (unsigned n = 1; n < sizeof *tile; n++) {
        if (tile->dots[n / 8][n % 8] != tile->dots[0][0]) {
            return false;
        }
    }
    return true;
}

/* Puts a side that was composed into a map, with tiles of its own from `*next` on. Cells of one colour share a tile.
   The side is there once more where the map has room: only a picture of four screens would show it. */
static void put_side(TileMap *map, TileSet *tiles, u32 *next, ScenerySide side, int first, int rows)
{
    int beside = (SKY_COLUMNS - SCENE_MAP_SIDE) / 2;
    u32 plain[16] = { 0 };

    for (int row = first; row < rows; row++) {
        for (int past = 0; past < TITLE_SIDE_COLUMNS; past++) {
            Tile tile;
            Cell cell = { .palette = scenery_tile(row, past, &tile) };
            u32 *place = of_one_colour(&tile) ? &plain[tile.dots[0][0]] : NULL;

            if (place != NULL && *place != 0) {
                cell.tile = (u16)*place;
            } else if (*next < tiles->count) {
                cell.tile = (u16)*next;
                tiles_write(tiles, (*next)++, &tile, 1);
                if (place != NULL) {
                    *place = cell.tile;
                }
            }
            for (int at = past; at < beside; at += TITLE_SIDE_COLUMNS) {
                *map_at(map, side == SCENERY_LEFT ? map->width - 1u - (u32)at : SCENE_MAP_SIDE + (u32)at, (u32)row) =
                    cell;
            }
        }
    }
    map_changed(map, 0, (u32)rows);
}

void title_sides_put(void)
{
    SceneryArt *art = scenery_art(SCENE_MAP_SIDE, SIDE_ROWS, sky_colours());
    u32 next = TITLE_TILES;

    for (int row = 0; row < SIDE_ROWS; row++) {
        const Cell *cells = row < TITLE_MAP_SIDE ? title_picture_map[row] : title_next_rows[row - TITLE_MAP_SIDE];

        for (int column = 0; column < SCENE_MAP_SIDE; column++) {
            scenery_art_cell(row, column, cells[column], &title_picture_tiles[cells[column].tile]);
        }
    }
    scenery_compose(art, SCENERY_LEFT, sky_left, COUNT(sky_left), TITLE_SIDE_COLUMNS, SIDE_ROWS);
    scenery_compose_more(hills_left, COUNT(hills_left), 0);
    put_side(&title_scene_map, &title_scene_tiles, &next, SCENERY_LEFT, 0, SIDE_ROWS);
    scenery_compose(art, SCENERY_RIGHT, sky_right, COUNT(sky_right), TITLE_SIDE_COLUMNS, SIDE_ROWS);
    scenery_compose_more(hills_right, COUNT(hills_right), 0);
    put_side(&title_scene_map, &title_scene_tiles, &next, SCENERY_RIGHT, 0, SIDE_ROWS);
}

/* The march's sky has the hills' rows where they are in the last of the title's three pieces. */
void march_sides_put(void)
{
    enum { TITLE_ROWS_ABOVE = TITLE_MAP_SIDE * 8, HILLS_ROW = 17 };    /* over them it is of one colour */
    SceneryArt *art = scenery_art(SCENE_MAP_SIDE, MARCH_SKY_ROWS, sky_colours());
    u32 next = MARCH_SKY_TILES;

    for (int row = 0; row < MARCH_SKY_ROWS; row++) {
        for (int column = 0; column < SCENE_MAP_SIDE; column++) {
            Cell cell = march_sky_cells[row][column];

            scenery_art_cell(row, column, cell, &march_sky_art[cell.tile]);
        }
    }
    scenery_compose(art, SCENERY_LEFT, NULL, 0, TITLE_SIDE_COLUMNS, MARCH_SKY_ROWS);
    scenery_compose_more(hills_left, COUNT(hills_left), -TITLE_ROWS_ABOVE);
    put_side(&march_sky_map, &march_sky_tiles, &next, SCENERY_LEFT, HILLS_ROW, MARCH_SKY_ROWS);
    scenery_compose(art, SCENERY_RIGHT, NULL, 0, TITLE_SIDE_COLUMNS, MARCH_SKY_ROWS);
    scenery_compose_more(hills_right, COUNT(hills_right), -TITLE_ROWS_ABOVE);
    put_side(&march_sky_map, &march_sky_tiles, &next, SCENERY_RIGHT, HILLS_ROW, MARCH_SKY_ROWS);
}
