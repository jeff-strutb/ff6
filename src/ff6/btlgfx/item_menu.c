/* The item menu of a battle: choosing an item, moving it, and giving it to a hand. */
#include "ff6.h"

/* The battle inventory at $2686 has 256 entries of five bytes: item, flags, targets, how
   many, and a bit for each member who cannot hold it. */
enum {
    ENTRY = 5,
    INVENTORY_END = 256 * ENTRY,
    NO_ITEM = 0xFF,
    MOST_OF_AN_ITEM = 99
};

/* The flags of an entry. */
enum {
    ITEM_SHIELD = 0x08,
    ITEM_WEAPON = 0x10,
    ITEM_NOT_IN_BATTLE = 0x80
};

/* Buttons, in the byte at $0004 and the one at $0009. */
enum { BUTTON_TOP_BIT = 0x80 };

enum {
    MENU_ITEMS = 0x0A,
    MENU_ITEMS_CLOSE = 0x12
};

/* An entry of the same form for each hand of each member. */
struct hand {
    u32 item, flags, targets, count, holders;
};
static const struct hand first_hand = { right_hand_items, right_hand_items + 1, right_hand_items + 2, right_hand_items + 3, (right_hand_items + 4) };
static const struct hand second_hand = { left_hand_items, left_hand_items + 1, left_hand_items + 2, left_hand_items + 3, (left_hand_items + 4) };

/* The hands that mark something held go away, and nothing is held. */
static void drop_marks(void)
{
    wr8(held_mark_on, 0);
    wr8(hand_mark_on, 0);
    wr8(item_held, 0);
}

/* Whether what is at this place of the inventory may go into the member's hand at all:
   nothing may, and a weapon or a shield that is not forbidden to him. */
static bool can_hold(u16 item)
{
    u8 holders;

    if (rd8(battle_inventory + item) == NO_ITEM) {
        return true;
    }
    BattleGfxMenuMemberBit();
    if ((rd8(battle_inventory + 1 + item) & (ITEM_WEAPON | ITEM_SHIELD)) == 0) {
        return false;
    }
    holders = rd8(battle_inventory + 4 + item);
    return (holders & rd8(battle_nmi_scratch_1)) == 0;
}

/* Whether the item may not be held together with what the other hand has. */
static bool pair_refused(const struct hand *other, u16 record, u16 item)
{
    wr8(hand_try_other, rd8(other->item + record));
    wr8(hand_try_other + 1, rd8(other->flags + record));
    wr8(hand_try_item, rd8(battle_inventory + item));
    wr8(hand_try_item + 1, rd8(battle_inventory + 1 + item));
    return BattleGfxHandsRefused();
}

/* Keeps what the hand holds at $7B07. */
static void keep_from_hand(const struct hand *hand, u16 record)
{
    for (u16 i = 0; i != ENTRY; i++) {
        wr8(moved_entry + i, rd8(hand->item + (u16)(record + i)));
    }
}

/* Puts one of the item into the hand and takes it from the inventory. */
static void take_into_hand(const struct hand *hand, u16 record, u16 item)
{
    wr8(hand->item + record, rd8(battle_inventory + item));
    wr8(hand->flags + record, rd8(battle_inventory + 1 + item));
    wr8(hand->targets + record, rd8(battle_inventory + 2 + item));
    wr8(hand->holders + record, rd8(battle_inventory + 4 + item));
    wr8(hand->count + record, 1);
    if (rd8(battle_inventory + 3 + item) >= 2) {
        dec8(battle_inventory + 3 + item);
    } else {
        wr8(battle_inventory + item, NO_ITEM);
        wr8(battle_inventory + 1 + item, ITEM_NOT_IN_BATTLE);
        wr8(battle_inventory + 2 + item, 0);
        wr8(battle_inventory + 3 + item, 0);
        wr8(battle_inventory + 4 + item, 0);
    }
}

/* One more of an item that the inventory has already. */
static void add_one(u16 item)
{
    if (rd8(battle_inventory + 3 + item) < MOST_OF_AN_ITEM) {
        inc8(battle_inventory + 3 + item);
    }
}

/* What was kept at $7B07 goes to a place of the inventory. */
static void put_kept(u16 item)
{
    for (u16 i = 0; i != ENTRY; i++) {
        wr8(battle_inventory + (u16)(item + i), rd8(moved_entry + i));
    }
}

