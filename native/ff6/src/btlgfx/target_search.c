/* target_search.c: choosing a target: the first figure of a column in the order the figures stand. */
#include "battle/kefka_narshe.h"
#include "btlgfx/btlgfx_targets.h"

static const u8 members_in_order[MEMBERS] = { 0, 1, 2, 3 };

/* The first figure of `order` who stands in the column and is among those `there`. */
static bool first_in_column(const u8 *order, u8 figures, u8 column, u8 there, FoundTarget *found)
{
    for (u8 turn = 0; turn < figures; turn++) {
        u8 number = order[turn];

        if (number == NOBODY || (there & 1u << number) == 0) {
            continue;
        }
        for (u8 place = 0; place < COLUMN_PLACES; place++) {
            if (target_columns[column][place] == number) {
                *found = (FoundTarget){ .bit = (u8)(1u << number), .place = place };
                return true;
            }
        }
    }
    *found = (FoundTarget){ 0 };
    return false;
}

/*
 * @routine C1:796D BattleGfxFindInLeftEnemies
 * @routine C1:791F BattleGfxFindRightmostOfLeftEnemies
 * WHAT IT DOES: Finds the first enemy of an order who is in the left column of enemies and there to be chosen.
 */
bool BattleGfxFindInLeftEnemies(EnemyOrder order, FoundTarget *found)
{
    return first_in_column(enemies_in_order[order], MONSTERS, COLUMN_ENEMIES, enemies_seen, found);
}

/*
 * @routine C1:7999 BattleGfxFindInRightEnemies
 * @routine C1:7931 BattleGfxFindLeftmostOfRightEnemies
 * @routine C1:7937 BattleGfxFindRightmostOfRightEnemies
 * WHAT IT DOES: The same for the right column of enemies.
 */
bool BattleGfxFindInRightEnemies(EnemyOrder order, FoundTarget *found)
{
    return first_in_column(enemies_in_order[order], MONSTERS, COLUMN_ENEMIES_RIGHT, enemies_seen, found);
}

/*
 * @routine C1:79C5 BattleGfxFindInLeftMembers
 * @routine C1:793D BattleGfxFindFirstOfLeftMembers
 * WHAT IT DOES: Finds the first member who is in the left column of the party and may be chosen; at Narshe one
 * who is still on his feet, if there is any.
 */
bool BattleGfxFindInLeftMembers(FoundTarget *found)
{
    u8 members = members_targetable();

    return first_in_column(members_in_order, MEMBERS, COLUMN_PARTY, members & (u8)~BattleNarsheOnTheirKnees(), found)
        || first_in_column(members_in_order, MEMBERS, COLUMN_PARTY, members, found);
}

/*
 * @routine C1:79FD BattleGfxFindInRightMembers
 * @routine C1:7955 BattleGfxFindFirstOfRightMembers
 * WHAT IT DOES: The same for the right column of the party.
 */
bool BattleGfxFindInRightMembers(FoundTarget *found)
{
    return first_in_column(members_in_order, MEMBERS, COLUMN_PARTY_RIGHT, members_targetable(), found);
}
