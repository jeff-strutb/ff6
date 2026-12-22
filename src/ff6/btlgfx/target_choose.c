/* Choosing whom a command is for: buttons, the cursor that goes round by itself, the order. */
#include "ff6.h"

/*
 * $7ACE is the group the cursor is in (even ones enemies, odd ones the party),
 * $7B79 on what each group can offer. The choice so far is a bit for each
 * member in $7B7D and for each enemy in $7B7E; $7B7F is not 0 when a whole
 * group is chosen. A finished choice goes into one of four command records of
 * eight bytes at $2BAE.
 */

/* The targeting flags in $7A84. */
enum {
    CAN_MOVE = 0x01,
    BOTH_SIDES = 0x04,
    WHOLE_GROUP = 0x08,
    AT_ONCE = 0x10,
    CAN_SPREAD = 0x20,
    GOES_ROUND = 0x80
};

/* What the buttons are in $04 and $05, and the bit for "yes" and "no" in $04 and $09. */
enum {
    PAD_RIGHT = 0x01,
    PAD_LEFT = 0x02,
    PAD_DOWN = 0x04,
    PAD_UP = 0x08,
    PAD_SHOULDERS = 0x30,
    PAD_TOP_BIT = 0x80
};

/* The members who are there and may be chosen. */
static u8 members_there(void)
{
    u8 there = rd8(members_in_battle);

    there &= rd8(members_targetable_a);
    there &= rd8(members_targetable_b);
    there &= rd8(members_targetable_c);
    return there;
}

static struct r_a16_c answer(u16 high, u8 low, bool c)
{
    return (struct r_a16_c){ W(HI(high), low), c };
}

/*
 * @routine C1:6D53 BattleGfxCommandRecord
 * WHAT IT DOES: Finds the command record to fill next.
 * HOW: The low two bits of the count at $7B80, times eight.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into the offset. Exit: y, the record's offset from
 * $2BAE; c, always clear.
 */
struct r_y16_c BattleGfxCommandRecord(u16 a)
{
    u8 record = (rd8(command_records_filled) & 3) << 3;

    return (struct r_y16_c){ W(HI(a), record), false };
}

/*
 * @routine C1:6D6D BattleGfxCanChooseGroup
 * WHAT IT DOES: Tells whether a group's side has anybody who can be chosen.
 * HOW: Odd groups ask the four masks of the party, even ones the mask of the enemies.
 * WAITS: no.
 * Entry: the group. Exit: a, the group within 0 to 3; c, set if somebody is there.
 */
struct r_a8_c BattleGfxCanChooseGroup(u8 a)
{
    u8 group = a & 3;
    u8 there = (group & 1) != 0 ? members_there() : rd8(enemies_seen);

    return (struct r_a8_c){ group, there != 0 };
}

/* Chooses everybody of the group the cursor is in. */
static void choose_group(u16 high)
{
    u8 side = rd8(target_group) & 1;
    u16 group = W(HI(high), rd8(target_group));
    u8 chosen;

    if (side != 0) {
        chosen = members_there();
        chosen &= rd8(column_masks + group);
        wr8(target_members, chosen);
    } else {
        chosen = rd8(enemies_seen);
        chosen &= rd8(column_masks + group);
        wr8(target_enemies, chosen);
    }
    wr8(several_targets_chosen, 1);
}

/* The choice is forgotten and the menu goes on at the step kept in $7A83. */
static u8 forget_choice(void)
{
    u8 step;

    wr8(target_members, 0);
    wr8(target_enemies, 0);
    wr8(several_targets_chosen, 0);
    step = rd8(step_after_targets);
    wr8(menu_steps, step);
    return step;
}

static struct r_a16_c give_up(u16 high, bool c)
{
    u8 step = forget_choice();

    wr8(first_target_taken, 0);
    return answer(high, step, c);
}

static struct r_a16_c take_choice(u16 high)
{
    struct r_a16_c stored = BattleGfxStoreCommand(high);
    u8 low;

    (void)forget_choice();
    low = rd8(two_targets_wanted);
    if (low != 0) {
        low = rd8(first_target_taken);
        if (low == 0) {
            inc8(first_target_taken);
            return answer(stored.a, 0, stored.c);
        }
    }
    inc8(menu_close_asked);
    inc8(command_records_filled);
    return answer(stored.a, low, stored.c);
}

enum round_step { ROUND_GOES_ON, ROUND_STOPS, ROUND_IS_OVER };

/* The cursor that goes round by itself, from figure to figure over both sides. */
static enum round_step go_round(u16 high)
{
    u8 found;

    if (rd8(roulette_resting) != 0) {
        return dec8(roulette_count) != 0 ? ROUND_GOES_ON : ROUND_IS_OVER;
    }
    if (rd8(roulette_slowing) != 0) {
        if ((rd8(battle_clock) & 7) != 0) {
            return ROUND_GOES_ON;
        }
        if (dec8(roulette_count) == 0) {
            wr8(roulette_resting, 1);
            wr8(roulette_count, 0x20);
            wr8(several_targets_chosen, 1);
            return ROUND_STOPS;
        }
    } else if ((rd8(battle_clock) & 3) != 0) {
        return ROUND_GOES_ON;
    }

