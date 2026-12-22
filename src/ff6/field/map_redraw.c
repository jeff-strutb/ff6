/* Drawing whole layers: at a map's start, and when an event changes the tiles. */
#include "ff6.h"

/*
 * A layer that an event has changed is redrawn off screen, in the other page of
 * its tile map, a half at a time. $055A to $055C say how far each layer is:
 * 5 held back until the event lets it go, 4 build the upper half, 3 build
 * the lower half, 2 send the upper half, 1 send the lower half, 0 nothing to do.
 */
enum { BUILD_UPPER = 4, HELD = 5, FIRST_TO_BUILD = 3 };
enum { SEND_LOWER = 1 };
enum { OTHER_PAGE = 0x04 };
enum { HALF_BYTES = 0x0400, HALF_WORDS = 0x0200 };

/*
 * @routine C0:185C MapDrawAllLayers
 * WHAT IT DOES: Draws the three layers into video memory when a map starts.
 * HOW: Moves the camera's row 15 up and lets the routines that draw one new
 * row for each layer, and those that send it, run for 16 rows, then puts the
 * camera's rows back.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void MapDrawAllLayers(void)
{
    enum { ROWS = 16 };

    wr8(camera_tile_y, (u8)(rd8(camera_tile_y) - (ROWS - 1)));
    wr8(layer2_tile_y, (u8)(rd8(layer2_tile_y) - (ROWS - 1)));
    wr8(layer3_tile_y, (u8)(rd8(layer3_tile_y) - (ROWS - 1)));
    for (int row = ROWS; row != 0; row--) {
        MapLayer1BuildBottomRow();
        MapLayer1SendRow();
        MapLayer2BuildBottomRow();
        MapLayer2SendRow();
        MapLayer3BuildBottomRow();
        MapLayer3SendRow();
        inc8(camera_tile_y);
        inc8(layer2_tile_y);
        inc8(layer3_tile_y);
    }
    dec8(camera_tile_y);
    dec8(layer2_tile_y);
    dec8(layer3_tile_y);
}

/* Sends half a page of tile map words from bank $7F to video memory, by channel 0. */
static void send_half(u32 from, u32 page, u16 further)
{
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, (u16)(rd16(page) + further));
    wr8(DMAP0, 0x41);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, PTR(from));
    wr8(A1B0, BANK(from));
    wr8(DASB0, BANK(from));
    wr16(DAS0L, HALF_BYTES);
    wr8(MDMAEN, 1);
}

/*
 * @routine C0:1CF3 MapSendLayer1Upper
 * WHAT IT DOES: Sends the upper half of the redrawn layer 1 to video memory.
 * HOW: 1024 bytes by DMA from $7F:D9C0 to the page at $91.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void MapSendLayer1Upper(void)
{
    send_half(layer1_tilemap_buffer, layer1_row_vram, 0);
}

/*
 * @routine C0:1D24 MapSendLayer1Lower
 * WHAT IT DOES: Sends the lower half of the redrawn layer 1 to video memory.
 * HOW: 1024 bytes by DMA from $7F:DDC0 to 512 words into the page at $91.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: 1.
 */
u16 MapSendLayer1Lower(void)
{
    send_half(layer1_tilemap_buffer + HALF_BYTES, layer1_row_vram, HALF_WORDS);
    return 1;
}

/*
 * @routine C0:1D5F MapSendLayer2Upper
 * WHAT IT DOES: Sends the upper half of the redrawn layer 2 to video memory.
 * HOW: 1024 bytes by DMA from $7F:E1C0 to the page at $97.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void MapSendLayer2Upper(void)
{
    send_half(layer2_tilemap_buffer, layer2_row_vram, 0);
}

/*
 * @routine C0:1D90 MapSendLayer2Lower
 * WHAT IT DOES: Sends the lower half of the redrawn layer 2 to video memory.
 * HOW: 1024 bytes by DMA from $7F:E5C0 to 512 words into the page at $97.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: 1.
 */
u16 MapSendLayer2Lower(void)
{
    send_half(layer2_tilemap_buffer + HALF_BYTES, layer2_row_vram, HALF_WORDS);
    return 1;
}

/*
 * @routine C0:1DCB MapSendLayer3Upper
 * WHAT IT DOES: Sends the upper half of the redrawn layer 3 to video memory.
 * HOW: 1024 bytes by DMA from $7F:E9C0 to the page at $9D.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void MapSendLayer3Upper(void)
{
    send_half(layer3_tilemap_buffer, layer3_row_vram, 0);
}

/*
 * @routine C0:1DFC MapSendLayer3Lower
 * WHAT IT DOES: Sends the lower half of the redrawn layer 3 to video memory.
 * HOW: 1024 bytes by DMA from $7F:EDC0 to 512 words into the page at $9D.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: 1.
 */
u16 MapSendLayer3Lower(void)
{
    send_half(layer3_tilemap_buffer + HALF_BYTES, layer3_row_vram, HALF_WORDS);
    return 1;
}

static bool is_to_send(u8 stage)
{
    return stage != 0 && stage < FIRST_TO_BUILD;
}

