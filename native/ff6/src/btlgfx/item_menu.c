/* item_menu.c: the item menu of a battle: choosing an item, moving it, and giving it to a hand. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/pads.h"

enum { MOST_OF_AN_ITEM = 99, MARK_ASIDE = 3 };
#define LAST_TOP_LINE VER(0xFC, 0x7C)       /* the bag's last place is in the last line then */

static const BattleItem no_item = { .item = NOTHING, .flags = BATTLE_ITEM_NOT_USED };

/* The two hands of the open menu's member, 0 the right one. */
static BattleItem *member_hand(u8 hand)
{
    return &hand_items[hand][open_menu_member];
}

/*
 * @routine C1:8CB4 BattleGfxFindItem
 * WHAT IT DOES: Looks an item up in the battle's bag. NOTHING is never found.
 */
BattleItem *BattleGfxFindItem(u16 item)
{
    if (item == NOTHING) {
        return NULL;
    }
    for (u16 place = 0; place < BAG_PLACES; place++) {
        if (battle_items[place].item == item) {
            return &battle_items[place];
        }
    }
    return NULL;
}

/*
 * @routine C1:8CCF BattleGfxFindEmptyItemPlace
 * WHAT IT DOES: Looks for the first empty place in the battle's bag.
 */
BattleItem *BattleGfxFindEmptyItemPlace(void)
{
    for (u16 place = 0; place < BAG_PLACES; place++) {
        if (battle_items[place].item == NOTHING) {
            return &battle_items[place];
        }
    }
    return NULL;
}

/*
 * @routine C1:89BB BattleGfxItemUnderHand
 * WHAT IT DOES: Finds the bag's place that the pointer in the item menu is on. The list has one
 * column in English and two in Japanese.
 */
static u8 BattleGfxItemUnderHand(void)
{
    const ListCursor *cursor = &menu_cursors[open_menu_member].items;
    u8 line = (u8)(cursor->top + cursor->row);

    return VER(line, (u8)(line * 2 + cursor->column));
}

/*
 * @routine C1:8A15 BattleGfxMenuMemberBit
 * WHAT IT DOES: Tells whether an item may go into the hands of the open menu's member at all:
 * nothing may, and a weapon or a shield that is not forbidden to him.
 */
static bool can_hold(const BattleItem *item)
{
    if (item->item == NOTHING) {
        return true;
    }
    if (!(item->flags & (BATTLE_ITEM_WEAPON | BATTLE_ITEM_SHIELD))) {
        return false;
    }
    return !(item->cannot_hold & (1 << open_menu_member));
}

/*
 * @routine C1:89D2 BattleGfxHandsRefused
 * WHAT IT DOES: Says whether two items may not be held in one member's two hands, and notes a
 * change of hands if they may.
 * HOW: An empty hand goes with everything. Otherwise it takes one weapon and one shield; a member
 * who may have two weapons is only refused two shields.
 */
static bool BattleGfxHandsRefused(const BattleItem *item, const BattleItem *other)
{
    enum { BOTH = BATTLE_ITEM_WEAPON | BATTLE_ITEM_SHIELD };

    if (item->item != NOTHING && other->item != NOTHING) {
        if (two_weapons_allowed[open_menu_member]) {
            if (item->flags & other->flags & BATTLE_ITEM_SHIELD) {
                return true;
            }
        } else if (((item->flags | other->flags) & BOTH) != BOTH) {
            return true;
        }
    }
    hands_changed[open_menu_member] = true;
    return false;
}

/* One more of an item that has a place in the bag already. */
static void add_one(BattleItem *place)
{
    if (place->count < MOST_OF_AN_ITEM) {
        place->count++;
    }
}

/* One of the bag's item goes into the hand; what the hand had goes into the bag, to its own kind or an empty place.
   Without room for it in the bag nothing is changed, and false comes back. */
