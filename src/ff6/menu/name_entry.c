/* Giving a character a name: opening the screen, the buttons, and the letters. */
#include "ff6.h"

enum { LETTERS = 6, LAST_LETTER = LETTERS - 1, NO_LETTER = 0xFF };
enum { STEP_FADE_OUT = 0x00, STEP_FADE_IN = 0x01, STEP_NAME = 0x5F, STEP_LEAVE = 0xFF };

/* What MenuNameEdit is to do. */
enum { WRITE_LETTER = 0x00, ERASE_WITH_ONE_BEFORE = 0x01, ERASE_LETTER = 0xFF };

/*
 * @routine C3:652D MenuStepNameOpen
 * WHAT IT DOES: Menu step $5D: opens the screen where a character is given a name.
 * HOW: The character's record is the menu's operand at $0201. Scrolling cleared, hand, words and
 * letters, the caret behind the name as it is, line effects, portrait colours, tiles and task, and
 * the task that draws the caret; the Japanese version starts one more for the blinking mark that shows
 * which page of its longer table of letters is there. The fade in leads to step $5F.
 * WAITS: for the part of a line outside the picture, and for a vertical blank at the end.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepNameOpen(void)
{
    enum { SHOW_HAND = 0x02 };

    MenuScreenOff();
    wr16(menu_member_record, rd16(menu_operand));
    MenuClearScroll();
    wr8(menu_hands_shown, SHOW_HAND);
    wr8(menu_list_first_row, 0);
    MenuNameHand();
    MenuNameHandPlace();
    (void)MenuHandTaskStart();
    MenuNameScreenDraw();
    MenuNameCaretBegin();
#if JP
    (void)MenuTaskStart(1, at_MenuNameMarkTask);
#endif
    MenuNameLineEffects();
    MenuNamePortraitColours();
    MenuNamePortraitTiles();
    MenuNamePortraitStart();
#if JP
    (void)MenuTaskStart(2, at_MenuNameCaretTask);
#else
    (void)MenuTaskStart(2, at_MenuNameMarkTask);
#endif
    wr8(menu_step_next, STEP_NAME);
    wr8(menu_step, STEP_FADE_IN);
    MenuScreenOn();
}

#if JP
/* The Japanese table of letters has two pages of ten rows: one begins at letter 0, one at 100. */
enum { PAGE_TWO = 100, LAST_ROW = 9, STEP_SCROLL_DOWN = 0x60, STEP_SCROLL_UP = 0x61, SCROLL_FRAMES = 21 };

/* Both stretches of the table's line effect get the same scroll. */
static void set_table_scroll(u16 scroll)
{
    wr16(menu_line_scroll_table + 4, scroll);
    wr16(menu_line_scroll_table + 7, scroll);
}

/*
 * @routine_jp C3:6BA5 MenuStepNameTurning
 * WHAT IT DOES: Menu step $5F: the player spells a name. This part turns the page of letters when
 * the hand is moved over its edge.
 * HOW: Down on the last row goes to step $60 for 21 frames, up on the first one to step $61; the
 * rest of the step is done all the same.
 * WAITS: for the part of a line outside the picture, before each multiplication for the hand.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepNameTurning(void)
{
    enum { PAD_DOWN = 0x04, PAD_UP = 0x08 };

    if ((rd8(menu_buttons_repeating + 1) & PAD_DOWN) && rd8(menu_hand_row) == LAST_ROW) {
        wr8(menu_step, STEP_SCROLL_DOWN);
        wr8(menu_wait_frames, SCROLL_FRAMES);
    }
    if ((rd8(menu_buttons_repeating + 1) & PAD_UP) && rd8(menu_hand_row) == 0) {
        wr8(menu_step, STEP_SCROLL_UP);
        wr8(menu_wait_frames, SCROLL_FRAMES);
    }
    MenuAskLayer1Both();
    MenuStepName();
}
#endif

/*
 * @routine C3:656C MenuStepName
 * WHAT IT DOES: Menu step $5F: the player spells a name. A writes the letter under the hand, B
 * erases one, Start ends it if there is any letter at all.
 * HOW: The caret at $28 goes from 0 to 5. On the last place B first erases the letter there and
 * leaves the caret; otherwise it erases the letter before and goes back. On leaving, the answer at
 * $0205 is 0. The name is written out anew each time; the carry handed on for it is of no account, as
 * a name always has six tiles.
 * WAITS: for the part of a line outside the picture, before each multiplication for the hand.
 * Entry: the character's record at $67. Exit: nothing.
 */
