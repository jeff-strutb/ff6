/* The order screen before the last battle: up to 12 characters are put in the order they fight in. */
#include <string.h>

#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

u8 last_battle_order[LAST_BATTLE_FIGHTERS];

/* Who can be chosen, a character to a line, NOTHING for an empty one; which lines are chosen already; how many are in
   the order. */
static u8 to_choose_from[LAST_BATTLE_FIGHTERS];
static bool chosen[LAST_BATTLE_FIGHTERS];
static u8 placed;

/* What the hand can be at: 1 to 12 are the characters. */
enum { HAND_RESET = 0, HAND_END = LAST_BATTLE_FIGHTERS + 1 };

/* The two lists on the screen. */
enum { LIST_COLUMN = 6, ORDER_COLUMN = 20 };
#define NAMES_ROW VER(7, 6)
enum { NUMBERS_ROW = 7, LIST_NUMBERS_COLUMN = 3, ORDER_NUMBERS_COLUMN = 17, ROWS_APART = 2 };

/*
 * @routine C3:AC5D MenuLastOrderHandPlace
 * WHAT IT DOES: Puts the hand where its row says.
 */
static void place_hand(void)
{
    MenuHandPlaceAcrossFirst(party_hand_places + PARTY_PLACES_LAST_ORDER);
}

/*
 * @routine C3:AAFD MenuLastOrderReset
 * WHAT IT DOES: Begins the order again.
 */
static void reset_order(void)
{
    memset(last_battle_order, NOTHING, sizeof last_battle_order);
    memset(chosen, 0, sizeof chosen);
    placed = 0;
}

/*
 * @routine C3:AAEE MenuLastOrderListClear
 * @routine C3:AB4D MenuLastOrderList
 * WHAT IT DOES: Lists the characters who can go into the last battle: those who have joined and stand in some party,
 * but for the last of the kinds of characters.
 */
static void list_characters(void)
{
    enum { NUMBER_LAST = 13 };
    unsigned line = 0;

    memset(to_choose_from, NOTHING, sizeof to_choose_from);
    for (u8 who = 0; who < CHARACTERS && line < LAST_BATTLE_FIGHTERS; who++) {
        if (game.places[who].present && game.places[who].party != 0 && game.characters[who].number <= NUMBER_LAST) {
            to_choose_from[line] = who;
            line++;
        }
    }
}

/*
 * @routine C3:ABF0 MenuLastOrderName
 * @routine C3:AC0B MenuLastOrderNoName
 * WHAT IT DOES: Writes a character's name in a line, or blanks for nobody.
 */
static void draw_name(u8 column, unsigned line, u8 who, u8 colour)
{
    static const u8 blanks[] = {
        LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, LETTER_EMPTY, 0
    };
    MenuPlace place = MENU_PLACE(LAYER_1, column, (u8)(NAMES_ROW + ROWS_APART * line));

    if (who != NOTHING) {
        MenuNameDraw(place, &game.characters[who], colour);
    } else {
        MenuBuiltText(place, blanks, colour);
    }
}

/*
 * @routine C3:AB89 MenuLastOrderDrawList
 * WHAT IT DOES: Draws the names to choose from, grey once they are chosen.
 */
static void draw_list(void)
{
    for (unsigned line = 0; line < LAST_BATTLE_FIGHTERS; line++) {
        draw_name(LIST_COLUMN, line, to_choose_from[line], chosen[line] ? LETTERS_1_GREY : LETTERS_WHITE);
    }
}

/*
 * @routine C3:ABB4 MenuLastOrderDrawOrder
 * WHAT IT DOES: Draws the names in the order made so far.
 */
static void draw_order(void)
{
    for (unsigned line = 0; line < LAST_BATTLE_FIGHTERS; line++) {
        draw_name(ORDER_COLUMN, line, last_battle_order[line], LETTERS_WHITE);
    }
}

/*
 * @routine C3:AC19 MenuLastOrderNumbers
 * @routine C3:AC3B MenuNumberColumn
 * WHAT IT DOES: Writes the numbers 1 to 12 beside both lists.
 */
