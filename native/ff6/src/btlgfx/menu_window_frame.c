/* menu_window_frame.c: the frame and the ground of a battle menu's window, tile by tile. */
#include "btlgfx/btlgfx_menus.h"

/*
 * @routine C1:54F0 BattleGfxFramePutTile
 * WHAT IT DOES: Puts one tile of a window's frame or ground into its map: `look` is how the cell
 * looks, and its tile is added to the number.
 */
void BattleGfxFramePutTile(Cell *cell, u8 tile, Cell look)
{
    look.tile = (u16)(look.tile + tile);
    *cell = look;
}

/*
 * @routine C1:54B5 BattleGfxFrameFillRow
 * WHAT IT DOES: Draws one row of a window's ground, a pattern four tiles wide.
 */
void BattleGfxFrameFillRow(Cell *cells, u8 width, const u8 pattern[4], Cell look)
{
    for (u8 column = 0; column < width; column++) {
        BattleGfxFramePutTile(&cells[column], pattern[column % 4], look);
    }
}

/*
 * @routine C1:54CB BattleGfxFrameDrawSide
 * WHAT IT DOES: Draws one upright side of a window's frame from the top down; two tiles take
 * turns.
 */
void BattleGfxFrameDrawSide(Cell *top, u8 height, const u8 pattern[2], Cell look)
{
    for (u8 row = 0; row < height; row++) {
        BattleGfxFramePutTile(&top[row * FRAME_MAP_COLUMNS], pattern[row % 2], look);
    }
}
