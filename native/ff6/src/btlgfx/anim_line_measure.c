/* The way along a line that the animations ask for. */
#include "btlgfx/btlgfx_anim_screen.h"

/* One direction of a line: 1, 0 or -1. */
static s8 way(u8 from, u8 to)
{
    return (s8)((to > from) - (to < from));
}

static u8 length(u8 from, u8 to)
{
    return to > from ? to - from : from - to;
}

/*
 * @routine C2:DCC8 BattleGfxMeasureWay
 * WHAT IT DOES: Finds which way a line goes and how long it is, across and down.
 */
LineWay BattleGfxMeasureWay(u8 start_x, u8 start_y, u8 end_x, u8 end_y)
{
    return (LineWay){
        .way_x = way(start_x, end_x),
        .way_y = way(start_y, end_y),
        .length_x = length(start_x, end_x),
        .length_y = length(start_y, end_y)
    };
}
