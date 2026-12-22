/* map_scroll.c: scrolling the map's three layers, and asking for the rows and columns that come into view. */
#include "field/field_map.h"

/* Moves one coordinate of a layer. Gives how many tiles its middle moved: 1, 0 or -1. */
static int scroll_by(s32 *place, s16 speed)
{
    enum { TILE = 0x1000 };             /* 16 dots, in 1/256 dots */
    int in_tile = (*place & (TILE - 1)) + speed;

    *place = (s32)((u32)*place + (u32)speed);
    if (in_tile >= TILE) {
        return 1;
    }
    return in_tile < 0 ? -1 : 0;
}

/*
 * @routine C0:2BD0 MapScrollLayers
 * WHAT IT DOES: Moves the map's three layers by one frame's scrolling and notes which of them need a new column or row
 * of tiles.
 * HOW: Two speeds are added: the one by which the layer follows the party and its own. However fast it goes, its middle
 * moves by one tile a frame at the most.
 */
void MapScrollLayers(void)
{
    for (unsigned n = 0; n < MAP_LAYERS; n++) {
        MapLayer *layer = &map_layers[n];
        int across = scroll_by(&layer->x, (s16)(scroll_speed[n].x + pan_speed[n].x));
        int down = scroll_by(&layer->y, (s16)(scroll_speed[n].y + pan_speed[n].y));

        if (across != 0) {
            layer->middle.x = (u8)(layer->middle.x + across);
            layer->column = STRIP_WANTED;
        }
        if (down != 0) {
            layer->middle.y = (u8)(layer->middle.y + down);
            layer->row = STRIP_WANTED;
        }
    }
}

static bool new_row(unsigned layer)
{
    if (map_layers[layer].row != STRIP_WANTED) {
        return false;
    }
    MapBuildRow(layer);
    map_layers[layer].row = STRIP_BUILT;
    return true;
}

static bool new_column(unsigned layer)
{
    if (map_layers[layer].column != STRIP_WANTED) {
        return false;
    }
    MapBuildColumn(layer);
    map_layers[layer].column = STRIP_BUILT;
    return true;
}

/*
 * @routine C0:2102 MapBuildNewStrips
 * WHAT IT DOES: Builds the columns and rows of tiles that the last step of scrolling asked for.
 * HOW: Layer 3 gets its row or else its column. Of layers 1 and 2 the columns come first, and when layer 2's column was
 * built the rows are left for the next frame.
 */
void MapBuildNewStrips(void)
{
    if (!new_row(LAYER_3)) {
        new_column(LAYER_3);
    }
    new_column(LAYER_1);
    if (new_column(LAYER_2)) {
        return;
    }
    new_row(LAYER_1);
    new_row(LAYER_2);
}
