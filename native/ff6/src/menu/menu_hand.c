/* menu_hand.c: the hand: which choice it stands on, where that is on the screen, and how the buttons move it. */
#include "menu/menu_core.h"

Hand menu_hand;
HandsKept hands_kept;
HandPlace menu_all_hands[MENU_MEMBERS];

/*
 * @routine C3:0602 MenuHandLayout
 * @routine C3:05FE MenuHandLayoutHere
 * WHAT IT DOES: Takes what there is to choose from, and puts the hand where that begins.
 */
void MenuHandLayout(const HandLayout *layout)
{
    menu_hand.stops_across = layout->stops_across;
    menu_hand.stops_down = layout->stops_down;
    menu_hand.column = layout->column;
    menu_hand.row = layout->row;
    menu_hand.columns = layout->columns;
    menu_hand.rows = layout->rows;
    menu_hand.list_column = 0;
    menu_hand.list_row = 0;
}

/*
 * @routine C3:061E MenuHandFirstMember
 * WHAT IT DOES: Moves the hand down to the first party member who is there.
 */
void MenuHandFirstMember(void)
{
    for (unsigned member = 0; member < MENU_MEMBERS && menu_all_hands[member].x == 0; member++) {
        menu_hand.row++;
    }
}

/* A place among `count` ones; one past the last counts as the last. */
static u8 within(u8 place, u8 count)
{
    return place >= count ? (u8)(count - 1) : place;
}

/*
 * @routine C3:06C5 MenuHandPlace
 * WHAT IT DOES: Finds where on the screen the hand goes. A column or row past the last counts as the last.
 */
static void MenuHandPlace(const HandPlace *places)
{
    const HandPlace *place = &places[menu_hand.columns * within(menu_hand.row, menu_hand.rows)
                                     + within(menu_hand.column, menu_hand.columns)];

    menu_hand.x = place->x;
    menu_hand.y = place->y;
}

/*
 * @routine C3:0637 MenuHandPlaceDownFirst
 * @routine C3:0650 MenuHandNumberDownFirst
 * WHAT IT DOES: Finds the hand's place on the screen; its choices are numbered down the columns.
 */
void MenuHandPlaceDownFirst(const HandPlace *places)
{
    MenuTouchLead(places);
    menu_hand.number = (u8)(menu_hand.rows * menu_hand.column + menu_hand.row);
    MenuHandPlace(places);
}

/*
 * @routine C3:0640 MenuHandPlaceAcrossFirst
 * @routine C3:0643 MenuHandPlaceAcrossAgain
 * @routine C3:0677 MenuHandNumberAcrossFirst
 * WHAT IT DOES: Finds the hand's place on the screen; its choices are numbered along the rows.
 */
void MenuHandPlaceAcrossFirst(const HandPlace *places)
{
    MenuTouchLead(places);
    menu_hand.number = (u8)(menu_hand.columns * menu_hand.row + menu_hand.column);
    MenuHandPlace(places);
}

/*
 * @routine C3:0648 MenuHandPlaceInList
 * @routine C3:069E MenuHandNumberInList
 * WHAT IT DOES: Finds the hand's place on the screen in a list that scrolls; its choices are numbered in all of the
 * list.
 */
void MenuHandPlaceInList(const HandPlace *places)
{
    MenuTouchLead(places);
    menu_hand.number = (u8)(menu_hand.columns * menu_hand.list_row + menu_hand.list_column);
    MenuHandPlace(places);
}

/* One choice back, round to the last one unless the layout forbids it; with the sound. */
static void step_back(u8 *place, u8 count, bool stops)
{
    if (*place == 0) {
        if (stops) {
            return;
        }
        *place = (u8)(count - 1);
    } else {
        (*place)--;
    }
    MenuSoundHand();
}

/* One choice on, round to the first one unless the layout forbids it; with the sound. */
static void step_on(u8 *place, u8 count, bool stops)
{
    if (*place == (u8)(count - 1)) {
        if (stops) {
            return;
        }
        *place = 0;
    } else {
        (*place)++;
    }
    MenuSoundHand();
}

/*
 * @routine C3:072D MenuHandMove
 * WHAT IT DOES: Moves the hand by the direction pressed, with its sound. Of two directions up goes before down, down
 * before left, left before right. A finger can lead it too, as soon as its places are given.
 */
void MenuHandMove(void)
{
    MenuTouchHandMoves();
    if (buttons.repeating & BUTTON_UP) {
        step_back(&menu_hand.row, menu_hand.rows, menu_hand.stops_down);
    } else if (buttons.repeating & BUTTON_DOWN) {
        step_on(&menu_hand.row, menu_hand.rows, menu_hand.stops_down);
    } else if (buttons.repeating & BUTTON_LEFT) {
        step_back(&menu_hand.column, menu_hand.columns, menu_hand.stops_across);
    } else if (buttons.repeating & BUTTON_RIGHT) {
        step_on(&menu_hand.column, menu_hand.columns, menu_hand.stops_across);
    }
}

/*
 * @routine C3:0E1E MenuHandRowOnScreen
 * WHAT IT DOES: Puts the list back to where it was scrolled, and the hand to its choice there.
 */
static void MenuHandRowOnScreen(HandChoice kept, u8 first_row)
{
    menu_hand.list_column = kept.column;
    menu_hand.list_row = kept.row;
    menu_hand.column = kept.column;
    menu_list.first_row = first_row;
    menu_hand.row = (u8)(kept.row - first_row);
}

/*
 * @routine C3:0DAC MenuHandRecallShared
 * WHAT IT DOES: Puts the hand back where it was left in the bag, the list that all members share.
 */
void MenuHandRecallShared(void)
{
    MenuHandRowOnScreen(hands_kept.bag, hands_kept.bag_first_row);
}

/*
 * @routine C3:0DBA MenuHandSwapMembers
 * WHAT IT DOES: When two party members change places, their remembered hand places do too.
 */
void MenuHandSwapMembers(void)
{
    u8 one = menu_hand.number;
    u8 other = menu_chosen_number;
    HandChoice skill = hands_kept.skills[one];
    HandChoice place = hands_kept.list[one];
    u8 first_row = hands_kept.list_first_row[one];

    hands_kept.skills[one] = hands_kept.skills[other];
    hands_kept.skills[other] = skill;
    hands_kept.list[one] = hands_kept.list[other];
    hands_kept.list[other] = place;
    hands_kept.list_first_row[one] = hands_kept.list_first_row[other];
    hands_kept.list_first_row[other] = first_row;
}

/*
 * @routine C3:0DFF MenuHandRecallMember
 * WHAT IT DOES: Puts the hand back where the chosen member left it among the kinds of skill.
 */
void MenuHandRecallMember(void)
{
    menu_hand.column = hands_kept.skills[menu_chosen_number].column;
    menu_hand.row = hands_kept.skills[menu_chosen_number].row;
}

/*
 * @routine C3:0E0A MenuHandRecallMemberList
 * WHAT IT DOES: Puts the hand back where the chosen member left it in his list of spells.
 */
void MenuHandRecallMemberList(void)
{
    MenuHandRowOnScreen(hands_kept.list[menu_chosen_number], hands_kept.list_first_row[menu_chosen_number]);
}
