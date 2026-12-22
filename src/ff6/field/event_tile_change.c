/* Event commands that change the map's tiles, and the one that says where the way back leads. */
#include "ff6.h"

/* How far a layer's tile change has come. The field loop draws the rows on the
   screen in the steps 4 and 3 (two halves), and all of a layer in 2 and 1. */
enum {
    REDRAW_SHOWN = 4,
    REDRAW_LATER = 5
};

/* The two top bits of a tile change's row byte name the layer. */
enum {
    LAYER_BITS = 0xC0,
    LAYER_1 = 0x00,
    LAYER_2 = 0x40,
    LAYER_3 = 0x80
};

/*
 * @routine C0:AC0B EventSetParentMap
 * WHAT IT DOES: Event command $6C: sets the map, position and facing that an exit
 * marked "back to where the party came from" leads to.
 * HOW: Six bytes: the command, the map word, the position word, the facing.
 * WAITS: no.
 * Entry: acc, whose high byte goes on; the command's operands at $EB.
 * Exit: what the event loop hands back.
 */
u16 EventSetParentMap(u16 acc)
{
    wr16(parent_map, rd16(event_parameters));
    wr16(parent_map_place, rd16(event_parameters + 2));
    wr8(parent_map_facing, rd8(event_parameters + 4));
    return EventNextCommand(W(HI(acc), 6));
}

/* A layer whose change was put off is drawn now. */
static void release_layer(u32 redraw)
{
    u8 step = rd8(redraw);

    if (step == REDRAW_LATER) {
        wr8(redraw, (u8)(step - 1));
    }
}

/*
 * @routine C0:AC1F EventShowTileChanges
 * WHAT IT DOES: Event command $75: shows the tile changes that were made out of sight.
 * HOW: Each layer waiting at step 5 goes on to step 4, from which the field loop
 * draws it. The event stops here for this frame; the next command waits until the
 * layers are drawn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventShowTileChanges(void)
{
    release_layer(layer1_redraw_stage);
    release_layer(layer2_redraw_stage);
    release_layer(layer3_redraw_stage);
    EventPassCommand(1);
}

/*
 * @routine C0:AC45 EventChangeTilesNow
 * WHAT IT DOES: Event command $73: changes a block of the map's tiles and has it drawn at once.
 * HOW: Sets the layer's redraw step to 4 first, so that the common part leaves it so.
 * WAITS: no.
 * Entry: the command's operands at $EB. Exit: as EventChangeTiles.
 */
u16 EventChangeTilesNow(void)
{
    u8 layer = rd8(event_parameters + 1) & LAYER_BITS;

    if (layer == LAYER_1) {
        wr8(layer1_redraw_stage, REDRAW_SHOWN);
    } else if (layer == LAYER_2) {
        wr8(layer2_redraw_stage, REDRAW_SHOWN);
    } else {
        wr8(layer3_redraw_stage, REDRAW_SHOWN);
    }
    return EventChangeTiles();
}

/* A layer that is not already on its way to the screen is put off. */
static void hold_layer(u32 redraw)
{
    if (rd8(redraw) != REDRAW_SHOWN) {
        wr8(redraw, REDRAW_LATER);
    }
}

/*
 * @routine C0:AC62 EventChangeTiles
 * WHAT IT DOES: Event command $74: changes a block of the map's tiles; it is drawn when
 * command $75 says so (or at once, when it came by way of $73).
 * HOW: The command is five bytes (column, row with the layer in its top bits, width,
 * height) with width times height tiles behind it. The pointer at $8C is set to the
 * width, the script moves on past the tiles, and the copier gets the layer as the
 * offset of its map, $4000 for each, in $2A. The multiplier's answer is read after two
 * nops, just in time.
 * WAITS: no.
 * Entry: the command's operands at $EB.
 * Exit: what the copier hands back; the event stops for this frame.
 */
u16 EventChangeTiles(void)
{
    u8 layer = rd8(event_parameters + 1) & LAYER_BITS;
    u16 block, after;
    bool carry;

    if (layer == LAYER_1) {
        hold_layer(layer1_redraw_stage);
    } else if (layer == LAYER_2) {
        hold_layer(layer2_redraw_stage);
    } else {
        hold_layer(layer3_redraw_stage);
    }

    wr8(tile_block_x, rd8(event_parameters));
    wr8(tile_block_y, rd8(event_parameters + 1) & 0x3F);

    carry = false;
    wr16(tile_block_data, add16(rd16(event_pointer), 3, &carry));
    wr8(tile_block_data + 2, add8(rd8(event_pointer + 2), 0, &carry));

    wr8(WRMPYA, rd8(event_parameters + 2));
    wr8(WRMPYB, rd8(event_parameters + 3));
    carry = false;
    after = add16(rd16(RDMPYL), 2, &carry);
    block = rd16(tile_block_data);
    wr16(event_pointer, add16(after, block, &carry));
    wr8(event_pointer + 2, add8(rd8(tile_block_data + 2), 0, &carry));

    layer = rd8(event_parameters + 1) & LAYER_BITS;
    if (layer == LAYER_1) {
        wr16(field_scratch_pointer, 0x0000);
    } else if (!(layer & LAYER_3)) {
        wr16(field_scratch_pointer, 0x4000);
    } else {
        wr16(field_scratch_pointer, 0x8000);
    }
    return MapPutTileBlock().a;
}