/*
 * @routine C0:1E37 MapSendRedrawnLayers
 * WHAT IT DOES: Sends one half of one redrawn layer in each vertical blank, and
 * shows the new pages once every layer is done.
 * HOW: The first layer whose stage is 2 or 1 is served; after its lower half its
 * bit is set at $5A. When no layer has anything left to do, the layers with a
 * bit are switched to their other page all at once and $5A is cleared.
 * WAITS: no.
 * Entry: in the vertical blank; the high half of a is kept unless a lower half
 * was sent, when it is zero. Exit: the stages still open or'ed together, or what
 * the switching left.
 */
u16 MapSendRedrawnLayers(u16 a)
{
    u8 high = HI(a);
    u8 stage;

    if (is_to_send(stage = rd8(layer1_redraw_stage))) {
        if (stage == SEND_LOWER) {
            high = HI(MapSendLayer1Lower());
            set8(redrawn_layers, 0x01);
            wr8(layer1_redraw_stage, 0);
        } else {
            MapSendLayer1Upper();
            dec8(layer1_redraw_stage);
        }
    } else if (is_to_send(stage = rd8(layer2_redraw_stage))) {
        if (stage == SEND_LOWER) {
            high = HI(MapSendLayer2Lower());
            set8(redrawn_layers, 0x02);
            wr8(layer2_redraw_stage, 0);
        } else {
            MapSendLayer2Upper();
            dec8(layer2_redraw_stage);
        }
    } else if (is_to_send(stage = rd8(layer3_redraw_stage))) {
        if (stage == SEND_LOWER) {
            high = HI(MapSendLayer3Lower());
            set8(redrawn_layers, 0x04);
            wr8(layer3_redraw_stage, 0);
        } else {
            MapSendLayer3Upper();
            dec8(layer3_redraw_stage);
        }
    }

    u8 open = rd8(layer1_redraw_stage);
    open |= rd8(layer2_redraw_stage);
    open |= rd8(layer3_redraw_stage);
    if (open != 0) {
        return W(high, open);
    }

    if (rd8(redrawn_layers) & 0x01) {
        FieldLayer1FlipPage();
    }
    if (rd8(redrawn_layers) & 0x02) {
        FieldLayer2FlipPage();
    }
    u8 left = 0;
    if (rd8(redrawn_layers) & 0x04) {
        FieldLayer3FlipPage();
        left = rd8(layer3_tilemap_place); /* the page it has just stored is still in A */
    }
    wr8(redrawn_layers, 0);
    return W(high, left);
}

/*
 * @routine C0:1EC4 MapPutTileBlock
 * WHAT IT DOES: Writes a rectangle of tiles into one of the map's layers.
 * HOW: The data at the pointer $8C is a width, a height and the tiles row by row.
 * Layers are 256 bytes to a row in bank $7F, each 64 rows after the one before,
 * so a place is y in the high byte and x in the low. x wraps inside its row.
 * A width or height of zero would count as 65536 or 256.
 * WAITS: no.
 * Entry: x at $8F, y at $90, the layer's first row ($00, $40 or $80) at $2B.
 * Exit: a zero, y the offset past the data; $2A has the place without the
 * layer, $26 the width, $28 the height.
 */
struct r_a16_y16 MapPutTileBlock(void)
{
    wr8(field_scratch_pointer_2 + 2, 0x7F);
    wr8(field_scratch_pointer, rd8(tile_block_x));
    u8 row = rd8(tile_block_y);
    row = (u8)(row + rd8(field_scratch_pointer + 1));
    wr8(field_scratch_pointer + 1, row);
    wr8(field_scratch_pointer_2 + 1, row);

    u16 i = rd16(zero_word);
    wr8(field_scratch_7, rd8(rd24(tile_block_data) + i));
    wr8(field_scratch_7 + 1, 0);
    i++;
    u8 height = rd8(rd24(tile_block_data) + i);
    wr8(field_scratch_8, height);
    wr8(field_scratch_8 + 1, height);
    i++;

    do {
        u16 left = rd16(field_scratch_7);
        wr8(field_scratch_pointer_2, rd8(field_scratch_pointer));
        do {
            u8 tile = rd8(rd24(tile_block_data) + i);
            wr8(rd24(field_scratch_pointer_2), tile);
            i++;
            inc8(field_scratch_pointer_2);
            left--;
        } while (left != 0);
        inc8(field_scratch_pointer_2 + 1);
    } while (dec8(field_scratch_8 + 1) != 0);

    wr16(field_scratch_pointer, rd16(field_scratch_pointer) & 0x3FFF);
    return (struct r_a16_y16){ .a = 0, .y = i };
}

/* What differs between the layers when half a page is built. */
struct layer {
    u32 stage;           /* how far the redrawing is */
    u32 middle_x;        /* the tile in the middle of the screen */
    u32 middle_y;
    u32 mask_x;          /* the size, less one */
    u32 mask_y;
    u32 page_shown;      /* high byte of the page on show */
    u32 page_to;         /* where the redrawn page will go */
    u32 quarters;        /* tile map words of each tile's four quarters */
    u32 built;           /* the page being built */
    u8 first_row;        /* the layer's first row in bank $7F */
};

