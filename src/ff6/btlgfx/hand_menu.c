/* The two hands above the item list of a battle, where weapons and shields are changed. */
#include "ff6.h"

enum {
    ENTRY = 5,
    NO_ITEM = 0xFF,
    ITEM_NOT_IN_BATTLE = 0x80,
    MENU_HANDS = 0x0C,
    MENU_HANDS_CLOSE = 0x13,
    MENU_STEP_40 = 0x40,
    HANDS_Y = 0xB4,
    HANDS_ROW_VRAM = 0x7E40
};

/* Asks for the line with the two hands' items to be sent. */
static void send_hands_line(void)
{
    wr16(list_row_vram, HANDS_ROW_VRAM);
    inc8(list_row_send);
}

/* The hands that mark something held go away, and nothing is held. */
static void drop_marks(void)
{
    wr8(item_held, 0);
    wr8(held_mark_on, 0);
    wr8(hand_mark_on, 0);
}

/*
 * @routine C1:8D95 BattleGfxHandMenu
 * WHAT IT DOES: The line with a member's two hands while the hand is on it, once a frame:
 * left and right go between them, right again or down back to the list; A holds or
 * changes, B lets go.
 * HOW: The column is kept with the item menu's. A is refused while $6286 is set for the
 * member. Leaving takes the mark away and hands over to the steps that go back to the list;
 * the US version sets the column to 0 with it, its list having only one, the Japanese
 * version does so only when leaving to the right.
 * WAITS: no.
 * Entry: a's high byte goes on. Exit: whatever the last step left; nobody needs it.
 */
struct r_a16_c BattleGfxHandMenu(u16 a, bool c)
{
    enum { PAD_RIGHT = 1, PAD_LEFT = 2, PAD_DOWN = 4 };
    struct r_a16_c done;
    u16 member;
    u8 pad, column;
    bool leave = false;

    if (rd8(item_held) != 0) {
        wr8(hand_mark_on, rd8(held_from));
    }
    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        wr8(menu_steps, MENU_HANDS_CLOSE);
        return (struct r_a16_c){ W(HI(a), MENU_HANDS_CLOSE), c };
    }

    member = rd16(menu_member);
    pad = rd8(battle_pad_repeating + 1);
    c = pad >= PAD_DOWN;
    if (pad == PAD_RIGHT) {
        inc8(sound_hand_moves_asked);
        column = rd8(item_menu_column + member);
        c = column >= 1;
        if (column == 1) {
            wr8(item_menu_column + member, 0);
            leave = true;
        } else {
            inc8(item_menu_column + member);
        }
    } else if (pad == PAD_LEFT) {
        c = true;
        if (rd8(item_menu_column + member) != 0) {
            inc8(sound_hand_moves_asked);
            dec8(item_menu_column + member);
        }
    } else if (pad == PAD_DOWN) {
        leave = true;
    }
    if (leave) {
#if !JP
        wr8(item_menu_column + member, 0);
#endif
        wr8(hand_mark_on, 0);
        inc8(sound_hand_moves_asked);
        c = BattleGfxStepCloseHands(W(HI(a), pad));
        /* A is left with the last of the four steps copied. */
        return (struct r_a16_c){ W(HI(a), rd8(menu_steps + 3)), c };
    }

    if ((rd8(battle_pad_repeating) & 0x80) != 0) {
        member = rd16(menu_member);
        if (rd8(hands_locked + member) != 0) {
            inc8(sound_refused_asked);
        } else {
            wr8(hands_changed + member, 1);
            inc8(sound_chosen_asked);
            done = BattleGfxHandChoose(W(HI(a), 1));
            a = done.a;
            c = done.c;
        }
    }
    if ((rd8(battle_pad_new + 1) & 0x80) != 0) {
        inc8(sound_chosen_asked);
        wr8(list_shows_pairs, 0);
        done = BattleGfxHandsLineAndList();
        a = done.a;
        c = done.c;
        wr8(held_mark_on, 0);
        wr8(hand_mark_on, 0);
        wr8(item_held, 0);
    }

    member = rd16(menu_member);
    column = rd8(item_menu_column + member);
    wr8(menu_hand_x, rd8(hand_menu_columns + W(HI(a), column)));
    wr8(menu_hand_y, HANDS_Y);
    inc8(hand_cursors);
    return (struct r_a16_c){ W(HI(a), HANDS_Y), c };
}

/*
 * @routine C1:8E31 BattleGfxHandsLineAndList
 * WHAT IT DOES: Writes the line with the two hands anew, and starts redrawing the list.
 * HOW: The line goes to $7E40 in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: a and carry as the redraw leaves them.
 */
struct r_a16_c BattleGfxHandsLineAndList(void)
{
    u16 a = BattleGfxDrawHandsRow();

    send_hands_line();
    return BattleGfxHandsRedrawList(a);
}

/*
 * @routine C1:8E3D BattleGfxHandsRedrawList
 * WHAT IT DOES: Starts redrawing the item list, with the two hands to go on after it.
 * HOW: Puts the hands' step down as the next one.
 * WAITS: no.
 * Entry: a's high byte goes on. Exit: a and carry as the redraw leaves them.
 */
struct r_a16_c BattleGfxHandsRedrawList(u16 a)
{
    struct r_a16_y16_c redraw;

