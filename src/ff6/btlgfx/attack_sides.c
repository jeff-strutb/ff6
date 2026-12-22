/* Who stands on which side in a battle, and the lists the target hand moves through. */
#include "ff6.h"

enum {
    ENEMIES = 6,
    MEMBERS = 4,
    PLACES = 12,          /* bytes of a table with one word for each enemy */
    FIGURE_WIDTH = 0x20,  /* hand's distance for a party member on the left */
    NOBODY = 0xFF,
    SORT_BYTES = 24,      /* six pairs of a place and a number */
    BATTLE_PLACED_BY_SIZE = 0x023F
};

/* An enemy's width in pixels. */
static u8 width_of(u16 enemy)
{
    return (u8)(rd8(enemy_size_tiles + enemy) << 3);
}

/* Makes an enemy look the other way than it was drawn to. */
static void turn_around(u16 enemy)
{
    u8 facing = rd8(enemy_facing + enemy);

    facing ^= rd8(enemy_mirror_now + enemy);
    wr8(enemy_facing + enemy, facing ^ 1);
}

/* Fills a list with 0, 1, 2 and so on. */
static void number_list(u32 list, u8 count)
{
    u8 i;

    for (i = 0; i != count; i++) {
        wr8(list + i, i);
    }
}

/*
 * @routine C1:1442 BattleGfxClearSideLists
 * WHAT IT DOES: Empties the lists of who stands where, before a battle's figures are
 * arranged.
 * HOW: The screen has up to four columns, from left to right: enemies ($7A86), party
 * ($7A8C), enemies ($7A92), party ($7A98), six numbers each, $FF for nobody. The hand's
 * distance from each enemy ($807B) is cleared too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearSideLists(void)
{
    u16 i;

    for (i = 0; i != 4 * ENEMIES; i++) {
        wr8(target_groups + i, NOBODY);
    }
    for (i = 0; i != PLACES; i++) {
        wr8(enemy_hand_offset + i, 0);
    }
}

/*
 * @routine C1:145A BattleGfxListEnemiesLeft
 * WHAT IT DOES: Puts all six enemies into the leftmost column.
 * HOW: Numbers 0 to 5 at $7A86.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxListEnemiesLeft(void)
{
    number_list(target_groups, ENEMIES);
}

/*
 * @routine C1:1467 BattleGfxListEnemiesRight
 * WHAT IT DOES: Puts all six enemies into the third column, right of a party column.
 * HOW: Numbers 0 to 5 at $7A92.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxListEnemiesRight(void)
{
    number_list(column_3_enemies, ENEMIES);
}

/*
 * @routine C1:1474 BattleGfxListPartyTogether
 * WHAT IT DOES: Puts the four party members into the second column.
 * HOW: Numbers 0 to 3 at $7A8C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxListPartyTogether(void)
{
    number_list(column_2_party, MEMBERS);
}

/*
 * @routine C1:1481 BattleGfxArrangeFrontAttack
 * WHAT IT DOES: Arranges an ordinary battle: enemies left, party right.
 * HOW: The hand stands at the right edge of an enemy, its width away from the corner.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxArrangeFrontAttack(void)
{
    u16 i;

    BattleGfxListEnemiesLeft();
    BattleGfxListPartyTogether();
    for (i = 0; i != PLACES; i += 2) {
        wr8(enemy_hand_offset + i, width_of(i));
    }
}

/*
 * @routine C1:149A BattleGfxArrangeBackAttack
 * WHAT IT DOES: Arranges a back attack: party left, enemies right.
 * HOW: The formation is mirrored: an enemy's corner becomes 256 less its place less its
 * width, and it turns round. The hand now stands at the party's right edges.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxArrangeBackAttack(void)
{
    u16 i;
    u8 x;

    BattleGfxListEnemiesRight();
    BattleGfxListPartyTogether();
    for (i = 0; i != 2 * MEMBERS; i += 2) {
        wr8(member_hand_offset + i, FIGURE_WIDTH);
    }
    for (i = 0; i != PLACES; i += 2) {
        wr8(display_scratch_1, width_of(i));
        x = (u8)-rd8(enemy_left_x + i);
        x -= rd8(display_scratch_1);
        wr8(enemy_left_x + i, x);
        turn_around(i);
    }
}

/*
 * @routine C1:14D7 BattleGfxArrangePincerAttack
 * WHAT IT DOES: Arranges a pincer attack: the party in the middle, enemies on both sides.
 * HOW: An enemy whose right edge lies at 104 or further right goes over to the right
 * side, mirrored, 64 pixels nearer to the edge, and turned round. The others stay left.
 * $0010 and $0012 count the two lists, $0016 is the enemy's number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxArrangePincerAttack(void)
{
    enum { MIDDLE = 0x68, OUTWARD = 0x40 };
    u16 i, place;
    u8 x;

    BattleGfxListPartyTogether();
    wr8(display_scratch_1, 0);
    wr8(display_scratch_2, 0);
    wr8(display_scratch_4, 0);
    for (i = 0; i != PLACES; i += 2) {
        wr8(display_scratch_3, width_of(i));
        x = rd8(enemy_left_x + i);
        x += rd8(display_scratch_3);
        if (x >= MIDDLE) {
            x = (u8)(rd8(enemy_left_x + i) - OUTWARD);
            x += rd8(display_scratch_3);
            wr8(enemy_left_x + i, (u8)-x);
            turn_around(i);
            place = rd8(display_scratch_2);
            wr8(column_3_enemies + place, rd8(display_scratch_4));
            inc8(display_scratch_2);
        } else {
            wr8(enemy_hand_offset + i, rd8(display_scratch_3));
            place = rd8(display_scratch_1);
            wr8(target_groups + place, rd8(display_scratch_4));
            inc8(display_scratch_1);
        }
        inc8(display_scratch_4);
    }
}

/*
 * @routine C1:1533 BattleGfxArrangeSideAttack
 * WHAT IT DOES: Arranges a side attack: the enemies in the middle, the party on both
 * sides, members 2 and 3 left and members 0 and 1 right.
 * HOW: Every enemy moves 48 pixels right. One whose middle is still in the left half of
 * the screen turns round; one in the right half has the hand at its right edge.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxArrangeSideAttack(void)
{
    enum { TO_THE_MIDDLE = 0x30, RIGHT_HALF = 0x80 };
    u16 i;
    u8 width, x;

    BattleGfxListEnemiesRight();
    wr8(column_4_party, 0);
    wr8(column_4_party + 1, 1);
    wr8(column_2_party, 2);
    wr8(column_2_party + 1, 3);
    wr8(member_hand_offset + 4, FIGURE_WIDTH);
    wr8(member_hand_offset + 6, FIGURE_WIDTH);
    for (i = 0; i != PLACES; i += 2) {
        width = width_of(i);
        wr8(display_scratch_2, width);
        wr8(display_scratch_1, width >> 1);
        x = (u8)(rd8(enemy_left_x + i) + TO_THE_MIDDLE);
        wr8(enemy_left_x + i, x);
        x += rd8(display_scratch_1);
        if (x & RIGHT_HALF) {
            wr8(enemy_hand_offset + i, rd8(display_scratch_2));
        } else {
            turn_around(i);
        }
    }
}

/*
 * @routine C1:1588 BattleGfxArrangeSides
 * WHAT IT DOES: Places enemies and party for the kind of attack this battle is, makes the
 * lists the target hand uses, and tells the battle program which enemies are on which
 * side.
 * HOW: $201F is the kind: front, back, pincer or side. Battle $23F has its one enemy put
 * by its size instead: halfway across a width of 128, 24 further right, its feet at 128
 * and up or down from there by one of four steps, or its top at 0 for enemies whose
 * entry in the table at EC:E800 is 0. That table is looked up with the low byte of the
 * enemy's number only.
 * WAITS: no.
 * Entry: nothing. Exit: the last value used; the callers want its high byte, 0.
 */