static bool exchange_hand(BattleItem *hand, BattleItem *item)
{
    BattleItem before = *hand;
    BattleItem *place;

    if (before.item != NOTHING && item->count >= 2 && BattleGfxFindItem(before.item) == NULL
        && BattleGfxFindEmptyItemPlace() == NULL) {
        return false;
    }
    if (item->item == NOTHING) {
        *hand = no_item;
    } else {
        *hand = *item;
        hand->count = 1;
    }
    if (item->count >= 2) {
        item->count--;
    } else {
        *item = no_item;
    }

    if (before.item != NOTHING) {
        place = BattleGfxFindItem(before.item);
        if (place != NULL) {
            add_one(place);
        } else {
            *BattleGfxFindEmptyItemPlace() = before;
        }
    }
    return true;
}

/* The hand was held first, then the item was chosen: the two change places. The same item in both means that the hand
   gives its one back. */
static bool change_hand_for_item(BattleItem *hand, BattleItem *item)
{
    if (hand->item != item->item) {
        return exchange_hand(hand, item);
    }
    if (item->item != NOTHING) {
        *hand = no_item;
        add_one(item);
    }
    return true;
}

/*
 * @routine C1:8F73 BattleGfxItemToFirstHand
 * @routine C1:903A BattleGfxItemToSecondHand
 * WHAT IT DOES: Puts the item held from the list into one of the member's hands, 0 the right one,
 * and what the hand had back into the bag. Does nothing if the hand has the same item, if the
 * member cannot hold it, if it does not go with the other hand, or if the bag has no room.
 */
void BattleGfxItemToHand(u8 hand)
{
    BattleItem *item = &battle_items[held_item.place];
    BattleItem *own = member_hand(hand);

    if (own->item == item->item || !can_hold(item)
        || BattleGfxHandsRefused(item, member_hand(hand == 0 ? 1 : 0))) {
        return;
    }
    exchange_hand(own, item);
}

/* The first press of A holds the item under the pointer. */
static void hold_item(u8 place)
{
    const ListCursor *cursor = &menu_cursors[open_menu_member].items;

    held_item.held = true;
    held_item.from = HELD_FROM_LIST;
    held_item.place = place;
    held_mark = (MenuPointer){
        .shown = true, .x = (u8)(item_menu_columns[cursor->column] + MARK_ASIDE), .y = list_hand_rows[cursor->row]
    };
}

static void refuse(void)
{
    sound_asks.refused = true;
    sound_asks.chosen = false;
}

/*
 * @routine C1:8A21 BattleGfxItemChoose
 * WHAT IT DOES: Answers A in the item menu: holds the item, changes it with the one held, gives it
 * to the hand that was chosen before, or says that it is to be used.
 * HOW: An item is used, and true comes back, when it is chosen twice and can be used in battle.
 * For a hand it has to be a weapon or a shield the member can hold and to go with the other hand.
 */
static bool BattleGfxItemChoose(void)
{
    u8 place = BattleGfxItemUnderHand();
    BattleItem *item = &battle_items[place];

    sound_asks.chosen = true;
    if (!held_item.held) {
        hold_item(place);
        return false;
    }
    held_item.shows_pairs = false;
    if (held_item.from == HELD_FROM_LIST) {
        if (place == held_item.place) {
            bool used = item->item != NOTHING && !(item->flags & BATTLE_ITEM_NOT_USED);

            if (!used) {
                refuse();
            }
            held_item_drop();
            return used;
        }
        BattleItem moved = *item;

        *item = battle_items[held_item.place];
        battle_items[held_item.place] = moved;
    } else {
        u8 hand = held_item.from == HELD_FROM_RIGHT ? 0 : 1;

        if (!can_hold(item) || BattleGfxHandsRefused(item, member_hand(hand == 0 ? 1 : 0))
            || !change_hand_for_item(member_hand(hand), item)) {
            refuse();
        }
    }
    held_item_drop();
    BattleGfxItemListRedraw(MENU_STEP_ITEMS);
    return false;
}

