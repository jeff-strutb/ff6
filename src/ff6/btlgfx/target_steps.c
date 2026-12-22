/* The target cursor up and down: member by member in the party, to the nearest among enemies. */
#include "ff6.h"

/* The members who are there and may be chosen, of those in `among`. */
static u8 members_there(u8 among)
{
    among &= rd8(members_in_battle);
    among &= rd8(members_targetable_a);
    among &= rd8(members_targetable_b);
    among &= rd8(members_targetable_c);
    return among;
}

/*
 * @routine C1:7341 BattleGfxNextPlace
 * WHAT IT DOES: Moves the cursor one place on among the party.
 * HOW: Four places to a group; after the last comes the first of the party's other group.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxNextPlace(void)
{
    u8 place = (rd8(target_place) + 1) & 3;

    wr8(target_place, place);
    if (place == 0) {
        wr8(target_group, (rd8(target_group) + 2) & 3);
    }
}

/*
 * @routine C1:7357 BattleGfxPreviousPlace
 * WHAT IT DOES: Moves the cursor one place back among the party.
 * HOW: Before the first comes the last of the party's other group.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPreviousPlace(void)
{
    u8 place = (rd8(target_place) - 1) & 3;

    wr8(target_place, place);
    if (place == 3) {
        wr8(target_group, (rd8(target_group) - 2) & 3);
    }
}

/*
 * @routine C1:736F BattleGfxFigureAtCursor
 * WHAT IT DOES: Tells which figure stands at the cursor's place.
 * HOW: Four lists of six at $7A86, one for each group.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the figure's number, $FF for none;
 * y, the group; c, set if the sum of list and place went over 255; n, top bit of a.
 */
struct r_a8_y16_c_n BattleGfxFigureAtCursor(u16 a)
{
    u16 group = W(HI(a), rd8(target_group));
    u8 list = rd8(target_group_lists + group);
    bool carry = false;
    u8 at = add8(list, rd8(target_place), &carry);
    u8 figure = rd8(target_groups + W(HI(a), at));

    return (struct r_a8_y16_c_n){ figure, group, carry, (figure & 0x80) != 0 };
}

/* Steps from place to place until a member who can be chosen stands there, and takes him. */
static struct r_a16_c choose_next_member(u16 a, void (*step)(void))
{
    struct r_a8_y16_c_n at;
    u8 chosen;

    do {
        do {
            step();
            at = BattleGfxFigureAtCursor(a);
        } while (at.n);
        chosen = rd8(column_masks + at.y);
        chosen &= rd8(figure_bits + W(HI(a), at.a));
        chosen = members_there(chosen);
    } while (chosen == 0);

    wr8(target_members, chosen);
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
    return (struct r_a16_c){ W(HI(a), chosen), at.c };
}

/* Takes the enemy that the search has left in $75, if any. */
static struct r_a16_c choose_found_enemy(u16 a)
{
    struct r_a8_y16_c_n at;
    u8 place = rd8(nearest_place);
    u8 chosen;

    if (place == 0xFF) {
        return (struct r_a16_c){ W(HI(a), place), true };
    }
    wr8(target_place, place);
    at = BattleGfxFigureAtCursor(W(HI(a), place));
    chosen = rd8(column_masks + at.y);
    chosen &= rd8(enemies_seen);
    chosen &= rd8(figure_bits + W(HI(a), at.a));
    wr8(target_enemies, chosen);
    wr8(target_members, 0);
    wr8(several_targets_chosen, 0);
    return (struct r_a16_c){ W(HI(a), chosen), at.c };
}

/*
 * @routine C1:7381 BattleGfxTargetUp
 * WHAT IT DOES: The target cursor goes up.
 * HOW: Among the party to the member before, going round; among enemies to the nearest one
 * above, or nowhere.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the bit of who is chosen, or $FF for
 * no enemy above; c, set in that case.
 */
struct r_a16_c BattleGfxTargetUp(u16 a)
{
    u8 in_party = rd8(target_group) & 1;

    if (in_party != 0) {
        return choose_next_member(a, BattleGfxPreviousPlace);
    }
    return choose_found_enemy(BattleGfxNearestAbove(W(HI(a), in_party)));
}

/*
 * @routine C1:73D3 BattleGfxTargetDown
 * WHAT IT DOES: The target cursor goes down.
 * HOW: Among the party to the next member, going round; among enemies to the nearest one
 * below, or nowhere.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes. Exit: a, the bit of who is chosen, or $FF for
 * no enemy below; c, set in that case.
 */
struct r_a16_c BattleGfxTargetDown(u16 a)
{
    u8 in_party = rd8(target_group) & 1;

    if (in_party != 0) {
        return choose_next_member(a, BattleGfxNextPlace);
    }
    return choose_found_enemy(BattleGfxNearestBelow(W(HI(a), in_party)));
}
