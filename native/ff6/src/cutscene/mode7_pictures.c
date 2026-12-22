/* mode7_pictures.c: the two pictures that are drawn at a size of their own: the march's ground and the picture that
   shrinks. */
#include "cutscene/scenes.h"

TileSet march_ground_tiles = TILES(256, MARCH_GROUND_TILES);
TileMap march_ground_map = MAP(MARCH_GROUND_SIDE, MARCH_GROUND_SIDE);
TileSet shrink_tiles = TILES(256, 256);
TileMap shrink_map = MAP(MARCH_GROUND_SIDE, MARCH_GROUND_SIDE);

/*
 * @routine F0:61FF CutsceneGroundLoad
 * WHAT IT DOES: Puts up the march's ground, then the rest of the march's art.
 */
void CutsceneGroundLoad(void)
{
    CutsceneMarchGraphics();
    tiles_write(&march_ground_tiles, 0, march_ground_art, MARCH_GROUND_TILES);
    CutsceneMapCopy(&march_ground_map, 0, 0, MARCH_GROUND_SIDE, MARCH_GROUND_SIDE, march_ground_cells[0]);
    picture.mode7.tiles = &march_ground_tiles;
    picture.mode7.map = &march_ground_map;
}

/*
 * @routine F0:6BE5 CutsceneShrinkLoad
 * @routine F0:6C3D CutsceneShrinkLayMap
 * WHAT IT DOES: Puts up the picture that shrinks: 32 tiles across and 10 down in the upper left corner of an empty
 * map.
 */
void CutsceneShrinkLoad(void)
{
    tiles_write(&shrink_tiles, 0, shrink_art, SHRINK_TILES);
    CutsceneMapCopy(&shrink_map, 0, 0, SCENE_MAP_SIDE, SHRINK_ROWS, shrink_cells[0]);
    picture.mode7.tiles = &shrink_tiles;
    picture.mode7.map = &shrink_map;
}
