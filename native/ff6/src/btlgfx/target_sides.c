/* target_sides.c: the target cursor sideways: from the party to the enemies, and right among the enemies. */
#include "btlgfx/btlgfx_targets.h"

/* An enemy, or a member, who was found becomes the only target and the cursor goes to him. */
void BattleGfxChooseEnemy(FoundTarget found, u8 column)
{
    target_enemies = found.bit;
    target_members = 0;
    several_targets_chosen = false;
    cursor_column = column;
    cursor_place = found.place;
}

void BattleGfxChooseMember(FoundTarget found, u8 column)
{
    target_members = found.bit;
    target_enemies = 0;
    several_targets_chosen = false;
    cursor_column = column;
    cursor_place = found.place;
}

/* Whether the command may be aimed at the other side and somebody can be chosen in that column of it. */
static bool may_go_to_enemies(u8 column)
{
    return (target_aim & AIM_SELF) == 0 && (column_masks[column] & enemies_seen) != 0;
}

static bool may_go_to_members(u8 column)
{
    return (target_aim & AIM_SELF) == 0 && (column_masks[column] & members_targetable()) != 0;
}

/*
 * @routine C1:7436 BattleGfxTargetRightFromParty
 * WHAT IT DOES: Right from a member who has enemies on his right: to the one of them who stands furthest left.
 */
void BattleGfxTargetRightFromParty(void)
{
    FoundTarget enemy;

    if (may_go_to_enemies(COLUMN_ENEMIES_RIGHT) && BattleGfxFindInRightEnemies(ENEMIES_FROM_LEFT, &enemy)) {
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES_RIGHT);
    }
}

/*
 * @routine C1:7460 BattleGfxTargetRightFromPartySplit
 * WHAT IT DOES: Right from a member while the party stands on both sides: to the enemies between, or, if the command
 * may not go to them or none can be seen, to the members on the right.
 */
void BattleGfxTargetRightFromPartySplit(void)
{
    FoundTarget found;

    if (cursor_column == COLUMN_PARTY_RIGHT) {
        return;
    }
    if (may_go_to_enemies(COLUMN_ENEMIES_RIGHT)) {
        if (BattleGfxFindInRightEnemies(ENEMIES_FROM_LEFT, &found)) {
            BattleGfxChooseEnemy(found, COLUMN_ENEMIES_RIGHT);
        }
    } else if (BattleGfxFindInRightMembers(&found)) {
        BattleGfxChooseMember(found, COLUMN_PARTY_RIGHT);
    }
}

/*
 * @routine C1:74BC BattleGfxTargetLeftFromParty
 * WHAT IT DOES: Left from a member who has enemies on his left: to the one of them who stands furthest right.
 */
void BattleGfxTargetLeftFromParty(void)
{
    FoundTarget enemy;

    if (may_go_to_enemies(COLUMN_ENEMIES) && BattleGfxFindInLeftEnemies(ENEMIES_FROM_RIGHT, &enemy)) {
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES);
    }
}

/*
 * @routine C1:74E7 BattleGfxTargetLeftFromPartySplit
 * WHAT IT DOES: Left from a member while the party stands on both sides: to the enemies between, or, if the command may
 * not go to them or none can be seen, to the members on the left.
 */
void BattleGfxTargetLeftFromPartySplit(void)
{
    FoundTarget found;

    if (cursor_column == COLUMN_PARTY) {
        return;
    }
    if (may_go_to_enemies(COLUMN_ENEMIES_RIGHT)) {
        if (BattleGfxFindInRightEnemies(ENEMIES_FROM_RIGHT, &found)) {
            BattleGfxChooseEnemy(found, COLUMN_ENEMIES_RIGHT);
        }
    } else if (BattleGfxFindInLeftMembers(&found)) {
        BattleGfxChooseMember(found, COLUMN_PARTY);
    }
}

/*
 * @routine C1:759D BattleGfxTargetRightFromEnemiesNone
 * WHAT IT DOES: Right from an enemy who has nobody of the party on his right: only to another enemy.
 */
void BattleGfxTargetRightFromEnemiesNone(void)
{
    BattleGfxChooseNearest(WAY_RIGHT);
}

/* To another enemy, else to the first member of a column of the party. */
static void right_to_members(u8 column, bool (*find)(FoundTarget *found))
{
    FoundTarget member;

    if (!BattleGfxChooseNearest(WAY_RIGHT) && may_go_to_members(column) && find(&member)) {
        BattleGfxChooseMember(member, column);
    }
}

/*
 * @routine C1:75A0 BattleGfxTargetRightFromEnemies
 * WHAT IT DOES: Right from an enemy who has the party on his right: to another enemy, else to a member.
 */
void BattleGfxTargetRightFromEnemies(void)
{
    right_to_members(COLUMN_PARTY, BattleGfxFindInLeftMembers);
}

/*
 * @routine C1:75D5 BattleGfxTargetRightFromEnemiesPincer
 * WHAT IT DOES: Right from an enemy while enemies stand on both sides of the party: to another enemy of the column,
 * else to the party, else, when the command may not go there or nobody can be chosen, to the enemies on the far side.
 */
void BattleGfxTargetRightFromEnemiesPincer(void)
{
    FoundTarget found;

    if (BattleGfxChooseNearest(WAY_RIGHT) || cursor_column != COLUMN_ENEMIES) {
        return;
    }
    if (may_go_to_members(COLUMN_PARTY) && BattleGfxFindInLeftMembers(&found)) {
        BattleGfxChooseMember(found, COLUMN_PARTY);
    } else if (BattleGfxFindInRightEnemies(ENEMIES_FROM_LEFT, &found)) {
        BattleGfxChooseEnemy(found, COLUMN_ENEMIES_RIGHT);
    }
}

/*
 * @routine C1:762E BattleGfxTargetRightFromEnemiesSplit
 * WHAT IT DOES: Right from an enemy who has members on both sides: to another enemy, else to the members on the right.
 */
void BattleGfxTargetRightFromEnemiesSplit(void)
{
    right_to_members(COLUMN_PARTY_RIGHT, BattleGfxFindInRightMembers);
}