    wr8(menu_steps + 1, MENU_HANDS);
    redraw = BattleGfxItemListRedraw(W(HI(a), MENU_HANDS));
    return (struct r_a16_c){ redraw.a, redraw.c };
}

/*
 * @routine C1:8E45 BattleGfxHandEntryOfMember
 * WHAT IT DOES: Gives where the member whose menu is open has his entry in the lists of
 * what the hands hold.
 * HOW: A table of four: the number times 5.
 * WAITS: no.
 * Entry: a's high byte, always 0, goes into it. Exit: the offset.
 */
u16 BattleGfxHandEntryOfMember(u16 a)
{
    u16 member = rd16(menu_member);

    return W(HI(a), rd8(member_hands_at + member));
}

/*
 * @routine C1:8E4E BattleGfxHandChoose
 * WHAT IT DOES: Answers A on one of the two hands: holds what is in it, or changes it with
 * what is held.
 * HOW: With nothing held, it notes the hand and its place, raises the mark, and puts the
 * other hand's item and flags at $890D for the list, which then shows what goes with it.
 * With an item of the list held, the item goes into the hand. With the other hand held, the
 * two change. The same hand twice lets go.
 * WAITS: no.
 * Entry: a's high byte goes on. Exit: carry set if the same hand was chosen twice and has
 * something that can be used in battle.
 */
struct r_a16_c BattleGfxHandChoose(u16 a)
{
    u16 record = BattleGfxHandEntryOfMember(a);
    u16 member = rd16(menu_member);
    u16 from;
    u8 v;
    bool usable = false;

    a = record;
    if (rd8(item_held) == 0) {
        wr8(list_shows_pairs, 1);
        if (rd8(item_menu_column + member) == 0) {
            wr8(list_pair_item, rd8(left_hand_items + record));
            wr8(hand_swap_other_flags, rd8(left_hand_items + 1 + record));
        } else {
            wr8(list_pair_item, rd8(right_hand_items + record));
            wr8(hand_swap_other_flags, rd8(right_hand_items + 1 + record));
        }
        wr8(held_from, (u8)(rd8(item_menu_column + member) + 1));
        inc8(item_held);
        wr16(held_place, record);
        v = rd8(item_menu_column + member);
        wr8(hand_mark_x, (u8)(rd8(hand_menu_columns + W(HI(a), v)) + 3));
        wr8(hand_mark_y, HANDS_Y);
        wr8(hand_mark_on, 1);
        return (struct r_a16_c){ BattleGfxHandsRedrawList(W(HI(a), 1)).a, false };
    }

    wr16(second_place, record);
    if (rd8(held_from) == 0) {
        if (rd8(item_menu_column + member) != 0) {
            BattleGfxItemToSecondHand();
        } else {
            BattleGfxItemToFirstHand();
        }
        wr8(list_shows_pairs, 0);
        a = BattleGfxDrawHandsRow();
        send_hands_line();
        drop_marks();
        return (struct r_a16_c){ BattleGfxHandsRedrawList(a).a, false };
    }

    v = (u8)(rd8(item_menu_column + member) + 1);
    if (v == rd8(held_from)) {
        drop_marks();
        wr8(list_shows_pairs, 0);
        if (rd8(item_menu_column + member) != 0) {
            v = rd8(left_hand_items + record);
            if (v != NO_ITEM) {
                v = rd8(left_hand_items + 1 + record);
                usable = (v & ITEM_NOT_IN_BATTLE) == 0;
            }
        } else {
            v = rd8(right_hand_items + record);
            if (v != NO_ITEM) {
                v = rd8(right_hand_items + 1 + record);
                usable = (v & ITEM_NOT_IN_BATTLE) == 0;
            }
        }
        return (struct r_a16_c){ BattleGfxHandsRedrawList(W(HI(a), v)).a, usable };
    }

    for (u16 i = 0; i != ENTRY; i++) {
        wr8(moved_entry + i, rd8(right_hand_items + record + i));
    }
    wr16(battle_nmi_scratch_11, ENTRY);
    from = rd16(second_place);
    do {
        wr8(right_hand_items + from, rd8(left_hand_items + from));
        from++;
    } while (dec8(battle_nmi_scratch_11) != 0);
    from = rd16(second_place);
    for (u16 i = 0; i != ENTRY; i++) {
        wr8(left_hand_items + from + i, rd8(moved_entry + i));
    }
    wr8(list_shows_pairs, 0);
    a = BattleGfxDrawHandsRow();
    send_hands_line();
    drop_marks();
    a = BattleGfxHandsRedrawList(a).a;
    member = rd16(menu_member);
    wr8(hands_changed + member, 1);
    return (struct r_a16_c){ W(HI(a), 1), false };
}

/*
 * @routine C1:9119 BattleGfxMenuStep41
 * WHAT IT DOES: Step $41 of the battle menus: puts step $40 down and starts the choice of
 * targets.
 * HOW: The choice comes back to the step that stands at $7BC2.
 * WAITS: no.
 * Entry: a's high byte and c go on to the choice. Exit: as the choice leaves it.
 */
struct r_a16_c BattleGfxMenuStep41(u16 a, bool c)
{
    wr8(menu_steps, MENU_STEP_40);
    return BattleGfxOpenTargets(W(HI(a), MENU_STEP_40), c);
}