/* The hand was chosen first ($7B03), then the item ($7B05): the two change places. The
   same item in both means that the hand gives its one back. */
static void change_hand_for_item(const struct hand *hand)
{
    struct r_a16_x16_c found;
    u16 record, item;
    u8 held;

    record = rd16(held_place);
    keep_from_hand(hand, record);
    item = rd16(second_place);
    record = rd16(held_place);
    held = rd8(hand->item + record);
    if (held == rd8(battle_inventory + item)) {
        wr8(hand->item + record, NO_ITEM);
        wr8(hand->flags + record, ITEM_NOT_IN_BATTLE);
        wr8(hand->targets + record, 0);
        wr8(hand->count + record, 0);
        wr8(hand->holders + record, 0);
        add_one(item);
        return;
    }
    take_into_hand(hand, record, item);
    wr8(battle_nmi_scratch_11, rd8(moved_entry));
    found = BattleGfxFindItem();
    if (!found.c) {
        add_one(found.x);
        return;
    }
    found = BattleGfxFindEmptyItemPlace();
    if (!found.c) {
        put_kept(found.x);
    }
}

/* The item was chosen first ($7B03), then the hand ($7B05). Here nothing is done for the
   same item in both, and a full inventory is not looked out for. */
static void put_item_in_hand(const struct hand *hand, const struct hand *other)
{
    struct r_a16_x16_c found;
    u16 item = rd16(held_place);
    u16 record = rd16(second_place);
    u8 held = rd8(hand->item + record);

    if (held == rd8(battle_inventory + item)) {
        return;
    }
    if (!can_hold(item) || pair_refused(other, record, item)) {
        return;
    }
    record = rd16(second_place);
    keep_from_hand(hand, record);
    item = rd16(held_place);
    record = rd16(second_place);
    take_into_hand(hand, record, item);
    wr8(battle_nmi_scratch_11, rd8(moved_entry));
    found = BattleGfxFindItem();
    if (!found.c) {
        add_one(found.x);
        return;
    }
    found = BattleGfxFindEmptyItemPlace();
    put_kept(found.x);
}

/*
 * @routine C1:887A BattleGfxItemMenu
 * WHAT IT DOES: The item menu while it is open, once a frame: moves the hand, scrolls the
 * list, and answers A and B.
 * HOW: The hand's column and row and the top line are kept for each member. The US list
 * has one column, the Japanese one two. Going up from the first line leads to the member's
 * two hands, but not while an item taken from the list is held. A holds an item, or changes
 * it with the one held; A twice on one item uses it: the choice goes to $7A85 and $7A84, and
 * bit 6 of its targets says whether the choice of targets begins at once, among the enemies,
 * or through another step of the menus. B lets go of what is held, or closes the menu. While
 * a scroll runs no button counts.
 * WAITS: no.
 * Entry: a and c go on to the routines called. Exit: whatever the last step left; nobody
 * needs it.
 */
struct r_a16_c BattleGfxItemMenu(u16 a, bool c)
{
    enum {
        LAST_TOP_LINE = VER(0xFB, 0x7C),
        ASKED_BY_UP = 0x40
    };
    struct r_a16_y16_c choice;
    struct r_a16_x16_c entry;
    struct r_a16_c bar;
    u16 member;
    u8 v, targets;
    bool keep_hand = true;

    wr8(hand_cursors, 0);
    wr8(scroll_mark_shown, 0);
    v = rd8(menu_close_asked);
    if (v != 0) {
        drop_marks();
        wr8(menu_steps, MENU_ITEMS_CLOSE);
        return (struct r_a16_c){ W(HI(a), MENU_ITEMS_CLOSE), c };
    }

    wr16(list_top_line, 0x00A4);
    member = rd16(menu_member);
#if JP
    wr8(battle_nmi_scratch_6, rd8(item_menu_column + member));
#else
    a = 0;
    wr8(item_menu_column + member, 0);
    wr8(battle_nmi_scratch_6, 0);
#endif
    wr8(battle_nmi_scratch_6 + 1, rd8(item_menu_row + member));
    wr8(battle_nmi_scratch_7, rd8(item_menu_top + member));
    wr8(battle_nmi_scratch_7 + 1, VER(0, 1));
    (void)BattleGfxMoveListCursor(c);

