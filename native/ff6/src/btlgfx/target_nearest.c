/* target_nearest.c: the target cursor among the enemies: who is nearest in the way that was pressed. */
#include "btlgfx/btlgfx_targets.h"

/* Distances are counted in pieces of eight dots. */
typedef struct Distance { s16 across, down; } Distance;

static Distance middle_of(u8 enemy)
{
    return (Distance){
        .across = (s16)(enemy_figures[enemy].middle_x >> 3),
        .down = (s16)(enemy_figures[enemy].middle_y >> 3)
    };
}

/*
 * @routine C1:71BB BattleGfxLookAtPlace
 * WHAT IT DOES: Finds how far the enemy at a place in the cursor's column is from `here`; false when nobody who can be
 * chosen is there.
 */
static bool BattleGfxLookAtPlace(u8 place, Distance here, Distance *away)
{
    u8 enemy = target_columns[cursor_column][place];
    Distance there;

    if (enemy == NOBODY || (column_masks[cursor_column] & enemies_seen & 1u << enemy) == 0) {
        return false;
    }
    there = middle_of(enemy);
    *away = (Distance){ .across = (s16)(there.across - here.across), .down = (s16)(there.down - here.down) };
    return true;
}

/* Whether somebody that far away lies in that way: within an eighth of a turn to either side of it. */
static bool lies_that_way(Distance away, CursorWay way)
{
    int across = away.across < 0 ? -away.across : away.across;
    int down = away.down < 0 ? -away.down : away.down;

    switch (way) {
    case WAY_UP:
        return away.down < 0 && across <= down;
    case WAY_DOWN:
        return away.down > 0 && across <= down;
    case WAY_LEFT:
        return away.across < 0 && down <= across;
    case WAY_RIGHT:
        return away.across > 0 && down <= across;
    }
    return false;
}

/*
 * @routine C1:7255 BattleGfxNearestAbove
 * @routine C1:728F BattleGfxNearestBelow
 * @routine C1:72CB BattleGfxNearestLeft
 * @routine C1:7305 BattleGfxNearestRight
 * @routine C1:7198 BattleGfxStartNearest
 * @routine C1:7210 BattleGfxKeepNearest
 * WHAT IT DOES: Finds the enemy of the cursor's column who is nearest in a way and gives his place there, NOBODY when
 * none lies that way.
 * HOW: The least sum of the squares of both distances. Of two who are equally far the first in the column is taken.
 */
u8 BattleGfxNearestEnemy(CursorWay way)
{
    Distance here = middle_of(BattleGfxFigureAtCursor());
    u8 nearest = NOBODY;
    int least = 0;

    for (u8 place = 0; place < COLUMN_PLACES; place++) {
        Distance away;
        int sum;

        if (!BattleGfxLookAtPlace(place, here, &away) || !lies_that_way(away, way)) {
            continue;
        }
        sum = away.across * away.across + away.down * away.down;
        if (nearest == NOBODY || sum < least) {
            nearest = place;
            least = sum;
        }
    }
    return nearest;
}
