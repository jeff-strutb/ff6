/* Choosing a target in battle: the first figure of a group in the order the figures stand. */
#include "ff6.h"

/* Lists of six figure numbers each, $FF for an empty place, made when a formation is set up. */
enum {
    ENEMIES_FROM_LEFT = VER(0x7A9E, 0x7A6E),  /* by their left edges, leftmost first */
    ENEMIES_FROM_RIGHT = VER(0x7AA4, 0x7A74), /* by their right edges, rightmost first */
    MEMBERS_IN_ORDER = VER(0x7AC2, 0x7A92),
    PLACES = 6
};

/*
 * Goes through the list at `order` and hands back the first figure that is both in the group
 * at `group` and there to be chosen: A its bit, X its place in the group, carry set. Carry
 * clear when there is none.
 *
 * An original slip: when a figure of the group is not there, its number has taken the place of
 * the count, and A is 0. The search goes on through the group from the place after that
 * number, now looking for figure 0.
 */
static struct r_a16_x8_c first_in_group(u16 order, u32 group, bool party)
{
    u16 place = 0;
    u8 number = 0;

    wr16(battle_nmi_scratch_8, order);
    for (u16 turn = 0; turn != PLACES; turn++) {
        place = 0;
        number = rd8(AT(0x7E, rd16(battle_nmi_scratch_8)) + turn);
        if (number & 0x80) {
            continue;
        }
        do {
            if (number == rd8(group + place)) {
                u16 figure = number;

                wr16(battle_nmi_scratch_6, place);
                if (party) {
                    number = rd8(members_in_battle);
                    number &= rd8(members_targetable_a);
                    number &= rd8(members_targetable_b);
                    number &= rd8(members_targetable_c);
                } else {
                    number = rd8(enemies_seen);
                }
                number &= rd8(figure_bits + figure);
                if (number != 0) {
                    return (struct r_a16_x8_c){number, LO(rd16(battle_nmi_scratch_6)), true};
                }
                place = figure;
            }
            if (group == column_2_party) {
                /* a shift with no use, left over in this one group's search */
                wr8(battle_nmi_scratch_7, (u8)(rd8(battle_nmi_scratch_7) << 1));
            }
            place++;
        } while (place != PLACES);
    }
    return (struct r_a16_x8_c){number, (u8)place, false};
}

/*
 * @routine C1:791F BattleGfxFindRightmostOfLeftEnemies
 * WHAT IT DOES: Finds the enemy who stands furthest right in the left group of enemies.
 * HOW: Hands the list of enemies from the right to the search in group 0.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:796D.
 */
struct r_a16_x8_c BattleGfxFindRightmostOfLeftEnemies(void)
{
    return BattleGfxFindInLeftEnemies(ENEMIES_FROM_RIGHT);
}

/*
 * @routine C1:7931 BattleGfxFindLeftmostOfRightEnemies
 * WHAT IT DOES: Finds the enemy who stands furthest left in the right group of enemies.
 * HOW: Hands the list of enemies from the left to the search in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:7999.
 */
struct r_a16_x8_c BattleGfxFindLeftmostOfRightEnemies(void)
{
    return BattleGfxFindInRightEnemies(ENEMIES_FROM_LEFT);
}

/*
 * @routine C1:7937 BattleGfxFindRightmostOfRightEnemies
 * WHAT IT DOES: Finds the enemy who stands furthest right in the right group of enemies.
 * HOW: Hands the list of enemies from the right to the search in group 2.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:7999.
 */
struct r_a16_x8_c BattleGfxFindRightmostOfRightEnemies(void)
{
    return BattleGfxFindInRightEnemies(ENEMIES_FROM_RIGHT);
}

/*
 * @routine C1:793D BattleGfxFindFirstOfLeftMembers
 * WHAT IT DOES: Finds the first member in the left group of the party.
 * HOW: Hands the list of members in their order to the search in group 1.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:79C5.
 */
struct r_a16_x8_c BattleGfxFindFirstOfLeftMembers(void)
{
    return BattleGfxFindInLeftMembers(MEMBERS_IN_ORDER);
}

/*
 * @routine C1:7955 BattleGfxFindFirstOfRightMembers
 * WHAT IT DOES: Finds the first member in the right group of the party.
 * HOW: Hands the list of members in their order to the search in group 3.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:79FD.
 */
struct r_a16_x8_c BattleGfxFindFirstOfRightMembers(void)
{
    return BattleGfxFindInRightMembers(MEMBERS_IN_ORDER);
}

/*
 * @routine C1:796D BattleGfxFindInLeftEnemies
 * WHAT IT DOES: The first enemy of a list who is in group 0 and there to be chosen.
 * HOW: For each number in the list looks through the six places of the group at $7A86, and
 * tests the enemy's bit in $0092.
 * WAITS: no.
 * Entry: X the list, in bank $7E.
 * Exit: carry set: A the enemy's bit, X its place in the group. Carry clear: nobody.
 */
struct r_a16_x8_c BattleGfxFindInLeftEnemies(u16 x)
{
    return first_in_group(x, target_groups, false);
}

/*
 * @routine C1:7999 BattleGfxFindInRightEnemies
 * WHAT IT DOES: The first enemy of a list who is in group 2 and there to be chosen.
 * HOW: As C1:796D, with the group at $7A92.
 * WAITS: no.
 * Entry: X the list, in bank $7E. Exit: as C1:796D.
 */
struct r_a16_x8_c BattleGfxFindInRightEnemies(u16 x)
{
    return first_in_group(x, column_3_enemies, false);
}

/*
 * @routine C1:79C5 BattleGfxFindInLeftMembers
 * WHAT IT DOES: The first member of a list who is in group 1 and may be chosen.
 * HOW: As C1:796D, with the group at $7A8C and the members' four masks. It also shifts $0038
 * left at each step, which nothing uses.
 * WAITS: no.
 * Entry: X the list, in bank $7E.
 * Exit: carry set: A the member's bit, X the place in the group. Carry clear: nobody.
 */
struct r_a16_x8_c BattleGfxFindInLeftMembers(u16 x)
{
    return first_in_group(x, column_2_party, true);
}

/*
 * @routine C1:79FD BattleGfxFindInRightMembers
 * WHAT IT DOES: The first member of a list who is in group 3 and may be chosen.
 * HOW: As C1:79C5, with the group at $7A98 and without the shift.
 * WAITS: no.
 * Entry: X the list, in bank $7E. Exit: as C1:79C5.
 */
struct r_a16_x8_c BattleGfxFindInRightMembers(u16 x)
{
    return first_in_group(x, column_4_party, true);
}