    v = rd8(battle_nmi_scratch_9);
    if ((v & 0x80) != 0) {
        v = rd8(item_menu_top + member);
        if (v != 0) {
            v--;
            wr8(item_menu_top + member, v);
            inc8(sound_hand_moves_asked);
            a = BattleGfxItemListUp(W(HI(a), v));
        } else {
            if ((rd8(battle_nmi_scratch_9) & ASKED_BY_UP) == 0) {
                wr8(item_menu_column + member, VER(0, 1));
            }
            if (rd8(item_held) == 0 || rd8(held_from) != 0) {
                wr16(list_top_line, 0x00C8);
                inc8(sound_hand_moves_asked);
                return BattleGfxStepOpenHands();
            }
            keep_hand = false;
        }
    } else if (v != 0) {
        v = rd8(item_menu_top + member);
        if (v != LAST_TOP_LINE) {
            v++;
            wr8(item_menu_top + member, v);
            inc8(sound_hand_moves_asked);
            a = BattleGfxItemListDown(W(HI(a), v));
        } else {
            keep_hand = false;
        }
    }
    if (keep_hand) {
        wr8(item_menu_column + member, rd8(battle_nmi_scratch_6));
        wr8(item_menu_row + member, rd8(battle_nmi_scratch_6 + 1));
    }

    if (rd8(list_scroll_frames) == 0) {
        v = rd8(battle_pad_repeating);
        if ((v & BUTTON_TOP_BIT) != 0) {
            choice = BattleGfxItemChoose(W(HI(a), v), member);
            a = choice.a;
            if (choice.c) {
                drop_marks();
                entry = BattleGfxItemUnderHand(choice.a, choice.y);
                wr8(chosen_action, rd8(battle_inventory + entry.x));
                targets = rd8(battle_inventory + 2 + entry.x);
                wr8(targeting_flags, targets);
                wr8(item_from_hand, 0);
                wr8(target_list_behind, 0);
                if ((targets & 0x40) != 0) {
                    return BattleGfxOpenTargets(W(HI(entry.a), 0x40), entry.c);
                }
                c = BattleGfxStepOpenTargetNames(W(HI(entry.a), 0));
                /* A is left with the last of the four steps copied. */
                return (struct r_a16_c){ W(HI(entry.a), rd8(menu_steps + 3)), c };
            }
        } else if ((rd8(battle_pad_new + 1) & BUTTON_TOP_BIT) != 0) {
            inc8(sound_chosen_asked);
            wr8(held_mark_on, 0);
            wr8(hand_mark_on, 0);
            if (rd8(item_held) == 0) {
                wr8(held_mark_on, 0);
                wr8(hand_mark_on, 0);
                return BattleGfxStepCloseItems();
            }
            wr8(item_held, 0);
            wr8(list_shows_pairs, 0);
            wr8(menu_steps + 1, MENU_ITEMS);
            (void)BattleGfxItemListRedraw(W(HI(a), MENU_ITEMS));
        }
    }

    member = rd16(menu_member);
    wr8(battle_nmi_scratch_6, LAST_TOP_LINE);
    wr16(battle_nmi_scratch_2, VER(0x0025, 0x004B));
    v = rd8(item_menu_top + member);
    bar = BattleGfxPlaceListBar(v, v == 0);
    v = rd8(item_menu_column + member);
    wr8(menu_hand_x, rd8(item_menu_columns + W(HI(bar.a), v)));
    v = rd8(item_menu_row + member);
    v = rd8(list_hand_rows + W(HI(bar.a), v));
    wr8(menu_hand_y, v);
    inc8(hand_cursors);
    return (struct r_a16_c){ W(HI(bar.a), v), bar.c };
}

/*
 * @routine C1:89BB BattleGfxItemUnderHand
 * WHAT IT DOES: Finds the inventory entry that the hand in the item menu points at.
 * HOW: Top line plus the hand's row, times 2 plus the column in the Japanese version,
 * times 5. The number of the entry is left at $0040.
 * WAITS: no.
 * Entry: y is the member; a's high byte, always 0, goes into the number.
 * Exit: x the entry's offset; a is 0; carry as the last sum left it.
 */
struct r_a16_x16_c BattleGfxItemUnderHand(u16 a, u16 y)
{
    u8 number = rd8(item_menu_top + y);
    u16 entry;
    u32 offset;

    number = (u8)(number + rd8(item_menu_row + y));
#if JP
    number = (u8)(number << 1);
    number = (u8)(number + rd8(item_menu_column + y));
#endif
    entry = W(HI(a), number);
    wr16(battle_nmi_scratch_11, entry);
    offset = (u32)(u16)(entry << 2) + entry;
    return (struct r_a16_x16_c){ 0, (u16)offset, offset > 0xFFFF };
}

