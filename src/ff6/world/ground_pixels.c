/* The world's ground tiles on their way to video memory. */
#include "ff6.h"

/* One tile: 32 bytes of two pixels each, the low four bits first, all in one group of 16 colors. */
static void send_tile(u8 colors)
{
    int left;

    wr8(world_scratch_1, colors);
    for (left = 32; left != 0; left--) {
        u8 pair = rd8(WMDATA);

        wr8(VMDATAH, (u8)((pair & 0x0F) | rd8(world_scratch_1)));
        wr8(VMDATAH, (u8)(pair >> 4 | rd8(world_scratch_1)));
    }
}

/*
 * @routine EE:3F4F WorldGroundTilesSend
 * WHAT IT DOES: Sends the 256 tiles of the world's Mode 7 ground to video memory.
 * HOW: The tiles wait at $7E:7350 with four bits to a pixel, 32 bytes each. Mode 7 wants a byte to
 * a pixel, so each half byte gets the tile's group of 16 colors as its upper half. The groups are
 * at $7E:9350, two tiles to a byte, the first in the low four bits. Only the high bytes of video
 * memory from address 0 on are written, which is where Mode 7 keeps its pixels.
 * WAITS: no; the screen has to be off.
 * Entry: the tiles and their groups in work RAM. Exit: nothing.
 */
void WorldGroundTilesSend(void)
{
    enum { TILES = 0x7350, STEP_AFTER_HIGH = 0x80 };
    u8 two;

    wr16(WMADDL, TILES);
    wr16(VMADDL, 0);
    wr8(WMADDH, 0);
    wr8(VMAIN, STEP_AFTER_HIGH);
    for (two = 0; two != 0x80; two++) {
        send_tile((u8)(rd8(world_ground_tile_colors + two) << 4));
        send_tile((u8)(rd8(world_ground_tile_colors + two) & 0xF0));
    }
}
