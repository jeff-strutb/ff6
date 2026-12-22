/* What the three reels of the Slot command add up to. */
#include "ff6.h"

/*
 * @routine C2:B4A3 BattleGfxSlotOutcome
 * WHAT IT DOES: Tells what came up on the three reels.
 * HOW: Three alike count as their symbol plus 1. Symbols 0, 0 and 2 count as 0, everything
 * else as 7.
 * WAITS: no.
 * Entry: $36, $37 and $38 the symbols; the high byte of A goes on.
 * Exit: the outcome below that byte; for outcome 0 the high byte is 0 too.
 */
u16 BattleGfxSlotOutcome(u16 a)
{
    enum { NOTHING = 7 };
    u8 first = rd8(battle_nmi_scratch_6);

    if (first == rd8(battle_nmi_scratch_6 + 1) && first == rd8(battle_nmi_scratch_7)) {
        return W(HI(a), first + 1);
    }
    if ((first | rd8(battle_nmi_scratch_6 + 1)) == 0 && rd8(battle_nmi_scratch_7) == 2) {
        return 0;
    }
    return W(HI(a), NOTHING);
}
