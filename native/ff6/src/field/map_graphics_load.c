/* map_graphics_load.c: loading a map's colours and tiles, as its properties name them. */
#include <string.h>

#include "field/field_map.h"

TileSet field_map_tiles = TILES(16, MAP_TILES);
TileSet field_layer3_tiles = TILES(4, FIELD_LAYER3_TILES);
u16 field_colours[256];

/*
 * @routine C0:265C MapLoadPalette
 * WHAT IT DOES: Loads the map's 128 background colours, those to be shown and those kept. The first is black.
 */
void MapLoadPalette(void)
{
    const u16 *colours = map_palettes[map_properties.palette];

    memcpy(field_colours_kept, colours, MAP_COLOURS * sizeof *colours);
    memcpy(field_colours, colours, MAP_COLOURS * sizeof *colours);
    field_colours_kept[0] = 0;
    field_colours[0] = 0;
    map_sides_load_colours();
}

/*
 * @routine C0:268D MapLoadGraphics
 * @routine C0:26D8 MapSendGraphicsSet
 * WHAT IT DOES: Loads the four sets of tiles for the map's layers 1 and 2.
 * HOW: Each has 256 tiles, but the third goes over the second half of the second and the fourth over the second half of
 * the third. The fourth is left out when it is the same as the third, whose second half then stays.
 */
void MapLoadGraphics(void)
{
    static const u16 first_tile[COUNT(map_properties.graphics)] = { 0, 256, 384, 512 };

    for (unsigned n = 0; n < COUNT(first_tile); n++) {
        if (n == 3 && map_properties.graphics[3] == map_properties.graphics[2]) {
            break;
        }
        tiles_write(&field_map_tiles, first_tile[n], map_graphics[map_properties.graphics[n]], GRAPHICS_TILES);
    }
    map_sides_load_tiles();
}

/*
 * @routine C0:275F MapLoadLayer3Graphics
 * WHAT IT DOES: Loads the tiles of the map's layer 3. Their palettes are read where they stand.
 */
void MapLoadLayer3Graphics(void)
{
    tiles_write(&field_layer3_tiles, 0, layer3_graphics[map_properties.layer3_graphics].tiles, LAYER3_TILES);
}