u16 BattleGfxArrangeSides(void)
{
    enum { GROUND = 0x80, ACROSS = 0x18 };
    u16 i, high;
    u8 sides, step, y, x;

    BattleGfxClearSideLists();
    wr8(column_masks, 0);
    wr8(column_masks + 1, 0);
    wr8(column_masks + 2, 0);
    wr8(column_masks + 3, 0);
    for (i = 0; i != PLACES; i++) {
        wr8(enemy_facing + i, 0);
    }
    BattleGfxArrangeByKind((u8)(rd8(battle_formation_kind) << 1));
    high = BattleGfxListTargets() & 0xFF00;
    wr8(enemies_on_left, rd8(column_masks));
    sides = rd8(column_masks + 2);
    wr8(enemies_on_right, sides);
    if (rd16(battle_formation) != BATTLE_PLACED_BY_SIZE) {
        return high | sides;
    }

    wr8(display_scratch_1, width_of(0));
    wr8(display_scratch_2, (u8)(rd8(enemy_size_tiles + 1) << 3));
    y = (u8)(GROUND - rd8(display_scratch_2));
    wr16(enemy_top_y, high | y);
    step = rd8(size_placed_step_choice + (high | rd8(formation_enemy_numbers)));
    if (step == 0) {
        wr8(enemy_top_y, 0);
    } else {
        step--;
        y = rd8(enemy_top_y);
        y += rd8(size_placed_steps + (high | step));
        wr8(enemy_top_y, y);
    }
    x = (u8)(GROUND - rd8(display_scratch_1));
    x = (u8)((x >> 1) + ACROSS);
    wr16(enemy_left_x, high | x);
    return high | x;
}

/*
 * @routine C1:1604 BattleGfxArrangeByKind
 * WHAT IT DOES: Goes to the arrangement for the kind of attack.
 * HOW: A table of four: front, back, pincer, side.
 * WAITS: no.
 * Entry: the kind times 2. Exit: nothing.
 */
void BattleGfxArrangeByKind(u16 kind_offset)
{
    BattleGfxArrangeByKindTable(kind_offset);
}

