/* The target cursor sideways: from the party to the enemies, and right among the enemies. */
#include "ff6.h"

/*
 * From left to right the groups are: enemies 0, party 1, enemies 2, party 3.
 * Each kind of formation fills some of them and has its own routine for each
 * way. $7ACE is the group the cursor is in and $7ACF the place there.
 */
enum { ENEMIES_LEFT = 0, PARTY_LEFT = 1, ENEMIES_RIGHT = 2, PARTY_RIGHT = 3 };

/* Targeting flag in $7A84: the cursor may not change sides. */
enum { ONE_SIDE_ONLY = 0x02 };

/* Of the members in the mask at `among`, those who are there and may be chosen. */
static u8 members_there(u32 among)
{
    u8 there = rd8(among);

    there &= rd8(members_in_battle);
    there &= rd8(members_targetable_a);
    there &= rd8(members_targetable_b);
    there &= rd8(members_targetable_c);
    return there;
}

/* Of the enemies in the mask at `among`, those who are there. */
static u8 enemies_there(u32 among)
{
    u8 there = rd8(among);

    there &= rd8(enemies_seen);
    return there;
}

static void choose_enemy(u16 enemy)
{
    wr8(target_enemies, LO(enemy));
    wr8(target_members, 0);
    wr8(several_targets_chosen, 0);
}

static void choose_member(u16 member)
{
    wr8(target_members, LO(member));
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
}

static struct r_a16_c answer(u16 high, u8 low, bool c)
{
    return (struct r_a16_c){ W(HI(high), low), c };
}

/*
 * @routine C1:7435 BattleGfxTargetRightFromPartyNone
 * WHAT IT DOES: Cursor right from a member, first kind of formation: nothing, as the party
 * stands furthest right.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetRightFromPartyNone(void)
{
}

/*
 * @routine C1:7436 BattleGfxTargetRightFromParty
 * WHAT IT DOES: Cursor right from a member, second and third kind of formation: to the
 * enemies on the right.
 * HOW: Goes to group 2 and takes the enemy furthest left there, if the command may change
 * sides. Else the cursor stays in group 1.
 * WAITS: no.
 * Entry: a, high byte passes through; c, too. Exit: a, the place in the group, or 1 if nobody
 * was taken; c, set if an enemy was taken, clear if none was found.
 */
struct r_a16_c BattleGfxTargetRightFromParty(u16 a, bool c)
{
    struct r_a16_x8_c found;

    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && enemies_there(column_masks + 2) != 0) {
        inc8(target_group);
        found = BattleGfxFindLeftmostOfRightEnemies();
        if (found.c) {
            choose_enemy(found.a);
            wr8(target_place, found.x);
            return answer(found.a, found.x, true);
        }
        a = found.a;
        c = false;
    }
    wr8(target_group, PARTY_LEFT);
    return answer(a, PARTY_LEFT, c);
}

/*
 * @routine C1:7460 BattleGfxTargetRightFromPartySplit
 * WHAT IT DOES: Cursor right from a member, fourth kind of formation, with the party on both
 * sides: to the enemies between, or to the members on the right.
 * HOW: From group 3 nothing is further right. The enemies are passed over when the command
 * may not change sides or none can be seen; an attempt at them that finds nobody does not
 * go on to the members. If nobody is taken the cursor stays in group 1.
 * WAITS: no.
 * Entry: a, high byte passes through. Exit: a, the place in the group, or the group stayed in;
 * c, set if somebody was taken and in group 3.
 */
struct r_a16_c BattleGfxTargetRightFromPartySplit(u16 a)
{
    u8 group = rd8(target_group);
    bool c = group >= PARTY_RIGHT;

    if (group == PARTY_RIGHT) {
        return answer(a, group, c);
    }
    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && enemies_there(column_masks + 2) != 0) {
        struct r_a16_x8_c enemy;

        wr8(target_group, ENEMIES_RIGHT);
        enemy = BattleGfxFindLeftmostOfRightEnemies();
        if (enemy.c) {
            choose_enemy(enemy.a);
            wr8(target_place, enemy.x);
            return answer(enemy.a, enemy.x, true);
        }
        a = enemy.a;
        c = false;
    } else if (members_there(column_masks + 3) != 0) {
        struct r_a16_x8_c member;

        wr8(target_group, PARTY_RIGHT);
        member = BattleGfxFindFirstOfRightMembers();
        if (member.c) {
            choose_member(member.a);
            wr8(target_place, member.x);
            return answer(member.a, member.x, true);
        }
        a = member.a;
        c = false;
    }
    wr8(target_group, PARTY_LEFT);
    return answer(a, PARTY_LEFT, c);
}

