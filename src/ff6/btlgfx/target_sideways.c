/* Choosing a target in battle: the cursor goes sideways from one group of figures to the next. */
#include "ff6.h"

/*
 * The figures stand in four groups from left to right: enemies in groups 0 and 2, party
 * members in 1 and 3. Which of them are filled depends on the formation ($201F). $7ACE is
 * the group the cursor is in, $7ACF its place in that group, $7B7D and $7B7E a bit for each
 * member and each enemy that is chosen, $7B7F not 0 when more than one is.
 */
enum {
    ENEMIES_LEFT = 0,
    PARTY_LEFT = 1,
    ENEMIES_RIGHT = 2,
    ONE_SIDE_ONLY = 0x02 /* targeting flag: the cursor may not change sides */
};

/* Of the members in `among`, those who are there and may be chosen. */
static u8 members_there(u8 among)
{
    among &= rd8(members_in_battle);
    among &= rd8(members_targetable_a);
    among &= rd8(members_targetable_b);
    among &= rd8(members_targetable_c);
    return among;
}

/* The member just found becomes the only target, in the left party group. */
static struct r_a16_c choose_member(struct r_a16_x8_c found)
{
    wr8(target_members, LO(found.a));
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
    wr8(target_group, PARTY_LEFT);
    wr8(target_place, found.x);
    return (struct r_a16_c){W(HI(found.a), found.x), true};
}

/*
 * @routine C1:7663 BattleGfxTargetLeftFormation0
 * WHAT IT DOES: Cursor left from an enemy, first kind of formation: only to another enemy,
 * as nobody of the party stands further left.
 * HOW: The search among the enemies of the same group does it all.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: what the search hands back.
 */
struct r_a16_c BattleGfxTargetLeftFormation0(u16 a)
{
    return BattleGfxTargetEnemyLeft(a);
}

/*
 * @routine C1:7666 BattleGfxTargetLeftFormation1
 * WHAT IT DOES: Cursor left from an enemy, second kind of formation: to another enemy, or
 * across to the party, which stands left of them.
 * HOW: If no enemy is further left and the attack may change sides, the member who stands
 * furthest right in group 1 is taken. If there is none the cursor stays in group 2.
 * WAITS: no.
 * Entry: the high byte of A is passed on.
 * Exit: A the place in the group, or 2 when no member was taken; carry set when the search
 * among the enemies or among the members found somebody.
 */
struct r_a16_c BattleGfxTargetLeftFormation1(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyLeft(a);
    u8 high = HI(moved.a);

    if (!moved.c && (rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && members_there(rd8(column_masks + 1)) != 0) {
        struct r_a16_x8_c found;

        dec8(target_group);
        found = BattleGfxFindFirstOfLeftMembers();
        if (found.c) {
            return choose_member(found);
        }
        high = HI(found.a);
    }
    wr8(target_group, ENEMIES_RIGHT);
    return (struct r_a16_c){W(high, ENEMIES_RIGHT), moved.c};
}

/*
 * @routine C1:76A4 BattleGfxTargetLeftFormation2
 * WHAT IT DOES: Cursor left from an enemy, third kind of formation, with enemies on both
 * sides of the party: to another enemy of the group, else to the party, else to the enemies
 * on the far side.
 * HOW: From group 0 nothing is further left. The party is passed over when the attack may
 * not change sides or when no member can be chosen.
 * WAITS: no.
 * Entry: the high byte of A is passed on.
 * Exit: A the last value worked with, carry set when a new target was found.
 */
struct r_a16_c BattleGfxTargetLeftFormation2(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyLeft(a);
    struct r_a16_x8_c enemy;
    u8 high = HI(moved.a);
    u8 enemies;

    if (moved.c) {
        return moved;
    }
    if (rd8(target_group) == ENEMIES_LEFT) {
        return (struct r_a16_c){W(high, 0), false};
    }
    if ((rd8(targeting_flags) & ONE_SIDE_ONLY) == 0 && members_there(rd8(column_masks + 1)) != 0) {
        struct r_a16_x8_c found = BattleGfxFindFirstOfLeftMembers();

        if (found.c) {
            return choose_member(found);
        }
        high = HI(found.a);
    }
    enemies = rd8(column_masks);
    enemies &= rd8(enemies_seen);
    if (enemies == 0) {
        return (struct r_a16_c){W(high, 0), false};
    }
    enemy = BattleGfxFindRightmostOfLeftEnemies();
    if (!enemy.c) {
        return (struct r_a16_c){enemy.a, false};
    }
    wr8(target_enemies, LO(enemy.a));
    wr8(target_members, 0);
    wr8(several_targets_chosen, 0);
    wr8(target_group, ENEMIES_LEFT);
    wr8(target_place, enemy.x);
    return (struct r_a16_c){W(HI(enemy.a), enemy.x), true};
}

/*
 * @routine C1:76FB BattleGfxTargetLeftFormation3
 * WHAT IT DOES: Cursor left from an enemy, fourth kind of formation, with the party on both
 * sides of the enemies: to another enemy, or to the members on the left.
 * HOW: The same search as in the second kind, but the group is left as it is when nobody is
 * found.
 * WAITS: no.
 * Entry: the high byte of A is passed on.
 * Exit: A the last value worked with, carry set when a new target was found.
 */
struct r_a16_c BattleGfxTargetLeftFormation3(u16 a)
{
    struct r_a16_c moved = BattleGfxTargetEnemyLeft(a);
    struct r_a16_x8_c found;
    u8 barred;

    if (moved.c) {
        return moved;
    }
    barred = rd8(targeting_flags) & ONE_SIDE_ONLY;
    if (barred != 0) {
        return (struct r_a16_c){W(HI(moved.a), barred), false};
    }
    if (members_there(rd8(column_masks + 1)) == 0) {
        return (struct r_a16_c){W(HI(moved.a), 0), false};
    }
    found = BattleGfxFindFirstOfLeftMembers();
    if (!found.c) {
        return (struct r_a16_c){found.a, false};
    }
    return choose_member(found);
}

/*
 * @routine C1:7730 BattleGfxTargetLeft
 * WHAT IT DOES: Left on the pad while a target is chosen.
 * HOW: One table of routines for when the cursor is on the party (odd group), one for when it
 * is on the enemies; the kind of formation picks the routine.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: what the routine hands back.
 */
struct r_a16_c BattleGfxTargetLeft(u16 a)
{
    bool on_party = (rd8(target_group) & 1) != 0;
    u8 formation = rd8(battle_formation_kind);
    u16 index = W(HI(a), formation << 1);

    if (on_party) {
        return BattleGfxTargetLeftPartyTable(index, index, formation >> 7);
    }
    return BattleGfxTargetLeftEnemyTable(index, index);
}

/*
 * @routine C1:7747 BattleGfxTargetRight
 * WHAT IT DOES: Right on the pad while a target is chosen.
 * HOW: As for left, with the second half of each table.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: what the routine hands back.
 */
struct r_a16_c BattleGfxTargetRight(u16 a)
{
    bool on_party = (rd8(target_group) & 1) != 0;
    u8 formation = rd8(battle_formation_kind);
    u16 index = W(HI(a), formation << 1);

    if (on_party) {
        return BattleGfxTargetRightPartyTable(index, index, formation >> 7);
    }
    return BattleGfxTargetRightEnemyTable(index, index);
}
