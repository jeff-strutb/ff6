/* Giving a character a name: opening the screen, the buttons, and the letters. */
#include "input/typing.h"
#include "menu/ending_scenes.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"

enum { LAST_LETTER = NAME_LETTERS - 1 };

/* The letters are chosen from pages: in English there is one, in Japanese there are two of ten rows. */
enum { PAGE_TWO = 100, PAGE_ROWS_MOST = 10 };
#define PAGE_ROWS VER(NAME_TABLE_ROWS, 10)
#define LAST_ROW (PAGE_ROWS - 1)

u8 name_caret;
static u8 first_letter;                 /* $4A: the page's, in the table */

/*
 * @routine C3:6638 MenuNameHand
 * WHAT IT DOES: Sets up the hand for the table of letters.
 */
static void MenuNameHand(void)
{
    const HandLayout layout = { false, true, 0, 0, NAME_TABLE_COLUMNS, PAGE_ROWS };

    MenuHandLayout(&layout);
}

/*
 * @routine C3:6641 MenuNameHandPlace
 * WHAT IT DOES: Puts the hand beside a letter of the table. There is a gap after the fifth of a row.
 */
static void MenuNameHandPlace(void)
{
    enum { FIRST_X = 0x38, STEP = 0x10, GAP_BEHIND = 5, GAP = 8 };
    const int FIRST_Y = VER(0x58, 0x38);
    HandPlace places[PAGE_ROWS_MOST * NAME_TABLE_COLUMNS];
    unsigned row, column;

    for (row = 0; row < PAGE_ROWS; row++) {
        for (column = 0; column < NAME_TABLE_COLUMNS; column++) {
            HandPlace *place = &places[row * NAME_TABLE_COLUMNS + column];

            place->x = (u8)(FIRST_X + column * STEP + (column >= GAP_BEHIND ? GAP : 0));
            place->y = (u8)(FIRST_Y + row * STEP);
        }
    }
    MenuHandPlaceAcrossFirst(places);
}

/*
 * @routine C3:663E MenuNameHandMove
 * WHAT IT DOES: Moves the hand in the table of letters by the buttons.
 */
static void MenuNameHandMove(void)
{
    MenuHandMove();
    MenuNameHandPlace();
}

/*
 * @routine C3:6621 MenuNameCaretBegin
 * WHAT IT DOES: Puts the caret behind the name's last letter, or on the sixth if the name is full.
 */
static void MenuNameCaretBegin(void)
{
    name_caret = 0;
    MenuNameSpellDrop();
    while (name_caret < LAST_LETTER && menu_member->name[name_caret] != LETTER_EMPTY) {
        name_caret++;
    }
}

/*
 * @routine C3:68CB MenuNameCaretDraw
 * @routine_jp C3:702C MenuNameCaretTask
 * @routine_jp C3:7034 MenuNameCaretShow
 * WHAT IT DOES: The task of the blinking caret, which stands at the letter of the name that is next.
 */
