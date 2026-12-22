/* Before the first turn: what the party has learned, laid out for the battle menus. */
#include "ff6.h"

/*
 * @routine C2:580C BattleLearnedListsSetup
 * WHAT IT DOES: Counts the sword skills and the blitzes known and lists the dances and
 * the rages.
 * HOW: The skills known are bits: $1CF7 sword skills, whose highest number is kept at
 * $2020; $1D28 blitzes, counted at $3A80; $1D4C dances, listed at $267E with $FF for one
 * not known; $1D2C, 32 bytes, rages. The numbers of the rages known are sent through the
 * work RAM port to $257E one after the other and counted at $3A9A. Rage 255 is never
 * looked at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleLearnedListsSetup(void)
{
    enum { RAGE_LIST = 0x257E, RAGES = 255 };
    int dance, rage;

    wr8(swordtechs_beyond_first, (u8)(BattleCountBits(rd8(sword_techniques_known)) - 1));
    wr8(blitz_count, BattleCountBits(rd8(blitzes_known)));

    wr8(battle_scratch_1, rd8(dances_known));
    for (dance = 7; dance >= 0; dance--) {
        u8 known = rd8(battle_scratch_1);
        wr8(battle_scratch_1, (u8)(known << 1));
        wr8(dance_list + dance, known & 0x80 ? (u8)dance : 0xFF);
    }

    wr16(WMADDL, RAGE_LIST);
    wr8(WMADDH, 0);
    for (rage = 0; rage < RAGES; rage++) {
        u8 known;
        if ((rage & 7) == 0) {
            wr8(battle_scratch_1, rd8(rages_known + (rage >> 3)));
        }
        known = rd8(battle_scratch_1);
        wr8(battle_scratch_1, known >> 1);
        if (known & 1) {
            inc8(rage_count);
            wr8(WMDATA, (u8)rage);
        }
    }
}
