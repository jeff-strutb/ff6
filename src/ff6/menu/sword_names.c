/* The Japanese version's screen for naming a sword technique: its steps and buttons. */
#include "ff6.h"

#if JP
/*
 * A technique's name is six letters at $1CF8, and $0201 says which of the eight is named. $5E is the
 * place in the name. The letters to choose from are eight rows of seven, the first of two halves or the
 * second as $4A is 0 or $38. $5D and $5F keep the hand's column and row among them while the hand is
 * on the name.
 */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_START = 0x10, BUTTON_L = 0x20, BUTTON_R = 0x10 };
enum { BUTTON_UP = 0x08, BUTTON_DOWN = 0x04 };
enum { STEP_FADE_OUT = 0x00, STEP_FADE_IN = 0x01, STEP_PLACE = 0x40, STEP_LETTER = 0x41 };
enum { STEP_SCROLL_DOWN = 0x4E, STEP_SCROLL_UP = 0x4F, MENU_OVER = 0xFF };
enum { HALF_LETTERS = 0x38, LAST_ROW = 7, LAST_PLACE = 5, SCROLL_FRAMES = 17 };
enum { SCROLL_FIRST_HALF = 0xFFB0, SCROLL_SECOND_HALF = 0x0030, SCROLL_DOTS = 8 };

/* The two entries of the scroll table that cover the letters. */
static void set_letter_scroll(u16 scroll)
{
    wr16(menu_line_scroll_table + 4, scroll);
    wr16(menu_line_scroll_table + 7, scroll);
}

/*
 * @routine_jp C3:BD99 MenuSwordNameScrollTables
 * WHAT IT DOES: Sets up the third layer's scrolling, different from line to line.
 * HOW: Channel 5 moves the vertical scroll from a table copied to $7E:9BC9, so that the letters can
 * be scrolled; channel 6 the horizontal one from a table in ROM. Both are noted at $43.
 * WAITS: no.
 * Entry: nothing. Exit: carry set.
 */
bool MenuSwordNameScrollTables(void)
{
    enum { TABLE_BYTES = 13, WORD_TWICE = 0x02, ACROSS_TABLE = 0xBDE6 };
    u16 at = rd16(zero_word);

    do {
        wr8(menu_line_scroll_table + at, rd8(technique_scroll_table_rom + at));
        at++;
    } while (at != TABLE_BYTES);
    wr8(DMAP5, WORD_TWICE);
    wr8(BBAD5, LO(BG3VOFS));
    wr16(A1T5L, PTR(menu_line_scroll_table));
    wr8(A1B5, BANK(menu_line_scroll_table));
    wr8(DASB5, BANK(menu_line_scroll_table));
    set8(menu_table_channels, 0x20);
    wr8(DMAP6, WORD_TWICE);
    wr8(BBAD6, LO(BG3HOFS));
    wr16(A1T6L, ACROSS_TABLE);
    wr8(A1B6, 0xC3);
    wr8(DASB6, 0xC3);
    set8(menu_table_channels, 0x40);
    return true;
}

/*
 * @routine_jp C3:BE00 MenuStepSwordNameOpen
 * WHAT IT DOES: The menu step that opens the screen for naming a sword technique.
 * HOW: Starts at the first letter and the first half, puts the hand on the name, draws the screen,
 * starts the task of the mark that shows which half is there and the scroll tables, and sets the fade
 * in with the choice of a place after it.
 * WAITS: for the vertical blank, once.
 * Entry: $0201 is the technique. Exit: nothing.
 */
void MenuStepSwordNameOpen(void)
{
    enum { TASK_GROUP = 1 };

    MenuScreenOff();
    MenuClearScroll();
    wr8(BG3SC, 0x41);
    wr8(menu_hands_shown, 2);
    wr8(menu_list_first_row, 0);
    wr8(menu_place_kept, 0);
    wr8(menu_row_kept, 0);
    MenuSwordNameHandData();
    MenuSwordNameHandPlace();
    MenuHandTaskStart();
    MenuSwordNameScreenDraw();
    MenuTaskStart(TASK_GROUP, at_MenuSwordHalfMarkTask);
    MenuSwordNameScrollTables();
    wr8(menu_step_next, STEP_PLACE);
    wr8(menu_step, STEP_FADE_IN);
    MenuScreenOn();
}

/*
 * @routine_jp C3:BE37 MenuStepSwordNamePlace
 * WHAT IT DOES: The menu step in which the place in the name is chosen.
 * HOW: Draws the name, moves the hand along it and lets L and R change the half. A leaves a second
 * hand on the place and takes the hand to the letters, where it last was. START closes the menu.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSwordNamePlace(void)
{
    MenuSwordNameDraw();
    MenuSwordNameHandMove();
    MenuSwordNameOtherHalf();
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        MenuSoundChosen();
        MenuSwordPlaceMark();
        wr8(menu_member_row_kept, rd8(menu_hand_column));
        wr8(menu_chosen_number, rd8(menu_hand_number));
        MenuSwordLetterHandData();
        wr8(menu_hand_column, rd8(menu_place_kept));
        wr8(menu_hand_row, rd8(menu_row_kept));
        MenuSwordLetterHandPlace();
        wr8(menu_step, STEP_LETTER);
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_START) == 0) {
        MenuSwordNameStepEnd();
        return;
    }
    MenuSwordNameDone();
}

/*
 * @routine_jp C3:BE6D MenuSwordNameDone
 * WHAT IT DOES: Closes the naming screen.
 * HOW: The chosen sound, 0 at $0205 for the caller, and the fade out with the menu's end after it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameDone(void)
{
    MenuSoundChosen();
    wr8(menu_answer, 0);
    wr8(menu_step_next, MENU_OVER);
    wr8(menu_step, STEP_FADE_OUT);
    MenuSwordNameStepEnd();
}

/*
 * @routine_jp C3:BE79 MenuSwordNameStepEnd
 * WHAT IT DOES: Nothing: the shared return of the naming screen's steps.
 * HOW: A lone return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameStepEnd(void)
{
}

/* The hand goes back to the name, to the place at $5E; the mark there ends. */
static void hand_to_name(void)
{
    wr8(menu_place_kept, rd8(menu_hand_column));
    wr8(menu_row_kept, rd8(menu_hand_row));
    MenuSwordNameHandData();
    wr8(menu_hand_column, rd8(menu_member_row_kept));
    MenuSwordNameHandPlace();
    clear8(menu_hands_shown, 0x01);
    wr8(menu_step, STEP_PLACE);
}

