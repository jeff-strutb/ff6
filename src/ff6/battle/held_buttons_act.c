/* An act that held buttons bring on. */
#include "ff6.h"

/*
 * @routine C2:643E BattleHeldButtonsAct
 * WHAT IT DOES: Once in a battle, queues command $24 while SELECT and up are held.
 * HOW: Only if the player's colour for text at $1D55 is $7BDE; bit 1 of $3A96 notes that
 * it was done. The targets are $FF05, all monsters and party members 0 and 2, and the
 * act is battler 0's. Nothing calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHeldButtonsAct(void)
{
    enum { MARK = 0x7BDE, SELECT_AND_UP = 0x28, DONE = 0x02, ACT = 0x24 };
    u8 flags;

    if (rd16(text_colour_chosen) != MARK || rd8(JOY1H) != SELECT_AND_UP) {
        return;
    }
    flags = rd8(held_buttons_done);
    wr8(held_buttons_done, flags | DONE);
    if (flags & DONE) {
        return;
    }
    wr8(act_targets + 1, 0xFF);
    wr8(act_targets, 0x05);
    (void)BattleActNow(ACT, 0);
}