/*
 * Builds the half of the tile map that the stage asks for, 8 rows of 16 tiles.
 * Each tile is four words, 256 of a kind together. $2A is the place in the layer
 * and $1E the place in the page, which both wrap.
 */
static u16 build_half(const struct layer *layer, u16 a)
{
    u8 stage = rd8(layer->stage);
    if (stage == HELD || stage < FIRST_TO_BUILD) {
        return W(HI(a), stage);
    }

    u8 row = rd8(layer->middle_y);
    row = (u8)(stage == BUILD_UPPER ? row - 7 : row + 1);
    row &= rd8(layer->mask_y);
    wr8(field_scratch_pointer + 1, (u8)(row + layer->first_row));
    u8 column = (u8)(rd8(layer->middle_x) - 7);
    column &= rd8(layer->mask_x);
    wr8(field_scratch_pointer, column);
    wr8(field_scratch_4, column);

    wr8(layer->page_to + 1, rd8(layer->page_shown) ^ OTHER_PAGE);
    wr8(layer->page_to, 0);

    wr8(field_scratch_3, (u8)((rd8(field_scratch_pointer) & 0x0F) << 2));
    wr8(field_scratch_3 + 1, 0);
    u16 place = (u16)((rd8(field_scratch_pointer + 1) & 0x0F) << 7);
    place |= rd16(field_scratch_3);
    wr16(field_scratch_3, place);

    wr8(field_scratch_8, 8);
    do {
        wr8(field_scratch_1 + 1, 16);
        u16 to = rd16(field_scratch_3);
        wr8(field_scratch_pointer, rd8(field_scratch_4));
        do {
            u16 tile = (u16)(rd8(AT(0x7F, rd16(field_scratch_pointer))) << 1);
            wr16(layer->built + to, rd16(layer->quarters + tile));
            wr16(layer->built + 0x02 + to, rd16(layer->quarters + 0x200 + tile));
            wr16(layer->built + 0x40 + to, rd16(layer->quarters + 0x400 + tile));
            wr16(layer->built + 0x42 + to, rd16(layer->quarters + 0x600 + tile));
            to = (u16)(to + 4) & 0xFFBF;

            u8 next = (u8)(rd8(field_scratch_pointer) + 1);
            next &= rd8(layer->mask_x);
            wr8(field_scratch_pointer, next);
        } while (dec8(field_scratch_1 + 1) != 0);

        u8 below = (u8)(rd8(field_scratch_pointer + 1) + 1);
        below &= rd8(layer->mask_y);
        wr8(field_scratch_pointer + 1, below | layer->first_row);
        wr16(field_scratch_3, (u16)(rd16(field_scratch_3) + 0x80) & 0x07FF);
    } while (dec8(field_scratch_8) != 0);

    dec8(layer->stage);
    return 0;
}

/*
 * @routine C0:1F08 MapBuildLayer1Half
 * WHAT IT DOES: Builds half a screen of layer 1 again after its tiles were changed.
 * HOW: Stage 4 does the 8 rows from 7 above the middle, any other the 8 below
 * them. The words go to $7F:D9C0 at the place the scrolling expects them, and
 * $91 is pointed at the page that is not on show. The stage goes down by one.
 * WAITS: no.
 * Entry: the high half of a is kept if there is nothing to do. Exit: the stage
 * if there was nothing to build, zero otherwise.
 */
u16 MapBuildLayer1Half(u16 a)
{
    static const struct layer layer1 = {
        .stage = layer1_redraw_stage, .middle_x = camera_tile_x, .middle_y = camera_tile_y,
        .mask_x = layer1_mask_x, .mask_y = layer1_mask_y,
        .page_shown = layer1_tilemap_place, .page_to = layer1_row_vram,
        .quarters = layer1_tile_words, .built = layer1_tilemap_buffer, .first_row = 0x00
    };
    return build_half(&layer1, a);
}

/*
 * @routine C0:1FC2 MapBuildLayer2Half
 * WHAT IT DOES: Builds half a screen of layer 2 again after its tiles were changed.
 * HOW: As MapBuildLayer1Half, from the layer at $7F:4000 to $7F:E1C0 and the
 * page at $97.
 * WAITS: no.
 * Entry: the high half of a is kept if there is nothing to do. Exit: the stage
 * if there was nothing to build, zero otherwise.
 */
u16 MapBuildLayer2Half(u16 a)
{
    static const struct layer layer2 = {
        .stage = layer2_redraw_stage, .middle_x = layer2_tile_x, .middle_y = layer2_tile_y,
        .mask_x = layer2_mask_x, .mask_y = layer2_mask_y,
        .page_shown = layer2_tilemap_place, .page_to = layer2_row_vram,
        .quarters = layer2_tile_words, .built = layer2_tilemap_buffer, .first_row = 0x40
    };
    return build_half(&layer2, a);
}
