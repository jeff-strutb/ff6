/* target_steps.c: the target cursor up and down: member by member in the party, to the nearest among enemies. */
#include "btlgfx/btlgfx_targets.h"

/*
 * @routine C1:7341 BattleGfxNextPlace
 * WHAT IT DOES: Moves the cursor one place on among the party; after the last comes the first of its other column.
 */
static void BattleGfxNextPlace(void)
{
    cursor_place = (cursor_place + 1) % MEMBERS;
    if (cursor_place == 0) {
        cursor_column = (cursor_column + 2) % TARGET_COLUMNS;
    }
}

/*
 * @routine C1:7357 BattleGfxPreviousPlace
 * WHAT IT DOES: Moves the cursor one place back among the party; before the first comes the last of its other column.
 */
static void BattleGfxPreviousPlace(void)
{
    cursor_place = (cursor_place + MEMBERS - 1) % MEMBERS;
    if (cursor_place == MEMBERS - 1) {
        cursor_column = (cursor_column + 2) % TARGET_COLUMNS;
    }
}

/*
 * @routine C1:736F BattleGfxFigureAtCursor
 * WHAT IT DOES: Tells which figure stands at the cursor's place.
 */
u8 BattleGfxFigureAtCursor(void)
{
    return target_columns[cursor_column][cursor_place];
}

/* Steps from place to place until a member who can be chosen stands there, and takes him. The one the cursor comes from
   can be, so there is an end to it. */
static void choose_next_member(void (*step)(void))
{
    u8 chosen;

    do {
        u8 member;

        do {
            step();
            member = BattleGfxFigureAtCursor();
        } while (member == NOBODY);
        chosen = column_masks[cursor_column] & members_targetable() & 1u << member;
    } while (chosen == 0);

    target_members = chosen;
    target_enemies = 0;
    several_targets_chosen = false;
}

/*
 * @routine C1:7551 BattleGfxTargetEnemyRight
 * @routine C1:7577 BattleGfxTargetEnemyLeft
 * WHAT IT DOES: The cursor goes to the nearest enemy of the same column in a way; false when there is none.
 */
bool BattleGfxChooseNearest(CursorWay way)
{
    u8 place = BattleGfxNearestEnemy(way);

    if (place == NOBODY) {
        return false;
    }
    cursor_place = place;
    target_enemies = column_masks[cursor_column] & enemies_seen & 1u << BattleGfxFigureAtCursor();
    target_members = 0;
    several_targets_chosen = false;
    return true;
}

static bool cursor_in_party(void)
{
    return cursor_column == COLUMN_PARTY || cursor_column == COLUMN_PARTY_RIGHT;
}

/*
 * @routine C1:7381 BattleGfxTargetUp
 * WHAT IT DOES: The target cursor goes up: among the party to the member before, going round; among enemies to the
 * nearest one above, if there is one.
 */
void BattleGfxTargetUp(void)
{
    if (cursor_in_party()) {
        choose_next_member(BattleGfxPreviousPlace);
    } else {
        BattleGfxChooseNearest(WAY_UP);
    }
}

/*
 * @routine C1:73D3 BattleGfxTargetDown
 * WHAT IT DOES: The target cursor goes down: among the party to the next member, going round; among enemies to the
 * nearest one below, if there is one.
 */
void BattleGfxTargetDown(void)
{
    if (cursor_in_party()) {
        choose_next_member(BattleGfxNextPlace);
    } else {
        BattleGfxChooseNearest(WAY_DOWN);
    }
}