/* The item is to be used: the choice of whom for. */
static void use_item(void)
{
    const BattleItem *item = &battle_items[BattleGfxItemUnderHand()];

    chosen_action = item->item;
    target_aim = item->aim;
    item_from_hand = false;
    target_list_behind = BEHIND_NAMES_ITEMS;
    if (item->aim & AIM_OTHER_SIDE) {
        BattleGfxOpenTargets();
    } else {
        BattleGfxStepOpenTargetNames();
    }
}

/* Moves the pointer and scrolls. True when it has gone up to the member's two hands. */
static bool move_in_list(void)
{
    enum { LINE_UNDER_HANDS = 0xC8 };
    ListCursor *cursor = &menu_cursors[open_menu_member].items;
    ListCursor moved;
    ListScroll scroll;

    if (!JP) {
        cursor->column = 0;
    }
    moved = *cursor;
    scroll = BattleGfxMoveListCursor(&moved, VER(0, 1));
    if (scroll == SCROLL_DOWN) {
        if (cursor->top == LAST_TOP_LINE) {
            return false;
        }
        moved.top++;
        sound_asks.hand_moves = true;
        BattleGfxItemListDown(moved.top);
    } else if (scroll != SCROLL_NOT) {
        if (cursor->top == 0) {
            if (scroll == SCROLL_UP_BY_LEFT) {
                cursor->column = VER(0, 1);     /* the hand that is to be under the pointer */
            }
            if (held_item.held && held_item.from == HELD_FROM_LIST) {
                if (JP && scroll == SCROLL_UP_BY_LEFT) {
                    sound_asks.hand_moves = true;       /* it goes to the right column */
                }
                return false;
            }
            list_top_line = LINE_UNDER_HANDS;
            sound_asks.hand_moves = true;
            BattleGfxStepOpenHands();
            return true;
        }
        moved.top--;
        sound_asks.hand_moves = true;
        BattleGfxItemListUp(moved.top);
    }
    *cursor = moved;
    return false;
}

/*
 * @routine C1:887A BattleGfxItemMenu
 * WHAT IT DOES: The item menu while it is open, once a frame: moves the pointer, scrolls the list,
 * and answers A and B.
 * HOW: Going up from the first line leads to the member's two hands, but not while an item taken
 * from the list is held. A holds an item, or changes it with the one held; A twice on one item
 * uses it. B lets go of what is held, or closes the menu. While a scroll runs no button counts.
 */
void BattleGfxItemMenu(void)
{
    enum { LIST_TOP = 0xA4 };
    const int LINE_HEIGHT = VER(0x0025, 0x004B);
    const ListCursor *cursor = &menu_cursors[open_menu_member].items;

    battle_menu_hand.shown = false;
    list_bar.shown = false;
    if (menu_close_asked) {
        held_item_drop();
        menu_steps[0] = MENU_STEP_CLOSE_ITEMS;
        return;
    }
    list_top_line = LIST_TOP;
    if (move_in_list()) {
        return;
    }

    if (list_scroll_frames == 0) {
        if (buttons.repeating & BUTTON_A) {
            if (BattleGfxItemChoose()) {
                use_item();
                return;
            }
        } else if (buttons.pressed & BUTTON_B) {
            bool held = held_item.held;

            sound_asks.chosen = true;
            held_item_drop();
            if (!held) {
                menu_step_now(MENU_STEP_CLOSE_ITEMS);
                return;
            }
            held_item.shows_pairs = false;
            BattleGfxItemListRedraw(MENU_STEP_ITEMS);
        }
    }

    BattleGfxPlaceListBar(cursor->top, LAST_TOP_LINE, LINE_HEIGHT);
    battle_menu_hand = (MenuPointer){
        .shown = true, .x = item_menu_columns[cursor->column], .y = list_hand_rows[cursor->row]
    };
}