/*
 * @routine C1:89D2 BattleGfxHandsRefused
 * WHAT IT DOES: Says whether two items may not be held in one member's two hands, and
 * notes a change of hands if they may.
 * HOW: An empty hand goes with everything. Otherwise it takes one weapon and one shield;
 * with the byte at $2E6E set for the member, two weapons are allowed too, two shields never.
 * WAITS: no.
 * Entry: $7B39 and $7B3A one item and its flags, $7B3B and $7B3C the other.
 * Exit: true if refused.
 */
bool BattleGfxHandsRefused(void)
{
    u16 member;
    u8 flags;
    bool refused = false;

    if (rd8(hand_try_item) != NO_ITEM && rd8(hand_try_other) != NO_ITEM) {
        member = rd16(menu_member);
        if (rd8(two_weapons_allowed + member) != 0) {
            refused = (rd8(hand_try_item + 1) & ITEM_SHIELD) != 0 && (rd8(hand_try_other + 1) & ITEM_SHIELD) != 0;
        } else {
            flags = rd8(hand_try_item + 1);
            flags |= rd8(hand_try_other + 1);
            refused = (flags & (ITEM_WEAPON | ITEM_SHIELD)) != (ITEM_WEAPON | ITEM_SHIELD);
        }
    }
    if (refused) {
        return true;
    }
    member = rd16(menu_member);
    wr8(hands_changed + member, 1);
    return false;
}

/*
 * @routine C1:8A15 BattleGfxMenuMemberBit
 * WHAT IT DOES: Puts the bit of the member whose menu is open at $002C.
 * HOW: A table of four.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxMenuMemberBit(void)
{
    u16 member = rd16(menu_member);

    wr8(battle_nmi_scratch_1, rd8(number_bits + member));
}

/*
 * @routine C1:8A21 BattleGfxItemChoose
 * WHAT IT DOES: Answers A in the item menu: holds the item, changes it with the one held,
 * gives it to the hand that was chosen before, or says that it is to be used.
 * HOW: $7B02 tells whether something is held, $7B00 from where: 0 the list, 1 the first
 * hand, 2 the second; $7B03 is its place. An item is used if it is chosen twice and bit 7
 * of its flags is clear. Two places of the list change all five bytes. For a hand, the
 * item has to be a weapon or a shield the member can hold and to go with the other hand;
 * if not, the refusal sound is asked for in place of the other one.
 * WAITS: no.
 * Entry: y is the member. Exit: carry set if the item is to be used; y still the member in
 * that case.
 */
struct r_a16_y16_c BattleGfxItemChoose(u16 a, u16 y)
{
    enum { FROM_LIST = 0, FROM_FIRST_HAND = 1 };
    struct r_a16_x16_c entry;
    struct r_a16_y16_c redraw;
    u16 item, other, record;
    u8 v;

    inc8(sound_chosen_asked);
    entry = BattleGfxItemUnderHand(a, y);
    item = entry.x;
    if (rd8(item_held) == 0) {
        wr8(held_from, FROM_LIST);
        wr16(held_place, item);
        inc8(item_held);
        v = rd8(item_menu_column + y);
        wr8(held_mark_x, (u8)(rd8(item_menu_columns + v) + 3));
        v = rd8(item_menu_row + y);
        wr16(held_mark_y, rd8(list_hand_rows + v));
        wr8(held_mark_on, 1);
        return (struct r_a16_y16_c){ 1, y, false };
    }

