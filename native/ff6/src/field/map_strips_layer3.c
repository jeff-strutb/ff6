/* map_strips_layer3.c: the tiles of the map's layer 3. */
#include "field/field_map.h"

/*
 * The cells of one of layer 3's tiles. Its four tiles follow each other in the set, so no table is needed. A mirrored
 * one has them dealt out to the opposite corners. (In the original this is part of MapLayer3BuildLine and
 * MapLayer3BuildColumn.)
 */
void MapLayer3TileCells(u8 tile, Cell cells[CORNERS])
{
    u8 kind = tile & LAYER3_KIND;
    bool hflip = (tile & LAYER3_HFLIP) != 0;
    bool vflip = (tile & LAYER3_VFLIP) != 0;

    for (unsigned corner = 0; corner < CORNERS; corner++) {
        cells[corner ^ (hflip ? 1u : 0u) ^ (vflip ? 2u : 0u)] = (Cell){
            .tile = (u16)(kind * CORNERS + corner),
            .palette = layer3_graphics[map_properties.layer3_graphics].palettes[kind],
            .priority = map_properties.layer3_front,
            .hflip = hflip,
            .vflip = vflip
        };
    }
}
