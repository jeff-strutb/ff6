/* The world map's tile sets and maps, and what is put into them when a view of it is loaded. */
#include "world/world_ground.h"

#include <string.h>

enum { SKY_TILES = 256, SPRITE_TILES = 512, SKY_PAGE = 32 };

TileSet world_ground_tiles = TILES(256, 256);
TileMap world_ground_map = MAP(GROUND_CELLS, GROUND_CELLS);
TileSet world_sky_tiles = TILES(16, SKY_TILES);
TileMap world_sky_map = SCENE_MAP(2 * SKY_PAGE, SKY_PAGE, ALL_PALETTES);
TileMap world_tall_sky_map = SCENE_MAP(2 * SKY_PAGE, 2 * SKY_PAGE, ALL_PALETTES);
TileSet world_sprite_tiles = TILES(16, SPRITE_TILES);

/*
 * @routine EE:AD42 WorldLoadColours
 * WHAT IT DOES: Gives the picture a full set of 256 colours.
 */
void WorldLoadColours(const u16 colours[256])
{
    memcpy(picture.colours, colours, sizeof picture.colours);
}

/* Puts art into a set of `size` tiles from tile `first` on; what does not fit is left out. */
static void put_art(TileSet *set, u32 size, u32 first, const WorldArt *art)
{
    u32 count = art->count < size - first ? art->count : size - first;

    tiles_write(set, first, art->tiles, count);
}

/*
 * @routine EE:AD80 WorldSendLayerGraphics
 * WHAT IT DOES: Loads the tiles of the sky.
 */
void WorldSendLayerGraphics(const WorldArt *tiles)
{
    put_art(&world_sky_tiles, SKY_TILES, 0, tiles);
}

/*
 * @routine EE:ADA8 WorldSendLayerMaps
 * WHAT IT DOES: Loads the map of the sky, and the one for a picture with rows above the screen: there the
 * plain sky of the first row goes on where the other one would begin again with its foot.
 */
void WorldSendLayerMaps(const Cell cells[2 * 32 * 32])
{
    for (u32 page = 0; page < 2; page++) {
        for (u32 y = 0; y < SKY_PAGE; y++) {
            for (u32 x = 0; x < SKY_PAGE; x++) {
                map_put(&world_sky_map, page * SKY_PAGE + x, y, *cells);
                map_put(&world_tall_sky_map, page * SKY_PAGE + x, y, *cells++);
            }
        }
    }
    map_fill(&world_tall_sky_map, 0, SKY_PAGE, 2 * SKY_PAGE, SKY_PAGE, *map_at(&world_sky_map, 0, 0));
}

/*
 * @routine EE:ADD0 WorldSendSpriteGraphics
 * WHAT IT DOES: Loads tiles of the sprites, from tile `first_tile` on. Later ones go over earlier ones.
 */
void WorldSendSpriteGraphics(u32 first_tile, const WorldArt *tiles)
{
    put_art(&world_sprite_tiles, SPRITE_TILES, first_tile, tiles);
}

/*
 * @routine EE:ADF8 WorldMakeSolidTiles
 * WHAT IT DOES: Makes the ground's tile n a solid square of colour n. The turned layer then is a picture of 128 by 128
 * coarse dots.
 */
void WorldMakeSolidTiles(void)
{
    for (u32 colour = 0; colour < 256; colour++) {
        memset(tile_at(&world_ground_tiles, colour), (int)colour, sizeof(Tile));
    }
    tiles_changed(&world_ground_tiles, 0, 256);
}
