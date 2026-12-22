/* The target cursor among the enemies: which one is nearest in the way that was pressed. */
#include "ff6.h"

/*
 * Everything is counted in tiles of eight dots: $36 and $38 are where the
 * enemy under the cursor stands, $3A and $3C where the one looked at does, $3E
 * and $40 how far that is to the right and down. $73 is the least sum of
 * squares so far and $75 the place in the group that has it, $FF for none.
 */

enum { GROUP_PLACES = 6 };

/*
 * @routine C1:7198 BattleGfxStartNearest
 * WHAT IT DOES: Gets ready to look for the nearest enemy.
 * HOW: Nothing found, the distance as large as can be, and the place of the enemy under the
 * cursor.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: nothing.
 */
void BattleGfxStartNearest(u16 a)
{
    u16 at;

    wr8(nearest_distance, 0xFF);
    wr8(nearest_distance + 1, 0xFF);
    wr8(nearest_place, 0xFF);
    at = W(HI(a), BattleGfxFigureAtCursor(W(HI(a), 0xFF)).a << 1);
    wr16(battle_nmi_scratch_6, rd16(enemy_middle_x + at) >> 3);
    wr16(battle_nmi_scratch_7, rd16(enemy_middle_y + at) >> 3);
}

/*
 * @routine C1:71BB BattleGfxLookAtPlace
 * WHAT IT DOES: Finds how far the enemy at a place in the cursor's group is from the cursor.
 * HOW: The enemy has to be in the group's mask, be there to be seen, and the place filled.
 * The mask is looked up before the test for an empty place, for which it reads beyond the
 * table of bits; that does no harm, as the test follows.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes; y, the place, 0 to 5. Exit: true if an
 * enemy is there, with $3A to $41 set.
 */
bool BattleGfxLookAtPlace(u16 a, u8 y)
{
    enum { EMPTY = 0x80 };
    u8 high = HI(a);
    u16 group, at, enemy;
    u8 offered;
    u16 here;

    group = W(high, rd8(target_group));
    offered = rd8(column_masks + group);
    at = W(high, y + rd8(target_group_lists + group));
    enemy = W(high, rd8(target_groups + at));
    offered &= rd8(enemies_seen);
    offered &= rd8(figure_bits + enemy);
    if (offered == 0) {
        return false;
    }

    group = W(high, rd8(target_group));
    at = W(high, y + rd8(target_group_lists + group));
    enemy = W(high, rd8(target_groups + at));
    if ((enemy & EMPTY) != 0) {
        return false;
    }
    at = W(high, enemy << 1);
    wr16(battle_nmi_scratch_8, rd16(enemy_middle_x + at) >> 3);
    wr16(battle_nmi_scratch_9, rd16(enemy_middle_y + at) >> 3);
    here = rd16(battle_nmi_scratch_8);
    wr16(battle_nmi_scratch_10, (u16)(here - rd16(battle_nmi_scratch_6)));
    here = rd16(battle_nmi_scratch_9);
    wr16(battle_nmi_scratch_11, (u16)(here - rd16(battle_nmi_scratch_7)));
    return true;
}

/* Takes the sign off a word in memory. */
static void drop_sign(u32 at)
{
    u16 way = rd16(at);

    if ((way & 0x8000) != 0) {
        wr16(at, (u16)-way);
    }
}

/*
 * @routine C1:7210 BattleGfxKeepNearest
 * WHAT IT DOES: Keeps an enemy if none before was as near.
 * HOW: Adds the squares of both distances, made by the slow multiplication at C1:18B0, and
 * compares with the least so far. The first found stays when two are equally far.
 * WAITS: no.
 * Entry: y, the place in the group; c, goes into the multiplication, where it ends up in the
 * scratch byte $2E. Exit: nothing.
 */