static void draw_numbers(void)
{
    for (unsigned line = 0; line < LAST_BATTLE_FIGHTERS; line++) {
        u8 row = (u8)(NUMBERS_ROW + ROWS_APART * line);

        MenuNumber(MENU_PLACE(LAYER_1, LIST_NUMBERS_COLUMN, row), line + 1, 2, LETTERS_WHITE);
        MenuNumber(MENU_PLACE(LAYER_1, ORDER_NUMBERS_COLUMN, row), line + 1, 2, LETTERS_WHITE);
    }
}

/*
 * @routine C3:AB13 MenuLastOrderDraw
 * WHAT IT DOES: Draws the order screen: its window, its texts, the numbers and the characters.
 */
static void draw_screen(void)
{
    MenuWindow(&party_boxes[PARTY_BOX_LAST_ORDER]);
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuTextList(&party_texts, PARTY_TEXT_LAST_ORDER, 3, LETTERS_WHITE);
    draw_numbers();
    list_characters();
    draw_list();
}

/* Opens the screen with the order as it is. */
void MenuStepLastOrderReopen(void)
{
    MenuScreenOff();
    MenuClearScroll();
    menu_hands_shown = HAND_MAIN;
    MenuHandLayout(&party_hand_layouts[PARTY_HANDS_LAST_ORDER]);
    place_hand();
    MenuHandTaskStart();
    draw_screen();
    MenuGearOfAllLineSpacing();
    menu_step_next = STEP_LAST_ORDER;
    menu_step = STEP_FADE_IN;
    MenuScreenOn();
}

/*
 * @routine C3:A9F8 MenuStepLastOrderOpen
 * @routine C3:AC54 MenuLastOrderHandData
 * WHAT IT DOES: Opens the order screen of the last battle.
 */
void MenuStepLastOrderOpen(void)
{
    reset_order();
    MenuStepLastOrderReopen();
}

/* Takes the last one chosen out of the order and makes his line white again. */
static void take_back_last(void)
{
    u8 who;

    placed--;
    who = last_battle_order[placed];
    last_battle_order[placed] = NOTHING;
    for (unsigned line = 0; line < LAST_BATTLE_FIGHTERS; line++) {
        if (to_choose_from[line] == who) {
            chosen[line] = false;
            break;
        }
    }
}

/*
 * @routine C3:AACA MenuLastOrderAddRest
 * WHAT IT DOES: Puts everyone not chosen yet behind the ones that are. Empty lines go in too, so the order's end is
 * filled with nobody.
 */
static void add_rest(void)
{
    for (unsigned line = 0; line < LAST_BATTLE_FIGHTERS; line++) {
        if (!chosen[line] && placed < LAST_BATTLE_FIGHTERS) {
            last_battle_order[placed] = to_choose_from[line];
            placed++;
        }
    }
}

/* The end line or START: the rest follow in the list's own order, and the menu closes. */
static void close_order(void)
{
    MenuSoundChosen();
    add_rest();
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine C3:AAB2 MenuLastOrderAdd
 * WHAT IT DOES: Puts the character of a line next in the order.
 */
static void add(unsigned line)
{
    chosen[line] = true;
    last_battle_order[placed] = to_choose_from[line];
    placed++;
}

/*
 * @routine C3:AA25 MenuStepLastOrder
 * @routine C3:AC5A MenuLastOrderHandMove
 * WHAT IT DOES: The order for the last battle is chosen. B takes the last one back. START ends it. A on a character
 * puts him next in the order, on the first line begins again, on the last line ends it; when all 12 are placed the hand
 * goes to the last line.
 */
void MenuStepLastOrder(void)
{
    unsigned line;

    draw_list();
    draw_order();
    MenuHandMove();
    place_hand();
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        if (placed != 0) {
            take_back_last();
        }
        return;
    }
    if (buttons.pressed & BUTTON_START) {
        close_order();
        return;
    }
    if (!(buttons.pressed & BUTTON_A)) {
        return;
    }
    if (menu_hand.number == HAND_END) {
        close_order();
        return;
    }
    MenuSoundChosen();
    if (menu_hand.number == HAND_RESET) {
        reset_order();
        menu_hand.row++;
        return;
    }
    line = menu_hand.number - 1u;
    if (to_choose_from[line] == NOTHING || chosen[line]) {
        return;
    }
    add(line);
    if (placed == LAST_BATTLE_FIGHTERS) {
        menu_hand.row = HAND_END;
    }
}
