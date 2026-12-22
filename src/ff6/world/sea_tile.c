/* The moving sea of the world map: one tile whose lines drift at their own speeds. */
#include "ff6.h"

enum { TILE_LINES = 16, RIGHT_HALF = 0x40 };

/*
 * @routine EE:AAAD WorldMoveSea
 * WHAT IT DOES: Moves the sea on by one frame, and in the World of Balance turns
 * three colours round every sixteenth frame.
 * HOW: The tile is 16 by 16 pixels in four blocks of 8 by 8, a byte to a pixel: the
 * upper two at $7E:B750, the lower two at $7E:B7D0. Each line has a counter that goes up
 * by 16; when it overflows, which is every 16 frames, that line moves one pixel to
 * the left and its first pixel comes back in on the right. The counters start apart, so
 * the lines move at different times. The colours are numbers $6D to $6F.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldMoveSea(void)
{
    for (u16 line = 0; line < TILE_LINES; line++) {
        u8 count = (u8)(rd8(world_sea_line_counts + line) + 0x10);
        wr8(world_sea_line_counts + line, count);
        if (count >= 0x10) {
            continue;
        }
        /* Lines 8 to 15 are in the lower two blocks, 16 lines of 8 pixels on. */
        u32 left = world_sea_tile_upper + (u32)(line < 8 ? line : line + 8) * 8;
        u32 right = left + RIGHT_HALF;
        u8 first = rd8(left);
        for (u16 pixel = 0; pixel < 7; pixel++) {
            wr8(left + pixel, rd8(left + pixel + 1));
        }
        wr8(left + 7, rd8(right));
        for (u16 pixel = 0; pixel < 7; pixel++) {
            wr8(right + pixel, rd8(right + pixel + 1));
        }
        wr8(right + 7, first);
    }

    if ((rd16(map_number_with_flags) & 3) != 0) {
        return;
    }
    u16 wait = (u16)(rd16(world_colour_turn_wait) - 1) & 0x0F;
    if (wait == 0) {
        u16 first = rd16(world_colours + 218);
        u16 third = rd16(world_colours + 222);
        wr16(world_colours + 222, first);
        u16 second = rd16(world_colours + 220);
        wr16(world_colours + 220, third);
        wr16(world_colours + 218, second);
        wait = 0x10;
    }
    wr16(world_colour_turn_wait, wait);
}

/* Reads half of the tile back from the high bytes of VRAM. */
static void fetch_tile_half(u16 vram, u32 to)
{
    wr16(VMADDL, vram);
    (void)rd8(RDVRAMH);     /* the first read after an address gives old data */
    wr16(DMAP0, 0x3A80);
    wr16(A1T0L, PTR(to));
    wr8(A1B0, BANK(to));
    wr16(DAS0L, 0x80);
    wr8(MDMAEN, 1);
}

/*
 * @routine EE:AE75 WorldFetchSea
 * WHAT IT DOES: Makes the moving sea ready: takes a copy of its tile from VRAM and
 * sets the starting counter of each of its lines.
 * HOW: Two DMAs from VRAM to work RAM, for the upper and the lower half, then sixteen
 * counters, each a different multiple of 16.
 * WAITS: no.
 * Entry: the map's graphics are in VRAM and the screen is off. Exit: nothing.
 */
void WorldFetchSea(void)
{
    static const u8 start[TILE_LINES] = {
        0x80, 0x00, 0x40, 0x10, 0xA0, 0x60, 0x30, 0xB0,
        0xF0, 0x20, 0x70, 0xC0, 0xD0, 0x50, 0x90, 0xE0,
    };

    wr8(VMAIN, 0x80);
    fetch_tile_half(0x1100, world_sea_tile_upper);
    fetch_tile_half(0x1500, world_sea_tile_lower);
    for (u16 line = 0; line < TILE_LINES; line++) {
        wr8(world_sea_line_counts + line, start[line]);
    }
}
