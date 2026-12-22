/* The hand: which choice it stands on, where that is on the screen, and how the pad moves it. */
#include "ff6.h"

enum { OUTSIDE_PICTURE = 0x40 };

/*
 * @routine C3:05FE MenuHandLayoutHere
 * WHAT IT DOES: Takes a hand layout of this bank: how many columns and rows of choices there
 * are and where the hand begins.
 * HOW: Sets the pointer's bank and goes on with the common part.
 * WAITS: no.
 * Entry: Y is the layout's address in bank $C3. Exit: nothing.
 */
void MenuHandLayoutHere(u16 y)
{
    wr8(menu_scratch_bank_2, 0xC3);
    MenuHandLayout(y);
}

/*
 * @routine C3:0602 MenuHandLayout
 * WHAT IT DOES: Takes a hand layout: a byte of flags, the first column and row, and the
 * numbers of columns and rows.
 * HOW: The flags go to $59 (bit 7: no going round sideways, bit 0: none up and down), the
 * others to $4D, $4E, $53 and $54. The place in the whole list at $4F and the limits at $51
 * begin at 0.
 * WAITS: no.
 * Entry: Y is the layout's address, its bank at $ED. Exit: nothing.
 */
void MenuHandLayout(u16 y)
{
    u16 at;

    wr16(menu_scratch_address_2, y);
    at = rd16(zero_word);
    wr8(menu_hand_stops, rd8(rd24(menu_scratch_address_2) + at));
    at++;
    wr16(menu_hand_columns_off, 0);
    wr16(menu_hand_column, rd16(rd24(menu_scratch_address_2) + at));
    at = (u16)(at + 2);
    wr16(menu_hand_columns, rd16(rd24(menu_scratch_address_2) + at));
    wr16(menu_hand_list_column, 0);
}

/*
 * @routine C3:061E MenuHandFirstMember
 * WHAT IT DOES: Moves the hand down to the first party member who is there.
 * HOW: Goes through the four hand places at $85, two bytes each; every one whose first byte is
 * 0 moves the row at $4E on by one.
 * WAITS: no.
 * Entry: the row at $4E. Exit: nothing.
 */
void MenuHandFirstMember(void)
{
    enum { MEMBERS = 4 };
    u16 member;

    for (member = 0; member < MEMBERS; member++) {
        if (rd8(DP(menu_all_hands_places, (u8)(member << 1))) != 0) {
            return;
        }
        (void)inc8(menu_hand_row);
    }
}

/*
 * @routine C3:0630 MenuHandPlacesPointer
 * WHAT IT DOES: Points $E7 at a list of hand places in this bank.
 * HOW: Address and bank.
 * WAITS: no.
 * Entry: Y is the list's address. Exit: nothing.
 */
void MenuHandPlacesPointer(u16 y)
{
    wr16(menu_scratch_address_1, y);
    wr8(menu_scratch_bank_1, 0xC3);
}

/*
 * @routine C3:0637 MenuHandPlaceDownFirst
 * WHAT IT DOES: Finds the hand's place on the screen for choices counted down the columns.
 * HOW: The number at $4B is row plus rows times column.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: Y is the list of places. Exit: A as MenuHandPlace.
 */
u16 MenuHandPlaceDownFirst(u16 y)
{
    MenuHandPlacesPointer(y);
    MenuHandNumberDownFirst();
    return MenuHandPlace().a;
}

/*
 * @routine C3:0640 MenuHandPlaceAcrossFirst
 * WHAT IT DOES: Finds the hand's place on the screen for choices counted along the rows.
 * HOW: Sets the list and goes on.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: Y is the list of places. Exit: as MenuHandPlace.
 */
struct r_a16_c MenuHandPlaceAcrossFirst(u16 y)
{
    MenuHandPlacesPointer(y);
    return MenuHandPlaceAcrossAgain();
}

/*
 * @routine C3:0643 MenuHandPlaceAcrossAgain
 * WHAT IT DOES: The same with the list of places already set at $E7.
 * HOW: The number at $4B is column plus columns times row.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: nothing. Exit: as MenuHandPlace.
 */
struct r_a16_c MenuHandPlaceAcrossAgain(void)
{
    MenuHandNumberAcrossFirst();
    return MenuHandPlace();
}

/*
 * @routine C3:0648 MenuHandPlaceInList
 * WHAT IT DOES: Finds the hand's place on the screen in a list that scrolls.
 * HOW: The number at $4B comes from the place in the whole list at $4F and $50, the place on
 * the screen from the column and row at $4D and $4E.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: Y is the list of places. Exit: carry as MenuHandPlace.
 */
bool MenuHandPlaceInList(u16 y)
{
    MenuHandPlacesPointer(y);
    MenuHandNumberInList();
    return MenuHandPlace().c;
}

