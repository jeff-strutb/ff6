/* target_sideways.c: the target cursor goes sideways from one column of figures to the next. */
#include "btlgfx/btlgfx_targets.h"

/*
 * @routine C1:7663 BattleGfxTargetLeftFormation0
 * WHAT IT DOES: Left from an enemy who has nobody of the party on his left: only to another enemy.
 */
static void BattleGfxTargetLeftFormation0(void)
{
    BattleGfxChooseNearest(WAY_LEFT);
}

static bool left_to_members(void)
{
    FoundTarget member;

    if ((target_aim & AIM_SELF) != 0 || !BattleGfxFindInLeftMembers(&member)) {
        return false;
    }
    BattleGfxChooseMember(member, COLUMN_PARTY);
    return true;
}

/*
 * @routine C1:7666 BattleGfxTargetLeftFormation1
 * @routine C1:76FB BattleGfxTargetLeftFormation3
 * WHAT IT DOES: Left from an enemy who has members on his left: to another enemy, else to the first of those members,
 * if the command may be aimed at the other side.
 */
static void BattleGfxTargetLeftFormation1(void)
{
    if (!BattleGfxChooseNearest(WAY_LEFT)) {
        left_to_members();
    }
}

/*
 * @routine C1:76A4 BattleGfxTargetLeftFormation2
 * WHAT IT DOES: Left from an enemy while enemies stand on both sides of the party: to another enemy of the column, else
 * to the party, else, when the command may not go there or nobody can be chosen, to the enemies on the far side.
 */
static void BattleGfxTargetLeftFormation2(void)
{
    FoundTarget enemy;

    if (BattleGfxChooseNearest(WAY_LEFT) || cursor_column == COLUMN_ENEMIES || left_to_members()) {
        return;
    }
    if (BattleGfxFindInLeftEnemies(ENEMIES_FROM_RIGHT, &enemy)) {
        BattleGfxChooseEnemy(enemy, COLUMN_ENEMIES);
    }
}

/* What a press does, by how the two sides stand (SidesStand): from a member and from an enemy. NULL: nothing, as nobody
   stands further that way. */
enum { WAYS_TO_STAND = STAND_MONSTERS_BETWEEN + 1 };
static SidewaysMove *const left_from_party[WAYS_TO_STAND] = {
    BattleGfxTargetLeftFromParty, NULL, BattleGfxTargetLeftFromParty, BattleGfxTargetLeftFromPartySplit
};
static SidewaysMove *const right_from_party[WAYS_TO_STAND] = {
    NULL, BattleGfxTargetRightFromParty, BattleGfxTargetRightFromParty, BattleGfxTargetRightFromPartySplit
};
static SidewaysMove *const left_from_enemies[WAYS_TO_STAND] = {
    BattleGfxTargetLeftFormation0, BattleGfxTargetLeftFormation1, BattleGfxTargetLeftFormation2,
    BattleGfxTargetLeftFormation1
};
static SidewaysMove *const right_from_enemies[WAYS_TO_STAND] = {
    BattleGfxTargetRightFromEnemies, BattleGfxTargetRightFromEnemiesNone, BattleGfxTargetRightFromEnemiesPincer,
    BattleGfxTargetRightFromEnemiesSplit
};

static void go_sideways(SidewaysMove *const *from_party, SidewaysMove *const *from_enemies)
{
    bool in_party = cursor_column == COLUMN_PARTY || cursor_column == COLUMN_PARTY_RIGHT;
    SidewaysMove *move = (in_party ? from_party : from_enemies)[sides_stand];

    if (move != NULL) {
        move();
    }
}

/*
 * @routine C1:7730 BattleGfxTargetLeft
 * @routine C1:74E6 BattleGfxTargetLeftFromPartyNone
 * WHAT IT DOES: Left on the pad while a target is chosen.
 */
void BattleGfxTargetLeft(void)
{
    go_sideways(left_from_party, left_from_enemies);
}

/*
 * @routine C1:7747 BattleGfxTargetRight
 * @routine C1:7435 BattleGfxTargetRightFromPartyNone
 * WHAT IT DOES: Right on the pad while a target is chosen.
 */
void BattleGfxTargetRight(void)
{
    go_sideways(right_from_party, right_from_enemies);
}
