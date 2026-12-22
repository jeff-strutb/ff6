/* battle_tables_setup.c: before the first turn: what the party has learnt, laid out for the battle's menus. */
#include "battle/battle_flow.h"

u8 blitz_count;

/*
 * @routine C2:580C BattleLearnedListsSetup
 * WHAT IT DOES: Counts the sword techniques and the blitzes known and lists the dances and the rages.
 * HOW: A dance that is not known leaves its place empty; the rages known stand one behind the other.
 */
void BattleLearnedListsSetup(void)
{
    swordtechs_known = BattleCountBits(game.swordtechs);
    blitz_count = BattleCountBits(game.blitzes);

    for (u8 dance = 0; dance < COUNT(dance_list); dance++) {
        dance_list[dance] = (game.dances >> dance & 1) ? dance : NOTHING;
    }

    rage_count = 0;
    for (u16 rage = 0; rage < COUNT(rage_list); rage++) {
        if (bit_get(game.rages, rage)) {
            rage_list[rage_count++] = rage;
        }
    }
    for (unsigned place = rage_count; place < COUNT(rage_list); place++) {
        rage_list[place] = NO_RAGE;
    }
}