void MenuStepName(void)
{
    enum { BUTTON_A = 0x80, BUTTON_B = 0x80, BUTTON_START = 0x10 };
    u16 letter, at;
    u8 caret;

#if JP
    MenuNamePageSwitch();
#else
    MenuAskLayer1Both();
#endif
    MenuNameHandMove();
    (void)MenuNameWrite(false);

    if (rd8(menu_buttons_new + 1) & BUTTON_START) {
        letter = rd16(menu_member_record);
        at = rd16(zero_word);
        do {
            if (rd8(record_name_letters + letter) != NO_LETTER) {
                MenuSoundChosen();
                wr8(menu_answer, 0);
                wr8(menu_step_next, STEP_LEAVE);
                wr8(menu_step, STEP_FADE_OUT);
                return;
            }
            letter++;
            at++;
        } while (at != LETTERS);
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }

    if (rd8(menu_buttons_new) & BUTTON_A) {
        MenuSoundChosen();
        MenuNameEdit(WRITE_LETTER);
        caret = rd8(menu_chosen_number);
        if (caret != LAST_LETTER) {
            caret++;
        }
        wr8(menu_chosen_number, caret);
        return;
    }

    if (rd8(menu_buttons_new + 1) & BUTTON_B) {
        MenuSound24();
        caret = rd8(menu_chosen_number);
        if (caret == 0) {
            return;
        }
        if (caret == LAST_LETTER) {
            letter = MenuNameCaretPlace();
            if (rd8(record_name_letters + letter) != NO_LETTER) {
                MenuNameEdit(ERASE_LETTER);
                return;
            }
        }
        MenuNameEdit(ERASE_WITH_ONE_BEFORE);
        caret = rd8(menu_chosen_number);
        if (caret != 0) {
            caret--;
        }
        wr8(menu_chosen_number, caret);
    }
}

#if JP
/*
 * @routine_jp C3:6C4A MenuStepNamePageDown
 * WHAT IT DOES: Menu step $60: the table of letters slides to its second page.
 * HOW: 8 dots a frame while the count at $20 runs; then the first letter is number 100 and the hand
 * goes to the first row. If the second page is there already nothing slides.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepNamePageDown(void)
{
    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_list_first_row, PAGE_TWO);
        wr8(menu_hand_row, 0);
    } else if (rd8(menu_list_first_row) == 0) {
        set_table_scroll((u16)(rd16(menu_line_scroll_table + 4) + 8));
        return;
    }
    wr8(menu_step, STEP_NAME);
}

/*
 * @routine_jp C3:6C71 MenuStepNamePageUp
 * WHAT IT DOES: Menu step $61: the table of letters slides back to its first page.
 * HOW: 8 dots a frame while the count at $20 runs; then the first letter is number 0 and the hand
 * goes to the last row. If the first page is there already nothing slides.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepNamePageUp(void)
{
    if (rd8(menu_wait_frames) == 0) {
        wr8(menu_list_first_row, 0);
        wr8(menu_hand_row, LAST_ROW);
    } else if (rd8(menu_list_first_row) != 0) {
        set_table_scroll((u16)(rd16(menu_line_scroll_table + 4) - 8));
        return;
    }
    wr8(menu_step, STEP_NAME);
}

/*
 * @routine_jp C3:6C99 MenuNamePageSwitch
 * WHAT IT DOES: Changes the page of letters at once when L or R is pressed.
 * HOW: Page and scroll together: 100 and $0070, or 0 and $FFD0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNamePageSwitch(void)
{
    enum { BUTTON_R = 0x10, BUTTON_L = 0x20, FIRST_PAGE_AT = 0xFFD0, SECOND_PAGE_AT = 0x0070 };

    if (!(rd8(menu_buttons_new) & (BUTTON_R | BUTTON_L))) {
        return;
    }
    MenuSoundHand();
    if (rd8(menu_list_first_row) == 0) {
        wr8(menu_list_first_row, PAGE_TWO);
        set_table_scroll(SECOND_PAGE_AT);
        return;
    }
    wr8(menu_list_first_row, 0);
    set_table_scroll(FIRST_PAGE_AT);
}
#endif

/*
 * @routine C3:65E8 MenuNameEdit
 * WHAT IT DOES: Changes the letter at the caret: writes the one under the hand, or erases it, alone
 * or together with the one before.
 * HOW: What to do: 0 writes, from $80 on erases one, anything else erases
 * two. The letters are in the table at D8:E8C8; the page's first letter at $4A is added to the
 * hand's number in 8 bits. The US version's table of menu steps names this routine for $60 and $61,
 * the steps of the Japanese version's pages, which it never sets.
 * WAITS: no.
 * Entry: the character's record at $67, the caret at $28; A is what to do. Exit: nothing.
 */