    for (;;) {
        inc8(sound_hand_moves_asked);
        inc8(roulette_figure);
        if ((rd8(roulette_figure) & 8) != 0) {
            u16 figure = W(HI(high), rd8(roulette_figure) & 7);

            found = members_there();
            found &= rd8(number_bits + figure);
            if (found != 0) {
                wr8(target_members, found);
                wr8(target_enemies, 0);
                return ROUND_GOES_ON;
            }
        } else {
            u16 figure = W(HI(high), rd8(roulette_figure) & 7);

            found = rd8(number_bits + figure);
            found &= rd8(enemies_seen);
            if (found != 0) {
                wr8(target_enemies, found);
                wr8(target_members, 0);
                return ROUND_GOES_ON;
            }
        }
    }
}

/* Left or right with a command for whole groups: true if the cursor went to another side. */
static bool change_group(bool *c)
{
    struct r_a8_c other;
    bool to_left, on_right;
    u8 group;

    if ((rd8(battle_pad_repeating + 1) & (PAD_LEFT | PAD_RIGHT)) == 0) {
        return false;
    }
    inc8(sound_hand_moves_asked);
    to_left = (rd8(battle_pad_repeating + 1) & PAD_LEFT) != 0;
    on_right = (rd8(target_group) & 2) != 0;
    if (to_left != on_right) {
        return false;
    }
    group = rd8(target_group);
    other = BattleGfxCanChooseGroup((u8)(to_left ? group - 2 : group + 2));
    *c = other.c;
    if (!other.c) {
        return false;
    }
    wr8(target_group, other.a);
    return true;
}

/* The player's buttons move the cursor. */
static struct r_a16_c steer(u16 high, bool c)
{
    u8 way;

    way = rd8(battle_nmi_scratch_6) & (CAN_MOVE | BOTH_SIDES | WHOLE_GROUP);
    c = way >= WHOLE_GROUP;
    if (way == WHOLE_GROUP && change_group(&c)) {
        choose_group(high);
        return answer(high, 0, c);
    }
    if ((rd8(battle_nmi_scratch_6) & CAN_MOVE) == 0) {
        return answer(high, 0, c);
    }

    way = rd8(battle_pad_repeating) & PAD_SHOULDERS;
    if (way != 0) {
        c = way >= PAD_SHOULDERS;
        if (way != PAD_SHOULDERS) {
            inc8(sound_hand_moves_asked);
            if ((rd8(battle_nmi_scratch_6) & CAN_SPREAD) != 0) {
                choose_group(high);
                return answer(high, 0, c);
            }
        }
    }

    if ((rd8(battle_pad_repeating + 1) & 0x0F) != 0) {
        inc8(sound_hand_moves_asked);
    }
    way = rd8(battle_pad_repeating + 1);
    switch (way) {
    case PAD_UP:
        return BattleGfxTargetUp(W(HI(high), way));
    case PAD_DOWN:
        return BattleGfxTargetDown(W(HI(high), way));
    case PAD_LEFT:
        return BattleGfxTargetLeft(W(HI(high), way));
    case PAD_RIGHT:
        return BattleGfxTargetRight(W(HI(high), way));
    default:
        return answer(high, 0, way != 0);
    }
}

/*
 * @routine C1:6D8D BattleGfxStepChooseTarget
 * WHAT IT DOES: The menu's step while a target is being chosen, once a frame: moves the
 * cursor, takes the choice or gives it up.
 * HOW: When the menu closes, or nothing that is chosen is there any more, the choice is
 * given up. A command that needs no choice is taken at once. For one whose cursor goes
 * round by itself the first "yes" only slows it down, for 8 to 15 slow steps; it then rests
 * for 32 frames on where it stopped and is taken. $94 and $96 ask for the sounds of moving
 * and choosing. With $7AE8 set, two targets are wanted: after the first the step stays in
 * the menu with $7AE9 set.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into indexes; c, passes through. Exit: a, the last value
 * worked with; c, the carry of the last compare, sum or call.
 */
struct r_a16_c BattleGfxStepChooseTarget(u16 a, bool c)
{
    u16 high = a;
    u8 low, chosen;
    struct r_a16_c moved;

    if (rd8(menu_close_asked) != 0) {
        return give_up(high, c);
    }
    if ((rd8(targeting_flags) & AT_ONCE) != 0) {
        return take_choice(high);
    }
    chosen = members_there();
    chosen &= rd8(target_members);
    if (chosen == 0) {
        chosen = rd8(enemies_seen);
        chosen &= rd8(target_enemies);
        if (chosen == 0) {
            return give_up(high, c);
        }
    }