/* Each enemy's near edge into the pairs to sort. */
static void take_near_edges(u32 edges)
{
    u16 i;

    for (i = 0; i != ENEMIES; i++) {
        wr16(target_sort_pairs + i * 4, rd16(edges + i * 2));
    }
}

/* The same with each enemy's far edge: its near one and its size. */
static void take_far_edges(u32 edges, u32 sizes)
{
    u16 i, edge;

    for (i = 0; i != ENEMIES; i++) {
        edge = (u16)((rd16(sizes + i * 2) & 0x00FF) << 3);
        edge += rd16(edges + i * 2);
        wr16(target_sort_pairs + i * 4, edge);
    }
}

/* The sorted numbers into a list, first to last. */
static void store_rising(u32 list)
{
    u16 i;

    for (i = 0; i != ENEMIES; i++) {
        wr8(list + i, rd8(target_sort_pairs + 2 + i * 4));
    }
}

/* The sorted numbers into a list, last to first. */
static void store_falling(u32 list)
{
    u16 i;

    for (i = 0; i != ENEMIES; i++) {
        wr8(list + ENEMIES - 1 - i, rd8(target_sort_pairs + 2 + i * 4));
    }
}

/* Adds the figure at a column's place to the column's mask. Gives back the last value used. */
static u8 add_to_mask(u32 place, u32 mask)
{
    u8 bits = rd8(place);

    if (!(bits & 0x80)) {
        bits = rd8(figure_bits + bits);
        bits |= rd8(mask);
        wr8(mask, bits);
    }
    return bits;
}

/*
 * @routine C1:1607 BattleGfxListTargets
 * WHAT IT DOES: Makes the lists that say who comes next when the target hand moves right,
 * left, down or up, and the four masks of who stands in each column.
 * HOW: Eight lists of six from $7A9E. The enemies' four are their numbers sorted by left
 * edge, by right edge (backward), by upper edge and by lower edge (backward). The party
 * stands in a fixed order, so its lists are 0 to 3 and 3 to 0, twice. The masks at $7B79
 * have a bit for each number in the columns' lists.
 * WAITS: no.
 * Entry: nothing. Exit: the last value used, below 256.
 */
u16 BattleGfxListTargets(void)
{
    u16 i;
    u8 number, last = 0;

    for (i = 0; i != 0x30; i++) {
        wr8(enemies_by_left_edge + i, NOBODY);
    }
    wr8(display_scratch_1, 0);
    wr8(display_scratch_2, MEMBERS - 1);
    for (i = 0; i != MEMBERS; i++) {
        number = rd8(display_scratch_1);
        wr8(party_forward_a + i, number);
        wr8(party_forward_b + i, number);
        number = rd8(display_scratch_2);
        wr8(party_backward_a + i, number);
        wr8(party_backward_b + i, number);
        inc8(display_scratch_1);
        dec8(display_scratch_2);
    }

    take_near_edges(enemy_left_x);
    BattleGfxSortTargets();
    store_rising(enemies_by_left_edge);
    take_far_edges(enemy_left_x, enemy_size_tiles);
    BattleGfxSortTargets();
    store_falling(enemies_by_right_edge);
    take_near_edges(enemy_top_y);
    BattleGfxSortTargets();
    store_rising(enemies_by_top_edge);
    take_far_edges(enemy_top_y, enemy_size_tiles + 1);
    BattleGfxSortTargets();
    store_falling(enemies_by_bottom_edge);

    for (i = 0; i != ENEMIES; i++) {
        (void)add_to_mask(target_groups + i, column_masks);
        (void)add_to_mask(column_2_party + i, column_masks + 1);
        (void)add_to_mask(column_3_enemies + i, column_masks + 2);
        last = add_to_mask(column_4_party + i, column_masks + 3);
    }
    return last;
}

/* Changes over a word of one pair with the same word of the next. */
static void swap_words(u32 place, u32 next_place)
{
    u16 next = rd16(next_place);

    wr16(next_place, rd16(place));
    wr16(place, next);
}

/*
 * @routine C1:1752 BattleGfxSortTargets
 * WHAT IT DOES: Sorts the six enemies by the places at $7AD0, smallest first.
 * HOW: Pairs of a place and a number, numbered 0 to 5 here; neighbours change over until
 * a pass finds nothing to change. Places compare without a sign. $0014 counts a pass's
 * changes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSortTargets(void)
{
    u16 i, here;

    wr16(display_scratch_1, 0);
    for (i = 0; i != SORT_BYTES; i += 4) {
        wr16(target_sort_pairs + 2 + i, rd16(display_scratch_1));
        inc16(display_scratch_1);
    }
    do {
        wr16(display_scratch_3, 0);
        for (i = 0; i != SORT_BYTES - 4; i += 4) {
            here = rd16(target_sort_pairs + i);
            if (here > rd16(target_sort_pairs + 4 + i)) {
                inc16(display_scratch_3);
                swap_words(target_sort_pairs + i, target_sort_pairs + 4 + i);
                swap_words(target_sort_pairs + 2 + i, target_sort_pairs + 6 + i);
            }
        }
    } while (rd16(display_scratch_3) != 0);
}
