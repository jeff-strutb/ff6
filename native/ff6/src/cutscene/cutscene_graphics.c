/* cutscene_graphics.c: the art and maps of the title, and of the march but for its ground. */
#include <string.h>

#include "cutscene/scenes.h"

/* A map is as wide as what it goes round at: the waves show what lies beside the screen. */
TileSet title_scene_tiles = TILES(16, TITLE_TILES);
TileMap title_scene_map = MAP(TITLE_MAP_SIDE, TITLE_MAP_SIDE);
TileSet title_far_tiles = TILES(16, TITLE_FAR_TILES);
TileMap title_far_map = MAP(64, 32);
TileSet title_near_tiles = TILES(4, TITLE_NEAR_TILES);
TileMap title_near_map = MAP(64, 32);
TileSet title_sprite_tiles = TILES(16, 512);

TileSet march_sky_tiles = TILES(16, MARCH_SKY_TILES);
TileMap march_sky_map = MAP(SCENE_MAP_SIDE, SCENE_MAP_SIDE);
TileSet march_sprite_tiles = TILES(16, 512);
TileSet credits_tiles = TILES(4, CREDITS_TILES);
TileMap credits_map = MAP(SCENE_MAP_SIDE, SCENE_MAP_SIDE);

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

/*
 * @routine F0:78FA CutsceneTitleGraphics
 * WHAT IT DOES: Puts up all art and maps of the title scene. The first layer's map is four screens: the sky the scene
 * begins with, the logo beside it, more sky under it, and one dark tile all over. The two layers that wave behind the
 * logo have cells in a band of rows alone.
 */
void CutsceneTitleGraphics(void)
{
    enum { WAVE_ROW = 8 };

    tiles_write(&title_scene_tiles, 0, title_picture_tiles, TITLE_TILES);
    CutsceneMapCopy(&title_scene_map, 0, 0, TITLE_MAP_SIDE, TITLE_MAP_SIDE, title_picture_map[0]);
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
 * its rows past the 27th never come into view.
 */
void CutsceneMarchGraphics(void)
{
    tiles_write(&march_sky_tiles, 0, march_sky_art, MARCH_SKY_TILES);
    CutsceneMapCopy(&march_sky_map, 0, 0, SCENE_MAP_SIDE, MARCH_SKY_ROWS, march_sky_cells[0]);
    tiles_write(&march_sprite_tiles, 0, march_sprite_art, MARCH_SPRITE_TILES);
    tiles_write(&credits_tiles, 0, credits_art, CREDITS_TILES);

    picture.layer[LAYER_2].tiles = &march_sky_tiles;
    picture.layer[LAYER_2].map = &march_sky_map;
    picture.layer[LAYER_3].tiles = &credits_tiles;
    picture.layer[LAYER_3].map = &credits_map;
    picture.sprite_tiles = &march_sprite_tiles;
}
