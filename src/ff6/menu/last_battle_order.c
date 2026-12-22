/* The order screen before the last battle: up to 12 characters are put in the order they fight in. */
#include "ff6.h"

/*
 * $9D8A holds who can be chosen, one byte a line, $FF for an empty line; $AA8D the look of each of
 * those lines, grey once chosen. $0205 is the order made so far and $4A how many are in it. The hand's
 * places $4B are 0 for the reset line, 1 to 12 for the characters and 13 for the end line.
 */
enum { ORDER_PLACES = 12, NOBODY = 0xFF, WHITE = 0x20, GREY = 0x28 };
enum { HAND_RESET = 0, HAND_END = ORDER_PLACES + 1 };
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_START = 0x10 };
enum { STEP_FADE_IN = 1, STEP_ORDER = 0x74, STEP_FADE_OUT = 0, MENU_OVER = 0xFF };

/*
 * @routine C3:A9F8 MenuStepLastOrderOpen
 * WHAT IT DOES: The menu step that opens the order screen of the last battle.
 * HOW: Clears tasks and scrolling, starts the hand, forgets the lists, draws the screen, and sets the
 * fade in with the choosing step after it.
 * WAITS: for the vertical blank, once.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLastOrderOpen(void)
{
    MenuScreenOff();
    MenuClearScroll();
    wr8(menu_hands_shown, 2);
    MenuLastOrderHandData();
    MenuLastOrderHandPlace();
    MenuHandTaskStart();
    MenuLastOrderListClear();
    MenuLastOrderReset();
    MenuLastOrderDraw();
    MenuGearOfAllLineSpacing();
    wr8(menu_step_next, STEP_ORDER);
    wr8(menu_step, STEP_FADE_IN);
    MenuAskLayer1();
    MenuScreenOn();
}

/* Takes the last one chosen out of the order and makes the line white again. If nobody is left in
   the list with that number the byte after the 12 looks is written, as the original does. */
static void take_back_last(void)
{
    u16 last, line;
    u8 member;

    dec8(menu_list_first_row);
    last = rd8(menu_list_first_row);
    member = rd8(menu_answer + last);
    wr8(menu_answer + last, NOBODY);
    line = rd16(zero_word);
    while (member != rd8(menu_counted_list + line)) {
        line++;
        if (line == ORDER_PLACES) {
            break;
        }
    }
    wr8(menu_work_list + line, WHITE);
}

/* The end line or START: the rest follow in the list's own order, and the menu closes. */
static void close_order(void)
{
    MenuSoundChosen();
    MenuLastOrderAddRest();
    wr8(menu_step_next, MENU_OVER);
    wr8(menu_step, STEP_FADE_OUT);
}

/*
 * @routine C3:AA25 MenuStepLastOrder
 * WHAT IT DOES: The menu step in which the order for the last battle is chosen.
 * HOW: Draws both lists again and moves the hand. B takes the last one back. START ends it. A on a
 * character puts him next in the order, on the first line begins again, on the last line ends it; when
 * all 12 are placed the hand goes to the last line. Ending with the button on the last line makes the
 * chosen sound twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepLastOrder(void)
{
    u16 hand;

    MenuLastOrderDrawList();
    MenuLastOrderDrawOrder();
    MenuLastOrderHandMove();
    MenuAskLayer1();
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        if (rd8(menu_list_first_row) != 0) {
            take_back_last();
        }
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_START) != 0) {
        close_order();
        return;
    }
    if ((rd8(menu_buttons_new) & BUTTON_A) == 0) {
        return;
    }
    MenuSoundChosen();
    hand = rd8(menu_hand_number);
    if (hand == HAND_RESET) {
        MenuLastOrderReset();
        inc8(menu_hand_row);
        return;
    }
    if (hand == HAND_END) {
        close_order();
        return;
    }
    if ((rd8(menu_list_entries + hand) & 0x80) != 0) {
        return;
    }
    hand = (u8)(rd8(menu_hand_number) - 1);
    if (rd8(menu_work_list + hand) != WHITE) {
        return;
    }
    MenuLastOrderAdd();
    if (rd8(menu_list_first_row) == ORDER_PLACES) {
        wr8(menu_hand_row, HAND_END);
    }
}

/*
 * @routine C3:AAB2 MenuLastOrderAdd
 * WHAT IT DOES: Puts the character under the hand next in the order.
 * HOW: His line turns grey, his number goes to the end of $0205, and $4A counts him.
 * WAITS: no.
 * Entry: $4B is the hand's place, 1 to 12. Exit: nothing.
 */
void MenuLastOrderAdd(void)
{
    u16 place = rd8(menu_list_first_row);
    u16 hand = rd8(menu_hand_number);

    wr8(menu_party_at_opening + 3 + hand, GREY);
    wr8(menu_answer + place, rd8(menu_list_entries + hand));
    inc8(menu_list_first_row);
}