    wr16(second_place, item);
    if (rd8(held_from) == FROM_LIST) {
        if (item == rd16(held_place)) {
            wr8(held_mark_on, 0);
            wr8(hand_mark_on, 0);
            v = rd8(battle_inventory + item);
            if (v != NO_ITEM) {
                v = rd8(battle_inventory + 1 + item);
                if ((v & ITEM_NOT_IN_BATTLE) == 0) {
                    v = rd8(battle_inventory + 1 + item);
                    wr8(list_shows_pairs, 0);
                    return (struct r_a16_y16_c){ v, y, true };
                }
            }
            inc8(sound_refused_asked);
            wr8(sound_chosen_asked, 0);
            wr8(list_shows_pairs, 0);
            wr8(item_held, 0);
            wr8(held_mark_on, 0);
            wr8(hand_mark_on, 0);
            return (struct r_a16_y16_c){ v, y, false };
        }
        for (u16 i = 0; i != ENTRY; i++) {
            wr8(moved_entry + i, rd8(battle_inventory + (u16)(item + i)));
        }
        item = rd16(second_place);
        other = rd16(held_place);
        wr8(battle_nmi_scratch_11, ENTRY);
        do {
            wr8(battle_inventory + item, rd8(battle_inventory + other));
            other++;
            item++;
        } while (dec8(battle_nmi_scratch_11) != 0);
        put_kept(rd16(held_place));
        wr8(item_held, 0);
    } else {
        if (can_hold(item)) {
            v = rd8(held_from);
            record = rd16(held_place);
            if (!pair_refused(v == FROM_FIRST_HAND ? &second_hand : &first_hand, record, item)) {
                v = rd8(held_from);
                change_hand_for_item(v == FROM_FIRST_HAND ? &first_hand : &second_hand);
                wr8(list_shows_pairs, 0);
                wr8(menu_steps + 1, MENU_ITEMS);
                redraw = BattleGfxItemListRedraw(MENU_ITEMS);
                drop_marks();
                return (struct r_a16_y16_c){ redraw.a, record, false };
            }
        }
        inc8(sound_refused_asked);
        wr8(sound_chosen_asked, 0);
    }
    wr8(list_shows_pairs, 0);
    wr8(menu_steps + 1, MENU_ITEMS);
    redraw = BattleGfxItemListRedraw(MENU_ITEMS);
    wr8(held_from, 0);
    wr8(item_held, 0);
    wr8(held_mark_on, 0);
    wr8(hand_mark_on, 0);
    return (struct r_a16_y16_c){ redraw.a, redraw.y, false };
}

/*
 * @routine C1:8CB4 BattleGfxFindItem
 * WHAT IT DOES: Looks an item up in the battle inventory.
 * HOW: Goes through the 256 entries. No item, $FF, is never found.
 * WAITS: no.
 * Entry: $0040 the item. Exit: carry clear if found, with x its offset; a is the item.
 */
struct r_a16_x16_c BattleGfxFindItem(void)
{
    u8 wanted = rd8(battle_nmi_scratch_11);
    u16 item = 0;

    if (wanted == NO_ITEM) {
        return (struct r_a16_x16_c){ wanted, 0, true };
    }
    do {
        if (rd8(battle_inventory + item) == wanted) {
            return (struct r_a16_x16_c){ wanted, item, false };
        }
        item += ENTRY;
    } while (item != INVENTORY_END);
    return (struct r_a16_x16_c){ wanted, item, true };
}

/*
 * @routine C1:8CCF BattleGfxFindEmptyItemPlace
 * WHAT IT DOES: Looks for the first empty place in the battle inventory.
 * HOW: Goes through the 256 entries for one whose item is $FF.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear if there is one, with x its offset; a is $FF.
 */
struct r_a16_x16_c BattleGfxFindEmptyItemPlace(void)
{
    u16 item = 0;

    do {
        if (rd8(battle_inventory + item) == NO_ITEM) {
            return (struct r_a16_x16_c){ NO_ITEM, item, false };
        }
        item += ENTRY;
    } while (item != INVENTORY_END);
    return (struct r_a16_x16_c){ NO_ITEM, item, true };
}

/*
 * @routine C1:8F73 BattleGfxItemToFirstHand
 * WHAT IT DOES: Puts the item held from the list into the member's first hand, and what the
 * hand had back into the inventory.
 * HOW: Does nothing if the hand has the same item, if the member cannot hold it, or if it
 * does not go with the other hand. What comes back joins its own kind, 99 at most, or gets
 * an empty place. Original bug: if there is no empty place it is written past the end of
 * the list.
 * WAITS: no.
 * Entry: $7B03 the item's place, $7B05 the member's hand entry. Exit: nothing.
 */
void BattleGfxItemToFirstHand(void)
{
    put_item_in_hand(&first_hand, &second_hand);
}

/*
 * @routine C1:903A BattleGfxItemToSecondHand
 * WHAT IT DOES: The same for the second hand.
 * HOW: As for the first, with the two hands changed over.
 * WAITS: no.
 * Entry: $7B03 the item's place, $7B05 the member's hand entry. Exit: nothing.
 */
void BattleGfxItemToSecondHand(void)
{
    put_item_in_hand(&second_hand, &first_hand);
}
