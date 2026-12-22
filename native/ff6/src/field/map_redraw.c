/* map_redraw.c: drawing whole layers: at a map's start, and when an event changes the tiles. */
#include "field/field_map.h"

/* The layers whose redrawing is over, but not yet shown. */
static bool redrawn[MAP_LAYERS];        /* $5A */

/* Part of FieldOpenMap: no layer is being redrawn. */
void MapForgetRedrawing(void)
{
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        redrawn[layer] = false;
        map_layers[layer].redraw = REDRAW_DONE;
    }
}

/* Draws one of a layer's pages whole, for where the screen stands now. */
static void draw_page(unsigned layer, unsigned page)
{
    enum { ROWS = 16, ROWS_ABOVE = 7 };

    for (int n = 0; n < ROWS; n++) {
        u8 row = (u8)(map_layers[layer].middle.y - ROWS_ABOVE + n) & map_last_row(layer);
        TileRow cells;

        MapBuildTileRow(layer, row, &cells);
        MapPutTileRow(layer, page, row, &cells);
    }
}

/*
 * @routine C0:185C MapDrawAllLayers
 * WHAT IT DOES: Draws the three layers when a map starts.
 */
void MapDrawAllLayers(void)
{
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        draw_page(layer, map_layers[layer].page);
    }
}

/* The first two steps of a redrawing, one in each turn of the main program. Every layer counts its own. */
static void count_first_steps(unsigned layer)
{
    if (map_layers[layer].redraw == REDRAW_STEP_1) {
        map_layers[layer].redraw = REDRAW_STEP_2;
    } else if (map_layers[layer].redraw == REDRAW_STEP_2) {
        map_layers[layer].redraw = REDRAW_STEP_3;
    }
}

/*
 * @routine C0:1F08 MapBuildLayer1Half
 * WHAT IT DOES: Takes the redrawing of layer 1 one step on, for the two frames that the original needed to build it.
 */
void MapBuildLayer1Half(void)
{
    count_first_steps(LAYER_1);
}

/*
 * @routine C0:1FC2 MapBuildLayer2Half
 * WHAT IT DOES: The same for layer 2.
 */
void MapBuildLayer2Half(void)
{
    count_first_steps(LAYER_2);
}

/*
 * @routine C0:2081 MapLayer3BuildHalfScreen
 * WHAT IT DOES: The same for layer 3.
 */
void MapLayer3BuildHalfScreen(void)
{
    count_first_steps(LAYER_3);
}

/*
 * @routine C0:1CF3 MapSendLayer1Upper
 * @routine C0:1D24 MapSendLayer1Lower
 * @routine C0:1D5F MapSendLayer2Upper
 * @routine C0:1D90 MapSendLayer2Lower
 * @routine C0:1DCB MapSendLayer3Upper
 * @routine C0:1DFC MapSendLayer3Lower
 * WHAT IT DOES: The last two steps of a redrawing. Only one layer takes such a step in a frame, the first that has one
 * to take.
 */
static void count_last_steps(void)
{
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (map_layers[layer].redraw == REDRAW_STEP_3) {
            map_layers[layer].redraw = REDRAW_STEP_4;
            return;
        }
        if (map_layers[layer].redraw == REDRAW_STEP_4) {
            map_layers[layer].redraw = REDRAW_DONE;
            redrawn[layer] = true;
            return;
        }
    }
}

/*
 * @routine C0:1E37 MapSendRedrawnLayers
 * WHAT IT DOES: Takes the redrawing of the layers one step on, and shows them anew once every layer is done.
 * HOW: The steps only keep the time that a change of tiles takes, for scripts and the party's steps wait for its end.
 * When no layer has anything left to do, not even one that is held back, the redrawn ones are drawn on their other
 * page and turn to it all at once. They are drawn no sooner, so that a layer that scrolls meanwhile is right to its
 * edges.
 */
void MapSendRedrawnLayers(void)
{
    count_last_steps();

    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (map_layers[layer].redraw != REDRAW_DONE) {
            return;
        }
    }
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (redrawn[layer]) {
            map_layers[layer].page ^= 1;
            draw_page(layer, map_layers[layer].page);
            redrawn[layer] = false;
        }
    }
}

/*
 * @routine C0:1EC4 MapPutTileBlock
 * WHAT IT DOES: Writes a rectangle of tiles into one of the map's layers.
 * HOW: Across it goes round. What would lie past the layer's last row is left out.
 */
void MapPutTileBlock(unsigned layer, MapPlace at, u8 width, u8 height, const u8 *tiles)
{
    field_view_forget();
    for (unsigned down = 0; down < height; down++) {
        u8 row = (u8)(at.y + down);         /* a door in the map's first row begins one above it, at 255 */

        for (unsigned across = 0; across < width; across++) {
            u8 tile = *tiles++;

            if (row < LAYOUT_ROWS) {
                layer_layouts[layer][row][(u8)(at.x + across)] = tile;
            }
        }
    }
}