/* The multiplier belongs to the picture chip and may be used between lines only. */
static void wait_between_lines(void)
{
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
}

/* The number of a choice: how many a line holds times the line, plus the place along it. */
static void number_choice(u32 in_line, u32 line, u32 along)
{
    u8 factor, low;

    wait_between_lines();
    wr8(M7A, rd8(in_line));
    wr8(M7A, 0);
    factor = rd8(line);
    wr8(M7B, factor);
    wr8(M7B, factor);
    low = rd8(MPYL);
    wr8(menu_hand_number, (u8)(low + rd8(along)));
}

/*
 * @routine C3:0650 MenuHandNumberDownFirst
 * WHAT IT DOES: Numbers the choice under the hand, counting down the columns.
 * HOW: Rows times column plus row, by the picture chip's multiplier, to $4B.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuHandNumberDownFirst(void)
{
    number_choice(menu_hand_rows, menu_hand_column, menu_hand_row);
}

/*
 * @routine C3:0677 MenuHandNumberAcrossFirst
 * WHAT IT DOES: Numbers the choice under the hand, counting along the rows.
 * HOW: Columns times row plus column, by the picture chip's multiplier, to $4B.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuHandNumberAcrossFirst(void)
{
    number_choice(menu_hand_columns, menu_hand_row, menu_hand_column);
}

/*
 * @routine C3:069E MenuHandNumberInList
 * WHAT IT DOES: Numbers the choice under the hand in the whole of a list that scrolls.
 * HOW: Columns times the list's row plus the list's column, to $4B.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuHandNumberInList(void)
{
    number_choice(menu_hand_columns, menu_hand_list_row, menu_hand_list_column);
}

/*
 * @routine C3:06C5 MenuHandPlace
 * WHAT IT DOES: Finds where on the screen the hand goes: X at $55, Y at $57.
 * HOW: The list at $E7 has two bytes for each choice, row by row. Columns times row plus column
 * gives the entry. A column past the last one is replaced by the last minus $51, which then
 * also stands for the number of columns in the product; a row past the last one by the last
 * minus $52.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: A's high byte is the zero byte at $00, its low byte the Y place; carry is
 * the top bit of the entry's number.
 */
struct r_a16_c MenuHandPlace(void)
{
    u8 last, factor, low, entry, zero, v;
    u16 at;

    last = (u8)(rd8(menu_hand_columns) - 1);
    if (last < rd8(menu_hand_column)) {
        last = (u8)(rd8(menu_hand_columns) - 1);
        last = (u8)(last - rd8(menu_hand_columns_off));
        wr8(menu_scratch_byte_1, last);
        wr8(menu_scratch_byte_3, last);
    } else {
        wr8(menu_scratch_byte_1, rd8(menu_hand_columns));
        wr8(menu_scratch_byte_3, rd8(menu_hand_column));
    }
    last = (u8)(rd8(menu_hand_rows) - 1);
    if (last < rd8(menu_hand_row)) {
        last = (u8)(rd8(menu_hand_rows) - 1);
        wr8(menu_scratch_byte_2, (u8)(last - rd8(menu_hand_rows_off)));
    } else {
        wr8(menu_scratch_byte_2, rd8(menu_hand_row));
    }
    wait_between_lines();
    wr8(M7A, rd8(menu_scratch_byte_1));
    wr8(M7A, 0);
    factor = rd8(menu_scratch_byte_2);
    wr8(M7B, factor);
    wr8(M7B, factor);
    low = rd8(MPYL);
    entry = (u8)(low + rd8(menu_scratch_byte_3));
    zero = rd8(zero_word);
    at = W(zero, entry << 1);
    wr8(menu_hand_place_x, rd8(rd24(menu_scratch_address_1) + at));
    wr8(menu_hand_place_x + 1, 0);
    at++;
    v = rd8(rd24(menu_scratch_address_1) + at);
    wr8(menu_hand_place_y, v);
    wr8(menu_hand_place_y + 1, 0);
    return (struct r_a16_c){ W(zero, v), (entry & 0x80) != 0 };
}

/* One choice back, round to the last one unless the layout forbids it; with the sound. */
static void step_back(u32 place, u32 count, u8 no_going_round)
{
    if (rd8(place) == 0) {
        if (rd8(menu_hand_stops) & no_going_round) {
            return;
        }
        wr8(place, (u8)(rd8(count) - 1));
    } else {
        (void)dec8(place);
    }
    MenuSoundHand();
}

/* One choice on, round to the first one unless the layout forbids it; with the sound. */
static void step_on(u32 place, u32 count, u8 no_going_round)
{
    u8 last = (u8)(rd8(count) - 1);

    if (last == rd8(place)) {
        if (rd8(menu_hand_stops) & no_going_round) {
            return;
        }
        wr8(place, 0);
    } else {
        (void)inc8(place);
    }
    MenuSoundHand();
}

