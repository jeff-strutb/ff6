/* slot_outcome.c: what the three reels of the Slot command add up to. */
#include "btlgfx/btlgfx_menus.h"

/*
 * @routine C2:B4A3 BattleGfxSlotOutcome
 * WHAT IT DOES: Tells what came up on the three reels.
 * HOW: Three alike count as their symbol plus 1. Symbols 0, 0 and 2 count as 0, everything else
 * as 7.
 */
u8 BattleGfxSlotOutcome(u8 first, u8 second, u8 third)
{
    enum { NO_PRIZE = 7 };

    if (first == second && first == third) {
        return (u8)(first + 1);
    }
    if (first == 0 && second == 0 && third == 2) {
        return 0;
    }
    return NO_PRIZE;
}