static bool caret_task(MenuTask *task)
{
    enum { FIRST_X = 0x78, LETTER_DOTS = 8 };

    if (task->state == 0) {
        task->state = 1;
        MenuPicturesBegin(task);
    }
    menu_task_place_x(task, FIRST_X + name_caret * LETTER_DOTS);
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:68A3 MenuNameMarkTask
 * @routine C3:68AB MenuNameMarkBegin
 * @routine_jp C3:6FF5 MenuNamePageMarkDraw
 * WHAT IT DOES: The task of the blinking mark that shows which page of letters is there.
 */
static bool page_mark_task(MenuTask *task)
{
    if (task->state == 0) {
        task->state = 1;
        MenuPicturesBegin(task);
    }
    task->list = first_letter == 0 ? SHOPS_PICTURES_FIRST_PAGE : SHOPS_PICTURES_SECOND_PAGE;
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:652D MenuStepNameOpen
 * WHAT IT DOES: The step that opens the screen where a character is given a name. The caret stands behind the name as
 * it is.
 */
void MenuStepNameOpen(void)
{
    enum { MARK_X = 144, MARK_Y = 40 };
    const int CARET_Y = VER(64, 32);

    MenuScreenOff();
    menu_member = &game.characters[menu_request.operand];
    MenuClearScroll();
    menu_hands_shown = HAND_MAIN;
    first_letter = 0;
    MenuNameHand();
    MenuNameHandPlace();
    MenuHandTaskStart();
    MenuNameScreenDraw();
    MenuNameCaretBegin();
    if (JP) {
        shops_task_start(TASKS_HANDS, page_mark_task, SHOPS_PICTURES_FIRST_PAGE, MARK_X, MARK_Y);
    }
    MenuNameLineEffects();
    MenuNamePortraitColours();
    MenuNamePortraitTiles();
    MenuNamePortraitStart();
    shops_task_start(TASKS_FIGURES, caret_task, SHOPS_PICTURES_CARET, 0, CARET_Y);
    menu_step_next = STEP_NAME;
    menu_step = STEP_FADE_IN;
    MenuScreenOn();
}

enum { SCROLL_FRAMES = 21, SCROLL_DOTS = 8 };

/*
 * @routine_jp C3:6C4A MenuStepNamePageDown
 * WHAT IT DOES: The step in which the table of letters slides to its second page. Then the hand is on the first row.
 * If that page is there already nothing slides.
 */
void MenuStepNamePageDown(void)
{
    if (menu_wait_frames == 0) {
        first_letter = PAGE_TWO;
        menu_hand.row = 0;
    } else if (first_letter == 0) {
        MenuNameTableScroll((s16)(name_table_scroll + SCROLL_DOTS));
        return;
    }
    menu_step = STEP_NAME;
}

/*
 * @routine_jp C3:6C71 MenuStepNamePageUp
 * WHAT IT DOES: The step in which the table of letters slides back to its first page. Then the hand is on the last
 * row. If that page is there already nothing slides.
 */
void MenuStepNamePageUp(void)
{
    if (menu_wait_frames == 0) {
        first_letter = 0;
        menu_hand.row = LAST_ROW;
    } else if (first_letter != 0) {
        MenuNameTableScroll((s16)(name_table_scroll - SCROLL_DOTS));
        return;
    }
    menu_step = STEP_NAME;
}

/*
 * @routine_jp C3:6C99 MenuNamePageSwitch
 * WHAT IT DOES: Changes the page of letters at once when L or R is pressed.
 */
static void MenuNamePageSwitch(void)
{
    enum { FIRST_PAGE_AT = -48, SECOND_PAGE_AT = 112 };

    MenuSoundHand();
    if (first_letter == 0) {
        first_letter = PAGE_TWO;
        MenuNameTableScroll(SECOND_PAGE_AT);
    } else {
        first_letter = 0;
        MenuNameTableScroll(FIRST_PAGE_AT);
    }
}

/* Down on the first page's last row and up on the second's first turn the page; the rest of the step is done all the
   same. The buttons do not count while it slides, so nothing is begun where there is no page to turn to. */
static void turn_over_edge(void)
{
    if ((buttons.repeating & BUTTON_DOWN) && menu_hand.row == LAST_ROW && first_letter == 0) {
        menu_step = STEP_NAME_PAGE_DOWN;
        menu_wait_frames = SCROLL_FRAMES;
    }
    if ((buttons.repeating & BUTTON_UP) && menu_hand.row == 0 && first_letter != 0) {
        menu_step = STEP_NAME_PAGE_UP;
        menu_wait_frames = SCROLL_FRAMES;
    }
}

/* Start: the name is done, if there is any letter at all. */
static void name_done(void)
{
    unsigned n;

    for (n = 0; n < NAME_LETTERS; n++) {
        if (menu_member->name[n] != LETTER_EMPTY) {
            MenuSoundChosen();
            menu_request.answer = 0;
            menu_step_next = STEP_LEAVE;
            menu_step = STEP_FADE_OUT;
            return;
        }
    }
    MenuSoundWrong();
    MenuFlickerStart();
}

/* B: on the last place it first erases the letter there and leaves the caret; otherwise it goes back one and erases
   that letter. */
static void erase_letter(void)
{
    MenuSound24();
    if (name_caret == 0) {
        return;
    }
    if (name_caret == LAST_LETTER && menu_member->name[LAST_LETTER] != LETTER_EMPTY) {
        menu_member->name[LAST_LETTER] = LETTER_EMPTY;
        return;
    }
    menu_member->name[name_caret] = LETTER_EMPTY;
    name_caret--;
    menu_member->name[name_caret] = LETTER_EMPTY;
}

/* Behind the last place the hand's letters go over the one there; a typed one has no more room. */
static void add_typed(char typed)
{
    u8 letters[NAME_SPELLED_MOST];
    unsigned count = MenuNameSpell(typed, first_letter, letters);

    for (unsigned n = 0; n < count; n++) {
        if (menu_member->name[name_caret] != LETTER_EMPTY) {
            MenuSoundWrong();
            return;
        }
        MenuSoundChosen();
        menu_member->name[name_caret] = letters[n];
        if (name_caret != LAST_LETTER) {
            name_caret++;
        }
    }
}

/* What has been typed on a keyboard. True when that ended the name. */
static bool read_typed(void)
{
    char typed;

    while ((typed = typing_next()) != 0) {
        if (typed == TYPED_DONE) {
            add_typed(0);
            name_done();
            return true;
        }
        if (typed != TYPED_ERASE) {
            add_typed(typed);
        } else if (!MenuNameSpellDrop()) {
            erase_letter();
        }
    }
    return false;
}

/*
 * @routine C3:656C MenuStepName
 * @routine_jp C3:6BA5 MenuStepNameTurning
 * @routine C3:65E8 MenuNameEdit
 * @routine C3:660F MenuNameCaretPlace
 * WHAT IT DOES: The step in which the player spells a name. A writes the letter under the hand, B erases one, Start
 * ends it. The name is shown as it was before the buttons. It can be typed as well (input/typing.h).
 */
void MenuStepName(void)
{
    if (JP && buttons.pressed & (BUTTON_L | BUTTON_R)) {
        MenuNamePageSwitch();
    } else if (JP) {
        turn_over_edge();
    }
    MenuNameHandMove();
    MenuNameWrite();
    if (read_typed()) {
        return;
    }
    if (buttons.pressed & BUTTON_START) {
        name_done();
    } else if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        menu_member->name[name_caret] = name_letters[menu_hand.number + first_letter];
        if (name_caret != LAST_LETTER) {
            name_caret++;
        }
    } else if (buttons.pressed & BUTTON_B) {
        erase_letter();
    }
}