/*
 * @routine_jp C3:BE7A MenuStepSwordNameLetter
 * WHAT IT DOES: The menu step in which a letter for the name is chosen.
 * HOW: Down on the last row and up on the first set the step that scrolls to the other half, for 17
 * frames; the rest is still done in that frame. A puts the letter into the name and goes on to the next
 * place, from the sixth to the first. B goes back to the name without a change. START closes the menu.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSwordNameLetter(void)
{
    MenuSwordNameDraw();
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_DOWN) != 0 && rd8(menu_hand_row) == LAST_ROW) {
        wr8(menu_step, STEP_SCROLL_DOWN);
        wr8(menu_wait_frames, SCROLL_FRAMES);
    }
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_UP) != 0 && rd8(menu_hand_row) == 0) {
        wr8(menu_step, STEP_SCROLL_UP);
        wr8(menu_wait_frames, SCROLL_FRAMES);
    }
    MenuSwordNameOtherHalf();
    MenuSwordLetterHandMove();
    if ((rd8(menu_buttons_new + 1) & BUTTON_START) != 0) {
        MenuSwordNameDone();
        return;
    }
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        u8 place;

        MenuSoundChosen();
        MenuSwordNameSetLetter();
        place = rd8(menu_member_row_kept);
        wr8(menu_member_row_kept, place == LAST_PLACE ? 0 : (u8)(place + 1));
        hand_to_name();
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        hand_to_name();
    }
}

/*
 * @routine_jp C3:BEEF MenuStepSwordNameScrollDown
 * WHAT IT DOES: The menu step that scrolls from the first half of the letters to the second.
 * HOW: Eight dots a frame until the count at $20 is 0; then $4A names the second half and the hand
 * goes to the first row. If the second half is shown already it goes straight back to the choice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSwordNameScrollDown(void)
{
    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_list_first_row, HALF_LETTERS);
        wr8(menu_hand_row, 0);
    } else if (rd8(menu_list_first_row) == 0) {
        set_letter_scroll((u16)(rd16(menu_line_scroll_table + 4) + SCROLL_DOTS));
        return;
    }
    wr8(menu_step, STEP_LETTER);
}

/*
 * @routine_jp C3:BF17 MenuStepSwordNameScrollUp
 * WHAT IT DOES: The menu step that scrolls from the second half of the letters to the first.
 * HOW: Eight dots a frame until the count at $20 is 0; then $4A names the first half and the hand goes
 * to the last row. If the first half is shown already it goes straight back to the choice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepSwordNameScrollUp(void)
{
    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_list_first_row, 0);
        wr8(menu_hand_row, LAST_ROW);
    } else if (rd8(menu_list_first_row) != 0) {
        set_letter_scroll((u16)(rd16(menu_line_scroll_table + 4) - SCROLL_DOTS));
        return;
    }
    wr8(menu_step, STEP_LETTER);
}

/*
 * @routine_jp C3:BF3F MenuSwordNameSetLetter
 * WHAT IT DOES: Puts the letter under the hand into the name.
 * HOW: Letters are numbered from $80, the second half $38 further on.
 * WAITS: no.
 * Entry: $28 is the place in the name, $4B the hand's place, $4A the half. Exit: nothing.
 */
void MenuSwordNameSetLetter(void)
{
    enum { FIRST_LETTER = 0x80 };
    struct r_a16_x16 name = MenuSwordNameOffset();
    u16 at = W(HI(name.a), LO(name.x) + rd8(menu_chosen_number));
    u8 letter = (u8)(rd8(menu_hand_number) + FIRST_LETTER);

    letter = (u8)(letter + rd8(menu_list_first_row));
    wr8(sword_technique_names + at, letter);
}

/*
 * @routine_jp C3:BF53 MenuSwordNameOtherHalf
 * WHAT IT DOES: Lets L and R change between the two halves of the letters.
 * HOW: Either one jumps to the half not shown, with the hand's sound.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSwordNameOtherHalf(void)
{
    u8 pressed = rd8(menu_buttons_new);

    if ((pressed & (BUTTON_L | BUTTON_R)) == 0) {
        return;
    }
    MenuSoundHand();
    if (rd8(menu_list_first_row) == 0) {
        wr8(menu_list_first_row, HALF_LETTERS);
        set_letter_scroll(SCROLL_SECOND_HALF);
        return;
    }
    wr8(menu_list_first_row, 0);
    set_letter_scroll(SCROLL_FIRST_HALF);
}
#endif