void MenuNameEdit(u8 edit)
{
    u16 y = MenuNameCaretPlace();
    u8 letter;

    if (edit & 0x80) {
        wr8(record_name_letters + y, NO_LETTER);
    } else if (edit != WRITE_LETTER) {
        wr8(record_name_letters + y, NO_LETTER);
        wr8(zero_word + 1 + y, NO_LETTER);
    } else {
        letter = rd8(menu_hand_number);
        letter = (u8)(letter + rd8(menu_list_first_row));
        wr8(record_name_letters + y, rd8(name_letters + letter));
    }
}

/*
 * @routine C3:660F MenuNameCaretPlace
 * WHAT IT DOES: Finds the letter of the name the caret is on.
 * HOW: The record's address plus the caret; the name begins two bytes on.
 * WAITS: no.
 * Entry: the character's record at $67, the caret at $28. Exit: Y is the sum.
 */
u16 MenuNameCaretPlace(void)
{
    u16 record = rd16(menu_member_record);

    wr8(menu_scratch_address_1, rd8(menu_chosen_number));
    wr8(menu_scratch_address_1 + 1, 0);
    return (u16)(record + rd16(menu_scratch_address_1));
}

/*
 * @routine C3:6621 MenuNameCaretBegin
 * WHAT IT DOES: Puts the caret behind the name's last letter, or on the sixth if the name is full.
 * HOW: Looks for the first $FF.
 * WAITS: no.
 * Entry: the character's record at $67. Exit: the caret at $28.
 */
void MenuNameCaretBegin(void)
{
    u16 letter = rd16(menu_member_record);
    u16 caret = rd16(zero_word);

    while (rd8(record_name_letters + letter) != NO_LETTER) {
        letter++;
        caret++;
        if (caret == LETTERS) {
            caret--;
            break;
        }
    }
    wr8(menu_chosen_number, LO(caret));
}

/*
 * @routine C3:6638 MenuNameHand
 * WHAT IT DOES: Sets up the hand for the table of letters.
 * HOW: A layout in ROM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameHand(void)
{
    MenuHandLayoutHere(VER(0x6647, 0x6D2F));
}

/*
 * @routine C3:663E MenuNameHandMove
 * WHAT IT DOES: Moves the hand in the table of letters by the buttons.
 * HOW: The common mover, then the placing.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameHandMove(void)
{
    MenuHandMove();
    MenuNameHandPlace();
}

/*
 * @routine C3:6641 MenuNameHandPlace
 * WHAT IT DOES: Finds the hand's place on the screen in the table of letters.
 * HOW: A list of places in ROM.
 * WAITS: for the part of a line outside the picture, before each multiplication.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x664C, 0x6D34));
}

/* The marks' lists of pictures lie in this bank. */
enum { MARK_PICTURES_BANK = 0xC3 };

