/* hand_menu.c: the two hands above the item list of a battle, where weapons and shields are changed. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_party.h"
#include "input/pads.h"

HeldItem held_item;

enum { HANDS_ROW_Y = 0xB4, MARK_ASIDE = 3 };

/* What this hand of the open menu's member has. */
static BattleItem *member_hand(u8 hand)
{
    return &hand_items[hand][open_menu_member];
}

/* Nothing is held any more, and the marks go. */
void held_item_drop(void)
{
    held_item.held = false;
    held_mark.shown = false;
    hand_mark.shown = false;
}

/*
 * @routine C1:8E3D BattleGfxHandsRedrawList
 * WHAT IT DOES: Starts redrawing the item list, with the two hands to go on after it.
 */
static void BattleGfxHandsRedrawList(void)
{
    BattleGfxItemListRedraw(MENU_STEP_HANDS);
}

/*
 * @routine C1:8E31 BattleGfxHandsLineAndList
 * WHAT IT DOES: Writes the line with the two hands anew, and starts redrawing the list.
 */
static void BattleGfxHandsLineAndList(void)
{
    BattleGfxDrawHandsRow();
    list_row_send(HANDS_ROW_COLUMN, HANDS_ROW);
    BattleGfxHandsRedrawList();
}

/* Holds what the hand under the cursor has: the list then shows what goes with the other hand. */
static void hold_hand(u8 hand)
{
    const BattleItem *other = member_hand(hand == 0 ? 1 : 0);

    held_item.shows_pairs = true;
    held_item.other_item = other->item;
    held_item.other_flags = other->flags;
    held_item.from = hand == 0 ? HELD_FROM_RIGHT : HELD_FROM_LEFT;
    held_item.held = true;
    hand_mark = (MenuPointer){ .shown = true, .x = (u8)(hand_menu_columns[hand] + MARK_ASIDE), .y = HANDS_ROW_Y };
    BattleGfxHandsRedrawList();
}

/*
 * @routine C1:8E4E BattleGfxHandChoose
 * WHAT IT DOES: Answers A on one of the two hands: holds what is in it, or changes it with what
 * is held. An item of the list goes into the hand; the other hand's changes places with this
 * one's; the same hand twice lets go.
 */
static void BattleGfxHandChoose(u8 hand)
{
    if (!held_item.held) {
        hold_hand(hand);
        return;
    }
    held_item.shows_pairs = false;
    if (held_item.from == HELD_FROM_LIST) {
        BattleGfxItemToHand(hand);
        BattleGfxHandsLineAndList();
    } else if (held_item.from == (hand == 0 ? HELD_FROM_RIGHT : HELD_FROM_LEFT)) {
        BattleGfxHandsRedrawList();
    } else {
        BattleItem right = *member_hand(0);

        *member_hand(0) = *member_hand(1);
        *member_hand(1) = right;
        hands_changed[open_menu_member] = true;
        BattleGfxHandsLineAndList();
    }
    held_item_drop();
}

/* The pointer goes back down to the list. */
static void leave_hands(void)
{
    hand_mark.shown = false;
    sound_asks.hand_moves = true;
    menu_step_now(MENU_STEP_CLOSE_HANDS);
}

/* Left and right between the hands; right again or down leads back to the list. True when it does. */
static bool move_between_hands(void)
{
    u8 *hand = &menu_cursors[open_menu_member].items.column;
    Buttons pad = buttons.repeating & 0xFF00;

    if (pad == BUTTON_RIGHT) {
        sound_asks.hand_moves = true;
        if (*hand == 1) {
            *hand = 0;
            return true;
        }
        (*hand)++;
    } else if (pad == BUTTON_LEFT && *hand != 0) {
        sound_asks.hand_moves = true;
        (*hand)--;
    } else if (pad == BUTTON_DOWN) {
        if (!JP) {
            *hand = 0;                  /* the list has only one column */
        }
        return true;
    }
    return false;
}

/*
 * @routine C1:8D95 BattleGfxHandMenu
 * WHAT IT DOES: The line with a member's two hands while the pointer is on it, once a frame: left
 * and right go between them, right again or down back to the list; A holds or changes, B lets go.
 * A is refused for a character whose hands are fixed.
 */
void BattleGfxHandMenu(void)
{
    u8 hand;

    if (held_item.held) {
        hand_mark.shown = held_item.from != HELD_FROM_LIST;
    }
    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = MENU_STEP_CLOSE_HANDS;
        return;
    }
    if (move_between_hands()) {
        leave_hands();
        return;
    }

    hand = menu_cursors[open_menu_member].items.column;
    if (buttons.repeating & BUTTON_A) {
        if (hands_locked[open_menu_member]) {
            sound_asks.refused = true;
        } else {
            hands_changed[open_menu_member] = true;
            sound_asks.chosen = true;
            BattleGfxHandChoose(hand);
        }
    }
    if (buttons.pressed & BUTTON_B) {
        sound_asks.chosen = true;
        held_item.shows_pairs = false;
        BattleGfxHandsLineAndList();
        held_item_drop();
    }
    battle_menu_hand = (MenuPointer){ .shown = true, .x = hand_menu_columns[hand], .y = HANDS_ROW_Y };
}
