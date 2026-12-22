/* Sending the built columns and rows of the map's layers to video memory. */
#include "ff6.h"

enum {
    STEP_1 = 0x80, STEP_32 = 0x81,  /* VMAIN: along a tilemap line, or down it */
    TO_TWO_PLACES = 0x41,           /* DMAP: two registers in turn, indirect bit set but unused */
    ROW_BYTES = 0x80, HALF_COLUMN_BYTES = 0x40
};

static void send_strip(u16 from, u16 bytes)
{
    wr16(A1T0L, from);
    wr8(A1B0, 0x7F);
    wr8(DASB0, 0x7F);
    wr16(DAS0L, bytes);
    wr8(MDMAEN, 1);
}

/* Two lines of a tilemap, 32 words each. */
static void send_row(u32 vram, u16 from)
{
    wr8(MDMAEN, 0);
    wr8(VMAIN, STEP_1);
    wr16(VMADDL, rd16(vram));
    wr8(DMAP0, TO_TWO_PLACES);
    wr8(BBAD0, LO(VMDATAL));
    send_strip(from, ROW_BYTES);
}

/* Two columns of a tilemap next to each other, 32 words each. */
static void send_column(u32 vram_left, u16 left, u32 vram_right, u16 right)
{
    wr8(MDMAEN, 0);
    wr8(VMAIN, STEP_32);
    wr8(BBAD0, LO(VMDATAL));
    wr8(DMAP0, TO_TWO_PLACES);
    wr16(VMADDL, rd16(vram_left));
    send_strip(left, HALF_COLUMN_BYTES);
    wr8(MDMAEN, 0);
    wr16(VMADDL, rd16(vram_right));
    send_strip(right, HALF_COLUMN_BYTES);
}

/*
 * @routine C0:2A47 MapLayer1SendRow
 * WHAT IT DOES: Sends layer 1's built row of tiles to its tilemap.
 * HOW: DMA channel 0, 128 bytes from $7F:D9C0 to the address at $91.
 * WAITS: no; the caller sees to it that the screen is not being drawn.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer1SendRow(void)
{
    send_row(layer1_row_vram, PTR(layer1_tilemap_buffer));
}

/*
 * @routine C0:2A78 MapLayer1SendColumn
 * WHAT IT DOES: Sends layer 1's built column of tiles to its tilemap.
 * HOW: DMA channel 0, stepping 32 words: the left halves from $7F:D840 to the
 * address at $93, then the right halves from $7F:D880 to the one at $95.
 * WAITS: no; called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer1SendColumn(void)
{
    send_column(layer1_column_vram, PTR(layer1_column_buffer), layer1_column_vram + 2, PTR(layer1_column_buffer + 64));
}

/*
 * @routine C0:2ACA MapLayer2SendRow
 * WHAT IT DOES: Sends layer 2's built row of tiles to its tilemap.
 * HOW: DMA channel 0, 128 bytes from $7F:E1C0 to the address at $97.
 * WAITS: no; the caller sees to it that the screen is not being drawn.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer2SendRow(void)
{
    send_row(layer2_row_vram, PTR(layer2_tilemap_buffer));
}

/*
 * @routine C0:2AFB MapLayer2SendColumn
 * WHAT IT DOES: Sends layer 2's built column of tiles to its tilemap.
 * HOW: As for layer 1, from $7F:D8C0 and $7F:D900 to the addresses at $99 and $9B.
 * WAITS: no; called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer2SendColumn(void)
{
    send_column(layer2_column_vram, PTR(layer2_column_buffer), layer2_column_vram + 2, PTR(layer2_column_buffer + 64));
}

/*
 * @routine C0:2B4D MapLayer3SendRow
 * WHAT IT DOES: Sends layer 3's built row of tiles to its tilemap.
 * HOW: DMA channel 0, 128 bytes from $7F:E9C0 to the address at $9D.
 * WAITS: no; the caller sees to it that the screen is not being drawn.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer3SendRow(void)
{
    send_row(layer3_row_vram, PTR(layer3_tilemap_buffer));
}

/*
 * @routine C0:2B7E MapLayer3SendColumn
 * WHAT IT DOES: Sends layer 3's built column of tiles to its tilemap.
 * HOW: As for layer 1, from $7F:D940 and $7F:D980 to the addresses at $9F and $A1.
 * WAITS: no; called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MapLayer3SendColumn(void)
{
    send_column(layer3_column_vram, PTR(layer3_column_buffer), layer3_column_vram + 2, PTR(layer3_column_buffer + 64));
}