/*
 * @routine C3:68A3 MenuNameMarkTask
 * WHAT IT DOES: The task of a blinking mark on the naming screen: the caret in the US version, the mark
 * of the page of letters in the Japanese one.
 * HOW: Two states: begin, then draw. The Japanese caret has a task of its own.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool MenuNameMarkTask(u16 state)
{
    return MenuNameMarkStateTable(state, state);
}

/*
 * @routine C3:68AB MenuNameMarkBegin
 * WHAT IT DOES: Sets the mark's pictures and place, and draws it for the first time.
 * HOW: Moves on to the second state. The US caret stands 64 down, and its place across is found when it is
 * drawn; the Japanese mark of the page stands at 144 across and 40 down.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuNameMarkBegin(void)
{
    u16 task = rd16(menu_task_slot);

#if JP
    u16 drawn;

    wr16(menu_task_animation + task, 0x7015);
    wr16(menu_task_across + task, 144);
    wr16(menu_task_down + task, 40);
    wr8(menu_task_animation_bank + task, MARK_PICTURES_BANK);
    (void)inc8(menu_task_state + task);
    drawn = MenuPicturesBegin(task);
    return MenuNamePageMarkDraw(drawn);
#else
    wr16(menu_task_animation + task, 0xB452);
    wr16(menu_task_down + task, 64);
    wr8(menu_task_across + 1 + task, 0);
    wr8(menu_task_animation_bank + task, MARK_PICTURES_BANK);
    (void)MenuPicturesBegin(task);
    (void)inc8(menu_task_state + task);
    return MenuNameCaretDraw();
#endif
}

#if JP
/*
 * @routine_jp C3:6FF5 MenuNamePageMarkDraw
 * WHAT IT DOES: Draws the blinking mark that shows which page of letters is there.
 * HOW: One of two lists of pictures, by whether the page's first letter at $4A is 0. For the second page
 * only the low byte of the index is set, so that A's high byte is part of it; it is 0 as long as the
 * callers leave it so.
 * WAITS: no.
 * Entry: $2D is the task's slot; A's high byte. Exit: true: the task goes on.
 */
bool MenuNamePageMarkDraw(u16 a)
{
    enum { SECOND_LIST = 2 };
    u16 task = rd16(menu_task_slot);
    u16 list = 0;

    if (rd8(menu_list_first_row) != 0) {
        list = W(HI(a), SECOND_LIST);
    }
    wr16(menu_task_animation + task, rd16(name_page_mark_lists + list));
    (void)MenuTaskDraw();
    return true;
}

/*
 * @routine_jp C3:702C MenuNameCaretTask
 * WHAT IT DOES: The task that shows the blinking caret of the name.
 * HOW: Two states: begin, then draw.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool MenuNameCaretTask(u16 state)
{
    return MenuNameCaretStateTable(state);
}

/*
 * @routine_jp C3:7034 MenuNameCaretShow
 * WHAT IT DOES: Sets the caret's pictures and its place down, and draws it for the first time.
 * HOW: 32 down; the place across is found when it is drawn. Moves on to the second state.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuNameCaretShow(void)
{
    u16 task = rd16(menu_task_slot);

    wr16(menu_task_animation + task, 0xC34E);
    wr16(menu_task_down + task, 32);
    wr8(menu_task_across + 1 + task, 0);
    wr8(menu_task_animation_bank + task, MARK_PICTURES_BANK);
    (void)MenuPicturesBegin(task);
    (void)inc8(menu_task_state + task);
    return MenuNameCaretDraw();
}
#endif

/*
 * @routine C3:68CB MenuNameCaretDraw
 * WHAT IT DOES: Draws the caret at the letter of the name that is next.
 * HOW: The place across comes from a list in ROM by the caret at $28: eight dots to a letter, from 120 on.
 * WAITS: no.
 * Entry: $2D is the task's slot. Exit: true: the task goes on.
 */
bool MenuNameCaretDraw(void)
{
    u16 task = rd16(menu_task_slot);
    u8 caret = rd8(menu_chosen_number);

    wr8(menu_task_across + task, rd8(name_caret_places + caret));
    (void)MenuTaskDraw();
    return true;
}