void BattleGfxKeepNearest(u8 y, bool c)
{
    u16 square, sum;
    u8 way;

    drop_sign(battle_nmi_scratch_10);
    drop_sign(battle_nmi_scratch_11);

    way = rd8(battle_nmi_scratch_10);
    wr8(battle_nmi_scratch_1, way);
    wr8(battle_nmi_scratch_2, way);
    c = BattleGfxMultiplyBytesByShifts(c);
    square = rd16(battle_nmi_scratch_3);
    way = rd8(battle_nmi_scratch_11);
    wr8(battle_nmi_scratch_1, way);
    wr8(battle_nmi_scratch_2, way);
    (void)BattleGfxMultiplyBytesByShifts(c);
    sum = (u16)(square + rd16(battle_nmi_scratch_3));
    if (sum < rd16(nearest_distance)) {
        wr16(nearest_distance, sum);
        wr8(nearest_place, y);
    }
}

/* Whether the enemy looked at is that way (negative: up or left) and no further aside than
   ahead. The carry is that of the last sum or compare. */
static bool lies_back(u32 ahead, u32 aside, bool *carry)
{
    u16 forth, side;

    if ((rd16(ahead) & 0x8000) == 0) {
        return false;
    }
    if ((rd16(aside) & 0x8000) == 0) {
        forth = rd16(ahead);
        *carry = false;
        forth = add16(forth, rd16(aside), carry);
        return forth == 0 || (forth & 0x8000) != 0;
    }
    forth = rd16(ahead);
    side = rd16(aside);
    *carry = forth >= side;
    return forth <= side;
}

/* The same for the positive ways, down and right. */
static bool lies_forth(u32 ahead, u32 aside, bool *carry)
{
    u16 forth = rd16(ahead);
    u16 side;

    if (forth == 0 || (forth & 0x8000) != 0) {
        return false;
    }
    if ((rd16(aside) & 0x8000) != 0) {
        side = rd16(aside);
        *carry = false;
        side = add16(side, rd16(ahead), carry);
        return (side & 0x8000) == 0;
    }
    side = rd16(aside);
    forth = rd16(ahead);
    *carry = side >= forth;
    return side <= forth;
}

/* Goes over the six places of the group and keeps the nearest enemy that lies that way. */
static u16 find_nearest(u16 a, bool (*lies_that_way)(u32, u32, bool *), u32 ahead, u32 aside)
{
    u8 place;
    bool carry;

    BattleGfxStartNearest(a);
    for (place = 0; place != GROUP_PLACES; place++) {
        if (BattleGfxLookAtPlace(0, place) && lies_that_way(ahead, aside, &carry)) {
            BattleGfxKeepNearest(place, carry);
        }
    }
    return 0;
}

/*
 * @routine C1:7255 BattleGfxNearestAbove
 * WHAT IT DOES: Finds the nearest enemy of the group above the cursor.
 * HOW: Only those within an eighth of a turn to either side of straight up count.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
 */
u16 BattleGfxNearestAbove(u16 a)
{
    return find_nearest(a, lies_back, battle_nmi_scratch_11, battle_nmi_scratch_10);
}

/*
 * @routine C1:728F BattleGfxNearestBelow
 * WHAT IT DOES: Finds the nearest enemy of the group below the cursor.
 * HOW: Only those within an eighth of a turn to either side of straight down count.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
 */
u16 BattleGfxNearestBelow(u16 a)
{
    return find_nearest(a, lies_forth, battle_nmi_scratch_11, battle_nmi_scratch_10);
}

/*
 * @routine C1:72CB BattleGfxNearestLeft
 * WHAT IT DOES: Finds the nearest enemy of the group left of the cursor.
 * HOW: Only those within an eighth of a turn to either side of straight left count.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
 */
u16 BattleGfxNearestLeft(u16 a)
{
    return find_nearest(a, lies_back, battle_nmi_scratch_10, battle_nmi_scratch_11);
}

/*
 * @routine C1:7305 BattleGfxNearestRight
 * WHAT IT DOES: Finds the nearest enemy of the group right of the cursor.
 * HOW: Only those within an eighth of a turn to either side of straight right count.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, 0; $75, the place or $FF.
 */
u16 BattleGfxNearestRight(u16 a)
{
    return find_nearest(a, lies_forth, battle_nmi_scratch_10, battle_nmi_scratch_11);
}
