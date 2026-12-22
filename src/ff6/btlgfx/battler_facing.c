/* Which way the figures on the screen look, told to the battle program. */
#include "ff6.h"

/* Moves a bit in at the lower end of a byte. */
static void push_bit(u32 mask, u8 bit)
{
    wr8(mask, (u8)(rd8(mask) << 1 | bit));
}

/*
 * @routine C2:B41A BattleGfxReportFacing
 * WHAT IT DOES: Writes down for the battle program which way every member and enemy looks.
 * HOW: $2F50 gets a bit for each member from $7B10. $2F51 gets one for each enemy: its bit
 * at $80F3, turned over unless the one at $617E is set. The last figures go in first, so
 * that bit 0 is figure 0.
 * WAITS: no.
 * Entry: nothing. Exit: the first enemy's value without its lowest bit.
 */
u16 BattleGfxReportFacing(void)
{
    enum { LAST_MEMBER = 3, LAST_ENEMY = 5 * 2 };
    u8 facing = 0;

    wr16(members_facing_bits, 0);
    for (s16 i = LAST_MEMBER; i >= 0; i--) {
        push_bit(members_facing_bits, rd8(member_facing_right + i) & 1);
    }
    for (s16 i = LAST_ENEMY; i >= 0; i -= 2) {
        facing = rd8(enemy_facing + i);
        facing ^= rd8(enemy_mirror_now + i);
        facing ^= 1;
        push_bit(enemies_facing_bits, facing & 1);
    }
    return facing >> 1;
}
