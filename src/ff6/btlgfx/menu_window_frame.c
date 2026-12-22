/* The frame and the ground of a battle menu window, tile by tile. */
#include "ff6.h"

enum { TILEMAP_ROW = 0x40 };    /* 32 tiles of two bytes */

/* Writes through the pointer at $0010, `at` bytes on. */
static void put_at(u16 at, u8 v)
{
    wr8(AT(0x7E, rd16(display_scratch_1)) + at, v);
}

/*
 * @routine C1:54AA BattleGfxFrameMoveOn
 * WHAT IT DOES: Moves the place where the window is being drawn on by some bytes, mostly
 * one row of tiles.
 * HOW: Adds A to the pointer at $0010.
 * WAITS: no.
 * Entry: how many bytes. Exit: 0.
 */
u16 BattleGfxFrameMoveOn(u16 bytes)
{
    wr16(display_scratch_1, bytes + rd16(display_scratch_1));
    return 0;
}

/*
 * @routine C1:54B5 BattleGfxFrameFillRow
 * WHAT IT DOES: Draws one row of a window's ground from its left edge on.
 * HOW: The ground is a pattern four tiles wide, whose tile numbers lie at $0022. $0012
 * counts the tiles, and is 0 at the end.
 * WAITS: no.
 * Entry: $0010 where the row starts, $0012 how many tiles. Exit: the place in the
 * pattern that would come next.
 */
u16 BattleGfxFrameFillRow(void)
{
    u8 column = 0;
    u8 at = 0;

    do {
        at = BattleGfxFramePutTile(rd8(display_scratch_10 + column), at);
        column = (column + 1) & 3;
    } while (dec8(display_scratch_2) != 0);
    return column;
}

/*
 * @routine C1:54CB BattleGfxFrameDrawSide
 * WHAT IT DOES: Draws one upright side of a window's frame from the top down.
 * HOW: Two tiles at $0022 take turns, one to a row. $007C is added to every tile number
 * and $7BAE is the second byte of every tile.
 * WAITS: no.
 * Entry: the side's offset from the window's corner; $0010 the corner, $0012 how many
 * rows. Exit: which of the two tiles would come next.
 */
u16 BattleGfxFrameDrawSide(u16 at)
{
    u16 which = 0;

    do {
        u8 tile = rd8(display_scratch_10 + which);

        tile += rd8(window_tile_base);
        put_at(at, tile);
        at++;
        put_at(at, rd8(window_frame_attributes));
        at++;
        at += TILEMAP_ROW - 2;
        which = (which + 1) & 1;
    } while (dec8(display_scratch_2) != 0);
    return which;
}

/*
 * @routine C1:54F0 BattleGfxFramePutTile
 * WHAT IT DOES: Puts one tile of a window's frame or ground into the tilemap.
 * HOW: The tile number plus $007C, then $7BAE as its second byte. Filling a row, the offset has
 * eight bits; drawing a frame's corners it has sixteen, and nothing is handed back.
 * WAITS: no.
 * Entry: the tile and its offset from $0010. Exit: the offset of the next tile, cut to
 * eight bits.
 */
u8 BattleGfxFramePutTile(u8 tile, u8 at)
{
    tile += rd8(window_tile_base);
    put_at(at, tile);
    at++;
    put_at(at, rd8(window_frame_attributes));
    return (u8)(at + 1);
}

void BattleGfxFramePutTile_x16(u8 tile, u16 at)
{
    tile += rd8(window_tile_base);
    put_at(at, tile);
    at++;
    put_at(at, rd8(window_frame_attributes));
}
