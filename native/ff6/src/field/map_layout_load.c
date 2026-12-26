/* map_layout_load.c: loading the layouts of a map's three layers. */
#include <string.h>

#include "field/field_map.h"

/*
 * @routine C0:2980 MapSpreadLayout
 * @routine C0:29A3 MapSpreadLayout64
 * @routine C0:29CC MapSpreadLayout32
 * @routine C0:29F5 MapSpreadLayout16
 * @routine C0:2A1E MapSpreadLayout128
 * WHAT IT DOES: Copies a layout to its layer, row by row, by the layer's width.
 */
static void spread_layout(unsigned layer, Bytes layout)
{
    unsigned width = map_last_column(layer) + 1u;
    const u8 *from = layout.at;
    u32 left = layout.size;

    for (unsigned row = 0; row < LAYOUT_ROWS && left != 0; row++) {
        u32 count = left < width ? left : width;

        memcpy(layer_layouts[layer][row], from, count);
        from += count;
        left -= count;
    }
}

/*
 * @routine C0:2883 MapLoadLayouts
 * WHAT IT DOES: Loads the layouts of the map's three layers. An empty layer, and the rows past a layout's end, are
 * tile 0.
 */
void MapLoadLayouts(void)
{
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        u16 layout = map_properties.layers[layer].layout;

        memset(layer_layouts[layer], 0, sizeof layer_layouts[layer]);
        if (layout != 0) {
            spread_layout(layer, block(&map_layouts, layout));
        }
    }
    side_patches_load();
    castle_dive_begin();
}
