/* cutscene_graphics.c: the art and maps of the title, and of the march but for its ground. */
#include <string.h>

#include "cutscene/scenes.h"

/* A map is larger than its art for what a wide or a tall picture shows round the screen (scenes.h). */
TileSet title_scene_tiles = TILES(16, TITLE_TILES + TITLE_SIDE_TILES);
TileMap title_scene_map = SCENE_MAP(TITLE_COLUMNS, TALL_ROWS, ALL_PALETTES);
TileSet title_far_tiles = TILES(16, TITLE_FAR_TILES);
TileMap title_far_map = SCENE_MAP(64, TALL_ROWS, ALL_PALETTES);
TileSet title_near_tiles = TILES(4, TITLE_NEAR_TILES);
TileMap title_near_map = SCENE_MAP(64, TALL_ROWS, ALL_PALETTES);
TileSet title_sprite_tiles = TILES(16, 512);

TileSet march_sky_tiles = TILES(16, MARCH_SKY_TILES + MARCH_SIDE_TILES);
TileMap march_sky_map = SCENE_MAP(SKY_COLUMNS, TALL_ROWS, ALL_PALETTES);
TileSet march_sprite_tiles = TILES(16, 512);
TileSet credits_tiles = TILES(4, CREDITS_TILES);
TileMap credits_map = MAP(SKY_COLUMNS, TALL_ROWS);

/*
 * @routine F0:7A18 CutsceneVideoCopy
 * WHAT IT DOES: Copies a rectangle of cells, row by row, into a map.
 */
void CutsceneMapCopy(TileMap *map, u32 x, u32 y, u32 width, u32 height, const Cell *cells)
{
    for (u32 row = 0; row < height; row++) {
        memcpy(map_at(map, x, y + row), &cells[row * width], width * sizeof *cells);
    }
    map_changed(map, y, height);
}

/* Copies rows of a sky, one screen wide, and at both sides of it their mirror images and the sky once more. That does
   for rows of one colour; the others are made anew (title_sides.c). */
void CutsceneSkyCopy(TileMap *map, u32 y, u32 height, const Cell (*cells)[SCENE_MAP_SIDE])
{
    for (u32 row = 0; row < height; row++) {
        for (u32 column = 0; column < SKY_COLUMNS; column++) {
            bool mirrored = (column / SCENE_MAP_SIDE) % 2 != 0;
            u32 from = column % SCENE_MAP_SIDE;
            Cell cell = cells[row][mirrored ? SCENE_MAP_SIDE - 1 - from : from];

            cell.hflip ^= mirrored;
            /* the last two screens stand left of the first, where the map goes round */
            *map_at(map, column < SKY_COLUMNS / 2 ? column : map->width - SKY_COLUMNS + column, y + row) = cell;
        }
    }
    map_changed(map, y, height);
}

/* The title's sky: its three pieces, one under the other as the clouds roll by them. Under the last there is the plain
   sky that it ends in, and over the first its mirror image, which the map comes to where it goes round. */
static void lay_title_sky(void)
{
    enum { NEXT_FROM = TITLE_MAP_SIDE, PLAIN_FROM = NEXT_FROM + TITLE_NEXT_ROWS, MIRROR_ROWS = SCENE_MAP_SIDE };

    CutsceneSkyCopy(&title_scene_map, NEXT_FROM, TITLE_NEXT_ROWS, title_next_rows);
    for (u32 row = PLAIN_FROM; row < TALL_ROWS - MIRROR_ROWS; row++) {
        CutsceneSkyCopy(&title_scene_map, row, 1, &title_next_rows[TITLE_NEXT_ROWS - 1]);
    }
    for (u32 row = 0; row < MIRROR_ROWS; row++) {
        Cell sky[1][SCENE_MAP_SIDE];

        for (u32 column = 0; column < SCENE_MAP_SIDE; column++) {
            sky[0][column] = title_picture_map[row][column];
            sky[0][column].vflip = !sky[0][column].vflip;
        }
        CutsceneSkyCopy(&title_scene_map, TALL_ROWS - 1 - row, 1, (const Cell (*)[SCENE_MAP_SIDE])sky);
    }
}

/* The title's first layer: the sky at the map's beginning, the logo further on with its ground all round it. What a tall
   picture shows over the logo is at the map's end, where it goes round. */