/*
 * @routine C1:74BC BattleGfxTargetLeftFromParty
 * WHAT IT DOES: Cursor left from a member, first and third kind of formation: to the enemies
 * on the left.
 * HOW: Goes to group 0 and takes the enemy furthest right there, if the command may change
 * sides. Else the cursor stays in group 1.
 * WAITS: no.
 * Entry: a, high byte passes through; c, too. Exit: a, the place in the group, or 1 if nobody
 * was taken; c, set if an enemy was taken, clear if none was found.
 */
struct r_a16_c BattleGfxTargetLeftFromParty(u16 a, bool c)
{
    struct r_a16_x8_c found;

    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && enemies_there(column_masks) != 0) {
        dec8(target_group);
        found = BattleGfxFindRightmostOfLeftEnemies();
        if (found.c) {
            choose_enemy(found.a);
            wr8(target_place, found.x);
            return answer(found.a, found.x, true);
        }
        a = found.a;
        c = false;
    }
    wr8(target_group, PARTY_LEFT);
    return answer(a, PARTY_LEFT, c);
}

/*
 * @routine C1:74E6 BattleGfxTargetLeftFromPartyNone
 * WHAT IT DOES: Cursor left from a member, second kind of formation: nothing, as the party
 * stands furthest left.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetLeftFromPartyNone(void)
{
}

/*
 * @routine C1:74E7 BattleGfxTargetLeftFromPartySplit
 * WHAT IT DOES: Cursor left from a member, fourth kind of formation, with the party on both
 * sides: to the enemies between, or to the members on the left.
 * HOW: From group 1 nothing is further left. The enemies are passed over when the command
 * may not change sides or none can be seen; an attempt at them that finds nobody does not
 * go on to the members. If nobody is taken the cursor stays in group 3.
 * WAITS: no.
 * Entry: a, high byte passes through. Exit: a, the place in the group, or the group stayed in;
 * c, set if somebody was taken, and as the compare with group 1 leaves it if nobody could be.
 */
struct r_a16_c BattleGfxTargetLeftFromPartySplit(u16 a)
{
    u8 group = rd8(target_group);
    bool c = group >= PARTY_LEFT;
    struct r_a16_x8_c found;

    if (group == PARTY_LEFT) {
        return answer(a, group, c);
    }
    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && enemies_there(column_masks + 2) != 0) {
        dec8(target_group);
        found = BattleGfxFindRightmostOfRightEnemies();
        if (found.c) {
            choose_enemy(found.a);
            wr8(target_place, found.x);
            return answer(found.a, found.x, true);
        }
        a = found.a;
        c = false;
    } else if (members_there(column_masks + 1) != 0) {
        wr8(target_group, PARTY_LEFT);
        found = BattleGfxFindFirstOfLeftMembers();
        if (found.c) {
            choose_member(found.a);
            wr8(target_place, found.x);
            return answer(found.a, found.x, true);
        }
        a = found.a;
        c = false;
    }
    wr8(target_group, PARTY_RIGHT);
    return answer(a, PARTY_RIGHT, c);
}

/* Takes the enemy that a search in the cursor's own group has left in $75, if any. */
static struct r_a16_c choose_nearest(u16 a)
{
    struct r_a8_y16_c_n at;
    u8 place = rd8(nearest_place);
    u8 chosen;

    if (place == 0xFF) {
        return answer(a, place, false);
    }
    wr8(target_place, place);
    at = BattleGfxFigureAtCursor(W(HI(a), place));
    chosen = rd8(column_masks + at.y);
    chosen &= rd8(figure_bits + W(HI(a), at.a));
    chosen &= rd8(enemies_seen);
    choose_enemy(chosen);
    return answer(a, chosen, true);
}

/*
 * @routine C1:7551 BattleGfxTargetEnemyRight
 * WHAT IT DOES: The cursor goes right to the nearest enemy of the same group.
 * HOW: Looks for it and takes it if there is one.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the enemy's bit, or $FF for none; c,
 * set if there was one.
 */
struct r_a16_c BattleGfxTargetEnemyRight(u16 a)
{
    return choose_nearest(BattleGfxNearestRight(a));
}