/*
 * @routine C3:AACA MenuLastOrderAddRest
 * WHAT IT DOES: Puts everyone not chosen yet behind the ones that are.
 * HOW: Each line still white is taken, from the top; empty lines too, so the order's end is filled
 * with $FF. Nothing happens if all 12 places are taken already.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderAddRest(void)
{
    u16 line;

    if (rd8(menu_list_first_row) == ORDER_PLACES) {
        return;
    }
    for (line = 0; line != ORDER_PLACES; line++) {
        if (rd8(menu_work_list + line) == WHITE) {
            u16 place = rd8(menu_list_first_row);

            wr8(menu_answer + place, rd8(menu_counted_list + line));
            inc8(menu_list_first_row);
        }
    }
}

/*
 * @routine C3:AAEE MenuLastOrderListClear
 * WHAT IT DOES: Empties the list of characters to choose from.
 * HOW: 16 bytes of $FF from $7E:9D89 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderListClear(void)
{
    u16 line;

    for (line = 0; line != 16; line++) {
        wr8(menu_list_entries + line, NOBODY);
    }
}

/*
 * @routine C3:AAFD MenuLastOrderReset
 * WHAT IT DOES: Begins the order again.
 * HOW: The 12 places at $0205 are emptied, the 12 lines turned white and the count set to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderReset(void)
{
    u16 place;

    for (place = 0; place != ORDER_PLACES; place++) {
        wr8(menu_answer + place, NOBODY);
        wr8(menu_work_list + place, WHITE);
    }
    wr8(menu_list_first_row, 0);
}

/*
 * @routine C3:AB13 MenuLastOrderDraw
 * WHAT IT DOES: Draws the order screen: its window, its texts, the numbers and the characters.
 * HOW: Clears the tile maps, writes the texts of the list in this bank, fills the list of characters
 * and draws it, and sends the first layer.
 * WAITS: no.
 * Entry: nothing. Exit: true, the carry the list's drawing ends with.
 */
bool MenuLastOrderDraw(void)
{
    enum { TEXTS = VER(0xAC84, 0xB5F4), TEXTS_BYTES = 6 };
    bool carry;

    wr8(BG1SC, 0x02);
    MenuWindowHere(VER(0xAB49, 0xB4B9));
    MenuSendLayer2();
    MenuClearLayer3();
    MenuSendLayer3();
    MenuClearLayer1();
    MenuClearLayer1Second();
    wr8(menu_text_attribute, WHITE);
#if JP
    MenuTextListTall(TEXTS, TEXTS_BYTES);
#else
    MenuTextList(TEXTS, TEXTS_BYTES);
#endif
    MenuLastOrderNumbers();
    MenuLastOrderList();
    carry = MenuLastOrderDrawList();
    MenuSendLayer1();
    MenuSendLayer1Second();
    return carry;
}

/*
 * @routine C3:AB4D MenuLastOrderList
 * WHAT IT DOES: Lists the characters who can go into the last battle.
 * HOW: Goes through the 16 bytes at $1850 and takes those who have joined and stand in some party,
 * unless the first byte of their record, the kind of actor, is $0E or more. Their numbers go to $9D8A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderList(void)
{
    enum { CHARACTERS = 16, JOINED = 0x40, PARTY = 0x07, ACTOR_LAST = 0x0D };
    u16 member;

    wr8(menu_scratch_row, 0);
    for (member = 0; member != CHARACTERS; member++) {
        u16 record, line;

        if ((rd8(character_flags + member) & JOINED) == 0) {
            continue;
        }
        if ((rd8(character_flags + member) & PARTY) == 0) {
            continue;
        }
        wr16(menu_scratch_address_1, member);
        record = rd16(character_record_addresses + (u16)(member << 1));
        if (rd8(zero_word + record) > ACTOR_LAST) {
            continue;
        }
        line = rd8(menu_scratch_row);
        wr8(menu_counted_list + line, rd8(menu_scratch_address_1));
        inc8(menu_scratch_row);
    }
}

/* One line: the name of a character, or blanks. The place is at $F5 and moves two rows down. */
static void draw_line(u8 member)
{
    if ((member & 0x80) == 0) {
        MenuLastOrderName(member);
    } else {
        MenuLastOrderNoName();
    }
    MenuLastOrderNextLine();
}

/*
 * @routine C3:AB89 MenuLastOrderDrawList
 * WHAT IT DOES: Draws the names to choose from.
 * HOW: 12 lines, each in its own look from $AA8D, blanks where the list is empty.
 * WAITS: no.
 * Entry: nothing. Exit: true.
 */
bool MenuLastOrderDrawList(void)
{
    u16 line;

    wr16(menu_scratch_word_3, VER(0x3A15, 0x39D5));
    for (line = 0; line != ORDER_PLACES; line++) {
        MenuLastOrderTextBegin();
        wr8(menu_text_attribute, rd8(menu_work_list + line));
        draw_line(rd8(menu_counted_list + line));
    }
    return true;
}