/*
 * @routine C3:072D MenuHandMove
 * WHAT IT DOES: Moves the hand by the pad's direction, with its sound.
 * HOW: Looks at up, down, left and right in that order and takes the first; at the edge the
 * hand goes round to the other side unless the layout's flags at $59 say no.
 * WAITS: no.
 * Entry: buttons at $0B, with repeats. Exit: nothing.
 */
void MenuHandMove(void)
{
    enum { PAD_RIGHT = 0x01, PAD_LEFT = 0x02, PAD_DOWN = 0x04, PAD_UP = 0x08 };
    enum { STOPS_UP_DOWN = 0x01, STOPS_SIDEWAYS = 0x80 };

    if (rd8(menu_buttons_repeating + 1) & PAD_UP) {
        step_back(menu_hand_row, menu_hand_rows, STOPS_UP_DOWN);
    } else if (rd8(menu_buttons_repeating + 1) & PAD_DOWN) {
        step_on(menu_hand_row, menu_hand_rows, STOPS_UP_DOWN);
    } else if (rd8(menu_buttons_repeating + 1) & PAD_LEFT) {
        step_back(menu_hand_column, menu_hand_columns, STOPS_SIDEWAYS);
    } else if (rd8(menu_buttons_repeating + 1) & PAD_RIGHT) {
        step_on(menu_hand_column, menu_hand_columns, STOPS_SIDEWAYS);
    }
}

/*
 * @routine C3:0DAC MenuHandRecallShared
 * WHAT IT DOES: Puts the hand back where it was left in the list that all members share.
 * HOW: Column and row in the whole list from $022F, the first row shown from $0231.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHandRecallShared(void)
{
    wr16(menu_hand_list_column, rd16(item_cursor_kept));
    wr8(menu_hand_column, rd8(menu_hand_list_column));
    MenuHandRowOnScreen(rd8(item_top_kept));
}

/* Two words change places, by way of $E7. */
static void swap_words(u32 one, u32 other)
{
    wr16(menu_scratch_address_1, rd16(one));
    wr16(one, rd16(other));
    wr16(other, rd16(menu_scratch_address_1));
}

/*
 * @routine C3:0DBA MenuHandSwapMembers
 * WHAT IT DOES: When two party members change places, their remembered hand places do too.
 * HOW: Swaps the two members' words at $0236 and at $023E, and their bytes at $0246.
 * WAITS: no.
 * Entry: the members at $4B and $28. Exit: nothing.
 */
void MenuHandSwapMembers(void)
{
    u16 one = (u8)(rd8(menu_hand_number) << 1);
    u16 other = (u8)(rd8(menu_chosen_number) << 1);

    swap_words(menu_member_hand_place + one, menu_member_hand_place + other);
    swap_words(menu_member_list_place + one, menu_member_list_place + other);
    one = rd8(menu_hand_number);
    other = rd8(menu_chosen_number);
    wr8(menu_scratch_byte_1, rd8(menu_member_list_first_row + one));
    wr8(menu_member_list_first_row + one, rd8(menu_member_list_first_row + other));
    wr8(menu_member_list_first_row + other, rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:0DFF MenuHandRecallMember
 * WHAT IT DOES: Puts the hand back where one member left it on a screen without scrolling.
 * HOW: The member's word at $0236 goes to the column and row at $4D.
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuHandRecallMember(void)
{
    u16 member = (u8)(rd8(menu_chosen_number) << 1);

    wr16(menu_hand_column, rd16(menu_member_hand_place + member));
}

/*
 * @routine C3:0E0A MenuHandRecallMemberList
 * WHAT IT DOES: Puts the hand back where one member left it in a list that scrolls.
 * HOW: The member's word at $023E is the place in the whole list, his byte at $0246 the first
 * row shown.
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuHandRecallMemberList(void)
{
    u16 member = (u8)(rd8(menu_chosen_number) << 1);

    wr16(menu_hand_list_column, rd16(menu_member_list_place + member));
    wr8(menu_hand_column, rd8(menu_hand_list_column));
    member = rd8(menu_chosen_number);
    MenuHandRowOnScreen(rd8(menu_member_list_first_row + member));
}

/*
 * @routine C3:0E1E MenuHandRowOnScreen
 * WHAT IT DOES: Works out the hand's row on the screen from its row in the whole list.
 * HOW: $4E is $50 minus the first row shown, which goes to $4A.
 * WAITS: no.
 * Entry: A is the first row shown. Exit: nothing.
 */
void MenuHandRowOnScreen(u8 a)
{
    u8 row;

    wr8(menu_list_first_row, a);
    row = rd8(menu_hand_list_row);
    wr8(menu_hand_row, (u8)(row - rd8(menu_list_first_row)));
}