/*
 * @routine C1:7577 BattleGfxTargetEnemyLeft
 * WHAT IT DOES: The cursor goes left to the nearest enemy of the same group.
 * HOW: Looks for it and takes it if there is one.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the enemy's bit, or $FF for none; c,
 * set if there was one.
 */
struct r_a16_c BattleGfxTargetEnemyLeft(u16 a)
{
    return choose_nearest(BattleGfxNearestLeft(a));
}

/*
 * @routine C1:759D BattleGfxTargetRightFromEnemiesNone
 * WHAT IT DOES: Cursor right from an enemy, second kind of formation: only to another enemy,
 * as nobody of the party stands further right.
 * HOW: The search in the same group does it all.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: what the search hands back.
 */
struct r_a16_c BattleGfxTargetRightFromEnemiesNone(u16 a)
{
    return BattleGfxTargetEnemyRight(a);
}

/*
 * @routine C1:75A0 BattleGfxTargetRightFromEnemies
 * WHAT IT DOES: Cursor right from an enemy, first kind of formation: to another enemy, else
 * to the party on the right.
 * HOW: The party only if the command may change sides and somebody can be chosen.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
 * somebody was taken.
 */
struct r_a16_c BattleGfxTargetRightFromEnemies(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyRight(a);
    struct r_a16_x8_c found;
    u8 low;

    if (moved.c) {
        return moved;
    }
    low = rd8(targeting_flags) & ONE_SIDE_ONLY;
    if (low != 0 || members_there(column_masks + 1) == 0) {
        return answer(moved.a, low, false);
    }
    found = BattleGfxFindFirstOfLeftMembers();
    if (!found.c) {
        return (struct r_a16_c){ found.a, false };
    }
    choose_member(found.a);
    wr8(target_group, PARTY_LEFT);
    wr8(target_place, found.x);
    return answer(found.a, found.x, true);
}

/*
 * @routine C1:75D5 BattleGfxTargetRightFromEnemiesPincer
 * WHAT IT DOES: Cursor right from an enemy, third kind of formation, with enemies on both
 * sides of the party: to another enemy of the group, else to the party, else to the enemies
 * on the far side.
 * HOW: From group 2 nothing is further right. The party is passed over when the command may
 * not change sides or nobody can be chosen.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
 * somebody was taken.
 */
struct r_a16_c BattleGfxTargetRightFromEnemiesPincer(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyRight(a);
    struct r_a16_x8_c enemy;
    u16 high = moved.a;
    u8 group;

    if (moved.c) {
        return moved;
    }
    group = rd8(target_group);
    if (group != ENEMIES_LEFT) {
        return answer(high, group, false);
    }
    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && members_there(column_masks + 1) != 0) {
        struct r_a16_x8_c member = BattleGfxFindFirstOfLeftMembers();

        if (member.c) {
            choose_member(member.a);
            wr8(target_group, PARTY_LEFT);
            wr8(target_place, member.x);
            return answer(member.a, member.x, true);
        }
        high = member.a;
    }
    if (enemies_there(column_masks + 2) == 0) {
        return answer(high, 0, false);
    }
    enemy = BattleGfxFindLeftmostOfRightEnemies();
    if (!enemy.c) {
        return (struct r_a16_c){ enemy.a, false };
    }
    choose_enemy(enemy.a);
    wr8(target_place, enemy.x);
    wr8(target_group, ENEMIES_RIGHT);
    return answer(enemy.a, ENEMIES_RIGHT, true);
}

/*
 * @routine C1:762E BattleGfxTargetRightFromEnemiesSplit
 * WHAT IT DOES: Cursor right from an enemy, fourth kind of formation, with the party on both
 * sides: to another enemy, else to the members on the right.
 * HOW: The members only if the command may change sides and somebody can be chosen.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the last value worked with; c, set if
 * somebody was taken.
 */
struct r_a16_c BattleGfxTargetRightFromEnemiesSplit(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyRight(a);
    struct r_a16_x8_c found;
    u8 low;

    if (moved.c) {
        return moved;
    }
    low = rd8(targeting_flags) & ONE_SIDE_ONLY;
    if (low != 0 || members_there(column_masks + 3) == 0) {
        return answer(moved.a, low, false);
    }
    found = BattleGfxFindFirstOfRightMembers();
    if (!found.c) {
        return (struct r_a16_c){ found.a, false };
    }
    choose_member(found.a);
    wr8(target_group, PARTY_RIGHT);
    wr8(target_place, found.x);
    return answer(found.a, found.x, true);
}