static void lay_title_map(void)
{
    enum { ROOM = 32 };                 /* columns beside the logo */
    const Cell *ground = &title_picture_map[0][SCENE_MAP_SIDE];

    for (u32 row = 0; row < TITLE_MAP_SIDE; row++) {
        const Cell *from = title_picture_map[row];
        const Cell *logo = &from[SCENE_MAP_SIDE];
        Cell sky[1][SCENE_MAP_SIDE];

        memcpy(sky[0], from, sizeof sky);
        CutsceneSkyCopy(&title_scene_map, row, 1, (const Cell (*)[SCENE_MAP_SIDE])sky);
        for (u32 column = 0; column < ROOM; column++) {
            *map_at(&title_scene_map, TITLE_LOGO_COLUMN - ROOM + column, row) = logo[0];
            *map_at(&title_scene_map, TITLE_LOGO_COLUMN + column, row) = logo[column];
            *map_at(&title_scene_map, TITLE_LOGO_COLUMN + SCENE_MAP_SIDE + column, row) = logo[SCENE_MAP_SIDE - 1];
        }
    }
    map_changed(&title_scene_map, 0, TITLE_MAP_SIDE);
    map_fill(&title_scene_map, TITLE_LOGO_COLUMN - ROOM, TITLE_MAP_SIDE, ROOM + SCENE_MAP_SIDE + ROOM,
             TALL_ROWS - TITLE_MAP_SIDE, *ground);
    lay_title_sky();
}

/*
 * @routine F0:78FA CutsceneTitleGraphics
 * WHAT IT DOES: Puts up all art and maps of the title scene. The first layer's map is made of screens: the sky the
 * scene begins with, the logo beside it, more sky under the first, and one dark tile all over under the logo. The two
 * layers that wave behind the logo have cells in a band of rows alone.
 */
void CutsceneTitleGraphics(void)
{
    enum { WAVE_ROW = 8 };

    tiles_write(&title_scene_tiles, 0, title_picture_tiles, TITLE_TILES);
    lay_title_map();
    title_sides_put();
    tiles_write(&title_far_tiles, 0, title_far_art, TITLE_FAR_TILES);
    CutsceneMapCopy(&title_far_map, 0, WAVE_ROW, SCENE_MAP_SIDE, TITLE_WAVE_ROWS, title_far_cells[0]);
    tiles_write(&title_near_tiles, 0, title_near_art, TITLE_NEAR_TILES);
    CutsceneMapCopy(&title_near_map, 0, WAVE_ROW, SCENE_MAP_SIDE, TITLE_WAVE_ROWS, title_near_cells[0]);
    tiles_write(&title_sprite_tiles, 0, title_sprite_art, TITLE_SPRITE_TILES);

    picture.layer[LAYER_1].tiles = &title_scene_tiles;
    picture.layer[LAYER_1].map = &title_scene_map;
    picture.layer[LAYER_2].tiles = &title_far_tiles;
    picture.layer[LAYER_2].map = &title_far_map;
    picture.layer[LAYER_3].tiles = &title_near_tiles;
    picture.layer[LAYER_3].map = &title_near_map;
    picture.sprite_tiles = &title_sprite_tiles;
}

/*
 * @routine F0:7AA8 CutsceneMarchGraphics
 * @routine F0:7B2A CutsceneMapTopFill
 * WHAT IT DOES: Puts up the march's sky, its sprites and the credits' letters. The sky's upper 17 rows are one tile;
 * so are those that a tall picture shows over them, where the map goes round.
 */
void CutsceneMarchGraphics(void)
{
    tiles_write(&march_sky_tiles, 0, march_sky_art, MARCH_SKY_TILES);
    CutsceneSkyCopy(&march_sky_map, 0, MARCH_SKY_ROWS, march_sky_cells);
    for (u32 row = MARCH_SKY_ROWS; row < TALL_ROWS; row++) {
        CutsceneSkyCopy(&march_sky_map, row, 1, &march_sky_cells[0]);
    }
    march_sides_put();
    tiles_write(&march_sprite_tiles, 0, march_sprite_art, MARCH_SPRITE_TILES);
    tiles_write(&credits_tiles, 0, credits_art, CREDITS_TILES);

    picture.layer[LAYER_2].tiles = &march_sky_tiles;
    picture.layer[LAYER_2].map = &march_sky_map;
    picture.layer[LAYER_3].tiles = &credits_tiles;
    picture.layer[LAYER_3].map = &credits_map;
    picture.sprite_tiles = &march_sprite_tiles;
}
