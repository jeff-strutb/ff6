/* Battle animations: going along a straight line between two places, dot by dot. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * A step goes one dot along the longer of the line's two lengths. Along the
 * shorter it goes one dot each time that length, added up in the slot's
 * remainder, comes to the longer one. A length of 0 has no way to go.
 */

/* How many dots the steps make along the shorter length. What is left over goes on with the slot. */
static int shorter_way(AnimSlot *slot, u8 steps, u8 shorter, u8 longer)
{
    int dots = 0;

    if (shorter == 0) {
        return 0;
    }
    for (int step = 0; step < steps; step++) {
        int sum = slot->line.remainder + shorter;

        if (sum >= longer) {
            sum -= longer;
            dots++;
        }
        slot->line.remainder = (u8)sum;
    }
    return dots;
}

/* Moves a place by the steps. `ahead` is 1 for the line's own way and -1 for the way back. A length without a direction
   counts as going right or down. */
static void go_along(AnimSlot *slot, u8 steps, int ahead, s16 *x, s16 *y)
{
    int way_x = slot->line.way_x < 0 ? -ahead : ahead;
    int way_y = slot->line.way_y < 0 ? -ahead : ahead;
    u8 width = slot->line.length_x;
    u8 height = slot->line.length_y;

    if (width >= height) {
        *x = (s16)(*x + way_x * steps);
        *y = (s16)(*y + way_y * shorter_way(slot, steps, height, width));
    } else {
        *y = (s16)(*y + way_y * steps);
        *x = (s16)(*x + way_x * shorter_way(slot, steps, width, height));
    }
}

/*
 * @routine C1:DF11 BattleGfxAnimLineBack
 * WHAT IT DOES: Takes a place some steps back along the slot's line, away from the target.
 */
void BattleGfxAnimLineBack(AnimSlot *slot, u8 steps, s16 *x, s16 *y)
{
    go_along(slot, steps, -1, x, y);
}

/*
 * @routine C1:DFB3 BattleGfxAnimLineAhead
 * @routine C1:E055 BattleGfxAnimLineLeft
 * @routine C1:E072 BattleGfxAnimLineRight
 * @routine C1:E08F BattleGfxAnimLineUp
 * @routine C1:E0AC BattleGfxAnimLineDown
 * WHAT IT DOES: Takes a place some steps on along the slot's line, toward the target.
 */
void BattleGfxAnimLineAhead(AnimSlot *slot, u8 steps, s16 *x, s16 *y)
{
    go_along(slot, steps, 1, x, y);
}