/*
 * @routine C3:ABB4 MenuLastOrderDrawOrder
 * WHAT IT DOES: Draws the names in the order made so far.
 * HOW: 12 white lines from $0205, blanks where nobody is yet.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderDrawOrder(void)
{
    u16 line;

    wr8(menu_text_attribute, WHITE);
    wr16(menu_scratch_word_3, VER(0x3A31, 0x39F1));
    for (line = 0; line != ORDER_PLACES; line++) {
        MenuLastOrderTextBegin();
        draw_line(rd8(menu_answer + line));
    }
}

/*
 * @routine C3:ABDC MenuLastOrderTextBegin
 * WHAT IT DOES: Begins a line's text at $7E:9E89 with its place in the tile map.
 * HOW: Points the work RAM door there and writes the word at $F5 through it.
 * WAITS: no.
 * Entry: $F5 is the place. Exit: the door stands after the place.
 */
void MenuLastOrderTextBegin(void)
{
    u16 place;

    wr16(WMADDL, PTR(menu_built_text));
    place = rd16(menu_scratch_word_3);
    wr8(WMDATA, LO(place));
    wr8(WMDATA, HI(place));
}

/*
 * @routine C3:ABF0 MenuLastOrderName
 * WHAT IT DOES: Writes a character's name after the place and draws the text.
 * HOW: The record's address comes from the table at C3:6969.
 * WAITS: no.
 * Entry: A is the character. Exit: nothing.
 */
void MenuLastOrderName(u16 member)
{
    u16 entry = W(HI(member), LO(member) << 1);

    MenuNameDrawOf(rd16(character_record_addresses + entry), (member & 0x80) != 0);
}

/*
 * @routine C3:ABFE MenuLastOrderNextLine
 * WHAT IT DOES: Moves the place at $F5 two rows of the tile map down.
 * HOW: Adds $80.
 * WAITS: no.
 * Entry: nothing. Exit: the new place at $F5.
 */
void MenuLastOrderNextLine(void)
{
    wr16(menu_scratch_word_3, (u16)(rd16(menu_scratch_word_3) + 0x80));
}

/*
 * @routine C3:AC0B MenuLastOrderNoName
 * WHAT IT DOES: Writes six blanks after the place and draws the text.
 * HOW: $FF through the work RAM door. The text's end is the 0 that an earlier one left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderNoName(void)
{
    u16 left;

    for (left = 6; left != 0; left--) {
        wr8(WMDATA, 0xFF);
    }
    MenuBuiltText(false);
}

/*
 * @routine C3:AC19 MenuLastOrderNumbers
 * WHAT IT DOES: Writes the numbers 1 to 12 beside both lists.
 * HOW: One column of 12, twice, the second time by running on into it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderNumbers(void)
{
    wr8(menu_scratch_row, 1);
    wr16(menu_scratch_word_3, 0x3A0F);
    wr16(menu_scratch_word_1, ORDER_PLACES);
    MenuNumberColumn();
    wr8(menu_scratch_row, 1);
    wr16(menu_scratch_word_3, 0x3A2B);
    wr16(menu_scratch_word_1, ORDER_PLACES);
    MenuNumberColumn();
}

/*
 * @routine C3:AC3B MenuNumberColumn
 * WHAT IT DOES: Writes a column of rising numbers, two digits each.
 * HOW: Each is made into digits, drawn at $F5 and followed by the next, two rows down.
 * WAITS: no.
 * Entry: $E6 is the first number, $F5 its place, $F1 how many, not 0. Exit: nothing.
 */
void MenuNumberColumn(void)
{
    u16 done = 0;

    do {
        MenuNumberByte(rd8(menu_scratch_row));
        MenuDigitsLastTwoOfThree(rd16(menu_scratch_word_3));
        inc8(menu_scratch_row);
        MenuLastOrderNextLine();
        done++;
    } while (done != rd16(menu_scratch_word_1));
}

/*
 * @routine C3:AC54 MenuLastOrderHandData
 * WHAT IT DOES: Gives the hand the layout of the order screen.
 * HOW: Points at the five bytes in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderHandData(void)
{
    MenuHandLayoutHere(VER(0xAC63, 0xB5D3));
}

/*
 * @routine C3:AC5A MenuLastOrderHandMove
 * WHAT IT DOES: Moves the hand on the order screen by the buttons and puts it in its place.
 * HOW: The move, then on into the placing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderHandMove(void)
{
    MenuHandMove();
    MenuLastOrderHandPlace();
}

/*
 * @routine C3:AC5D MenuLastOrderHandPlace
 * WHAT IT DOES: Puts the hand where its row on the order screen says.
 * HOW: Points at the 14 places in this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLastOrderHandPlace(void)
{
    MenuHandPlaceAcrossFirst(VER(0xAC68, 0xB5D8));
}
