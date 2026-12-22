/* event_tile_change.c: event commands that change the map's tiles, and the one that says where the way back leads. */
#include "data/field_events_tables.h"
#include "field/field_map.h"

/*
 * @routine C0:AC0B EventSetParentMap
 * WHAT IT DOES: Event command $6C: sets the map, place and facing that an exit back to where the party came from leads
 * to.
 */
EventTurn EventSetParentMap(const u8 *operand)
{
    enum { MAP_NUMBER = 0x1FF };

    game.parent_map = script_word(operand) & MAP_NUMBER;
    game.parent_place = (MapPlace){ operand[2], operand[3] };
    game.parent_facing = operand[4];
    return EventNextCommand(6);
}

/*
 * @routine C0:AC1F EventShowTileChanges
 * WHAT IT DOES: Event command $75: shows the tile changes that were made out of sight.
 * HOW: The event stops here for this frame; the next command waits until the layers are drawn.
 */
EventTurn EventShowTileChanges(const u8 *operand)
{
    (void)operand;
    for (unsigned layer = 0; layer < MAP_LAYERS; layer++) {
        if (map_layers[layer].redraw == REDRAW_HELD) {
            map_layers[layer].redraw = REDRAW_STEP_1;
        }
    }
    return EventPassCommand(1);
}

/* The top two bits of a tile change's row name the layer. */
static unsigned layer_of_change(const u8 *operand)
{
    unsigned layer = operand[1] >> 6;

    return layer < LAYER_3 ? layer : LAYER_3;
}

/*
 * @routine C0:AC45 EventChangeTilesNow
 * WHAT IT DOES: Event command $73: changes a block of the map's tiles and has it drawn at once.
 */
EventTurn EventChangeTilesNow(const u8 *operand)
{
    map_layers[layer_of_change(operand)].redraw = REDRAW_STEP_1;
    return EventChangeTiles(operand);
}

/*
 * @routine C0:AC62 EventChangeTiles
 * WHAT IT DOES: Event command $74: changes a block of the map's tiles; it is drawn when command $75 says so, or at once
 * when it came by way of $73.
 * HOW: The operands are column, row, width and height, and the tiles behind them. A door that the new tiles shut stays
 * shut when the map is loaded again.
 */
EventTurn EventChangeTiles(const u8 *operand)
{
    unsigned layer = layer_of_change(operand);
    MapPlace at = { operand[0], operand[1] % LAYOUT_ROWS };
    u8 width = operand[2], height = operand[3];

    if (map_layers[layer].redraw != REDRAW_STEP_1) {
        map_layers[layer].redraw = REDRAW_HELD;
    }
    MapPutTileBlock(layer, at, width, height, operand + 4);
    if (layer == LAYER_1) {
        FieldForgetShutDoors();
    }
    return EventPassCommand(5u + (u32)width * height);
}