    low = rd8(targeting_flags);
    wr8(battle_nmi_scratch_6, low);
    if ((low & GOES_ROUND) != 0) {
        switch (go_round(high)) {
        case ROUND_IS_OVER:
            return take_choice(high);
        case ROUND_STOPS:
            return answer(high, 1, c);
        case ROUND_GOES_ON:
            break;
        }
    } else {
        moved = steer(high, c);
        high = moved.a;
        c = moved.c;
    }

    if ((rd8(battle_pad_repeating) & PAD_TOP_BIT) != 0) {
        inc8(sound_chosen_asked);
        if ((rd8(targeting_flags) & GOES_ROUND) == 0) {
            return take_choice(high);
        }
        if (rd8(roulette_slowing) == 0) {
            inc8(roulette_slowing);
            low = BattleGfxRandom(W(HI(high), 0));
            c = false;
            wr8(roulette_count, (u8)((low & 7) + 8));
        }
    }

    low = rd8(battle_pad_new + 1);
    if ((low & PAD_TOP_BIT) == 0) {
        return answer(high, low, c);
    }
    low = rd8(roulette_slowing);
    if (low != 0) {
        return answer(high, low, c);
    }
    inc8(sound_chosen_asked);
    return give_up(high, c);
}

/* Writes the chosen members and enemies into a command record. While $2F47 is set, enemy
   place 5 stands for the members it names, and is taken out of the enemies. */
static void store_targets(u32 members_at, u32 enemies_at)
{
    enum { PLACE_5 = 0x20 };
    u8 chosen;

    if (rd8(members_turned_round) != 0) {
        chosen = rd8(target_enemies) & PLACE_5;
        if (chosen != 0) {
            chosen = rd8(members_turned_round);
        }
        chosen |= rd8(target_members);
        wr8(members_at, chosen);
        chosen = rd8(target_enemies) & 0x1F;
    } else {
        wr8(members_at, rd8(target_members));
        chosen = rd8(target_enemies);
    }
    wr8(enemies_at, chosen);
}

/* Takes one away from an item entry of five bytes; the last one leaves it empty. */
static struct r_a16_c use_up(u32 entry, u16 high)
{
    enum { ITEM = 0, FLAGS = 1, TARGETING = 2, COUNT = 3, USERS = 4, NO_ITEM = 0xFF, CANNOT_USE = 0x80 };
    u8 count = rd8(entry + COUNT);

    if (count >= 2) {
        dec8(entry + COUNT);
        return answer(high, count, true);
    }
    wr8(entry + ITEM, NO_ITEM);
    wr8(entry + FLAGS, CANNOT_USE);
    wr8(entry + TARGETING, 0);
    wr8(entry + COUNT, 0);
    wr8(entry + USERS, 0);
    return answer(high, CANNOT_USE, false);
}

/*
 * @routine C1:7093 BattleGfxStoreCommand
 * WHAT IT DOES: Puts the finished choice into the command record, and takes a used or thrown
 * item out of the battle's bag.
 * HOW: The second of two targets has its own three bytes in the record. The member's number
 * goes in last, and not yet when a second target is still to come. For commands 1 (item)
 * and 8 (throw) one is taken away: out of the member's hand if $7A1E says that the item is
 * from there, from the left or right one by bit 0 of $894B, else from the bag at $2686, 256
 * entries of five bytes.
 * WAITS: no.
 * Entry: a, high byte passes through. Exit: a, the last value worked with; c, set if an item
 * was counted down, was not found, or by the compare with command 1.
 */
struct r_a16_c BattleGfxStoreCommand(u16 a)
{
    enum { COMMAND_ITEM = 1, COMMAND_THROW = 8, ENTRY = 5, BAG_BYTES = 0x500 };
    struct r_y16_c record = BattleGfxCommandRecord(a);
    u16 y = record.y;
    u16 at;
    u8 low;

    if (rd8(first_target_taken) != 0) {
        wr8(command_records + 5 + y, rd8(chosen_action));
        store_targets(command_records + 6 + y, command_records + 7 + y);
        low = rd8(menu_member);
        wr8(command_records + y, low);
        return answer(a, low, record.c);
    }

    wr8(command_records + 2 + y, rd8(chosen_action));
    store_targets(command_records + 3 + y, command_records + 4 + y);
    if (rd8(two_targets_wanted) == 0) {
        wr8(command_records + y, rd8(menu_member));
    }

    low = rd8(command_records + 1 + y);
    if (low != COMMAND_THROW && low != COMMAND_ITEM) {
        return answer(a, low, low >= COMMAND_ITEM);
    }
    low = rd8(item_from_hand);
    if (low != 0) {
        at = BattleGfxHandEntryOfMember(W(HI(a), low));
        if ((rd8(item_menu_column + rd16(menu_member)) & 1) != 0) {
            return use_up(left_hand_items + at, a);
        }
        return use_up(right_hand_items + at, a);
    }

    low = rd8(command_records + 2 + y);
    for (at = 0; at != BAG_BYTES; at += ENTRY) {
        if (low == rd8(battle_inventory + at)) {
            return use_up(battle_inventory + at, 0);
        }
    }
    return answer(0, low, true);
}
