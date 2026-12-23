/*
 * sword_names.c: the Japanese version's screen for naming a sword technique: its steps and buttons.
 *
 * A technique's name has six letters. Those to choose from are in two halves of eight rows of seven, one of them shown.
 */
#include "menu/menu_gear.h"

#if JP
#include <string.h>

#include "data/menu_gear_tables.h"
#include "input/typing.h"
#include "menu/ending_scenes.h"
#include "menu/menu_party.h"

enum { LAST_ROW = 7, SCROLL_FRAMES = 17, SCROLL_DOTS = 8 };
enum { SCROLL_FIRST_HALF = -80, SCROLL_SECOND_HALF = 48 };

static u8 name_place;                   /* $5E: the letter of the name that is chosen */
static HandChoice letter_hand_kept;     /* $5D, $5F: the hand among the letters while it is on the name */
static LineRun letter_lines[5];         /* $7E9BC9: layer 3's scroll down; the second and third run cover the letters */

/* Shows the letters at this scroll. */
static void set_letter_scroll(s16 scroll)
{
    letter_lines[1].value = scroll;
    letter_lines[2].value = scroll;
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, letter_lines);
}

/*
 * @routine_jp C3:BD99 MenuSwordNameScrollTables
 * WHAT IT DOES: Sets up the third layer's scrolling, different from line to line: down so that the letters can be
 * scrolled, across so that they stand beside the name and the text.
 */
static void MenuSwordNameScrollTables(void)
{
    for (unsigned n = 0; n < COUNT(letter_lines); n++) {
        letter_lines[n] = sword_letters_down_lines[n];
    }
    picture_lines_off(NSHVC_LINE_SCROLL_Y + LAYER_1);
    picture_lines_off(NSHVC_LINE_WIN2_LEFT);
    picture_lines_off(NSHVC_LINE_WIN2_RIGHT);
    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, letter_lines);
    menu_lines(NSHVC_LINE_SCROLL_X + LAYER_3, sword_letters_across_lines);
}

/*
 * @routine_jp C3:BE00 MenuStepSwordNameOpen
 * WHAT IT DOES: STEP_SWORD_NAME_OPEN: opens the screen for naming a sword technique, with the hand on the name and the
 * first half of the letters.
 */
void MenuStepSwordNameOpen(void)
{
    MenuScreenOff();
    MenuClearScroll();
    menu_hands_shown = HAND_MAIN;
    menu_sword_second_half = false;
    name_place = 0;
    letter_hand_kept = (HandChoice){ 0, 0 };
    MenuSwordNameHandData();
    MenuSwordNameHandPlace();
    MenuHandTaskStart();
    MenuSwordNameScreenDraw();
    MenuTaskStart(TASKS_HANDS, MenuSwordHalfMarkTask);
    MenuSwordNameScrollTables();
    menu_step_next = STEP_SWORD_NAME_PLACE;
    menu_step = STEP_FADE_IN;
    MenuScreenOn();
}

/*
 * @routine_jp C3:BE6D MenuSwordNameDone
 * WHAT IT DOES: Closes the naming screen, and the menu with it.
 */
static void MenuSwordNameDone(void)
{
    MenuSoundChosen();
    menu_request.answer = MENU_ANSWER_NONE;
    menu_step_next = STEP_LEAVE;
    menu_step = STEP_FADE_OUT;
}

/*
 * @routine_jp C3:BF53 MenuSwordNameOtherHalf
 * WHAT IT DOES: Lets L and R change between the two halves of the letters: either one jumps to the half not shown.
 */
static void MenuSwordNameOtherHalf(void)
{
    if (!(buttons.pressed & (BUTTON_L | BUTTON_R))) {
        return;
    }
    MenuSoundHand();
    menu_sword_second_half = !menu_sword_second_half;
    set_letter_scroll(menu_sword_second_half ? SCROLL_SECOND_HALF : SCROLL_FIRST_HALF);
}

/* The hand goes back to the name, and the mark there ends. */
static void hand_to_name(void)
{
    letter_hand_kept = (HandChoice){ menu_hand.column, menu_hand.row };
    MenuSwordNameHandData();
    menu_hand.column = name_place;
    MenuSwordNameHandPlace();
    menu_hands_shown &= (u8)~HAND_CHOSEN;
    menu_wait_frames = 0;               /* a scroll that began in this frame is given up */
    menu_step = STEP_SWORD_NAME_PLACE;
}

/* The hand goes to the letters, where it last was, and leaves a second one on the name. */
static void hand_to_letters(void)
{
    MenuSwordPlaceMark();
    name_place = menu_hand.column;
    MenuSwordLetterHandData();
    menu_hand.column = letter_hand_kept.column;
    menu_hand.row = letter_hand_kept.row;
    MenuSwordLetterHandPlace();
    menu_step = STEP_SWORD_NAME_LETTER;
}

/* ---- typing ---- */

/* How each of the letters is read. They stand in this order, so what is typed finds its first, and others that are read
   the same are beside it. The last place is a blank. */
static const char *const readings[2 * SWORD_HALF_LETTERS] = {
    "a", "ai", "an", "ei", "en", "en", "en",            "en", "en", "ou", "ou", "ou", "ka", "ka",
    "ka", "ga", "ga", "kai", "kai", "kaku", "ki",       "ki", "gi", "gi", "kyuu", "kyoku", "kuu", "geki",
    "geki", "getsu", "ken", "gen", "ko", "ko", "ko",    "kou", "kou", "kou", "kou", "gou", "gou", "koku",
    "satsu", "zan", "shi", "sha", "shuu", "juu", "shou",    "shou", "shou", "shin", "shin", "shin", "jin", "jin",
    "zui", "sei", "sei", "sen", "sen", "sou", "sou",    "sou", "dai", "dan", "dan", "chi", "chou", "chou",
    "chou", "ten", "ten", "do", "tou", "tou", "ha",     "ha", "ha", "baku", "hi", "hi", "bi", "hitsu",
    "hyaku", "bu", "fuu", "hou", "hou", "hou", "ma",    "mu", "mu", "mei", "mei", "mei", "metsu", "you",
    "yoku", "ra", "rai", "ran", "ran", "ryuu", "ryuu",  "ryuu", "ryuu", "rin", "retsu", "retsu", "rou", ""
};
enum { READING_MOST = 5, BLANK = 0x80 + 2 * SWORD_HALF_LETTERS - 1 };

static char reading[READING_MOST + 1];
static u8 reading_left;                 /* frames until another one begins */

/* The first letter whose reading begins so; -1: none. */
static int find_reading(void)
{
    size_t length = strlen(reading);

    for (int n = 0; n < 2 * SWORD_HALF_LETTERS; n++) {
        if (strncmp(readings[n], reading, length) == 0) {
            return n;
        }
    }
    return -1;
}

static void show_letter(unsigned letter)
{
    menu_sword_second_half = letter >= SWORD_HALF_LETTERS;
    set_letter_scroll(menu_sword_second_half ? SCROLL_SECOND_HALF : SCROLL_FIRST_HALF);
    letter %= SWORD_HALF_LETTERS;
    menu_hand.column = (u8)(letter % menu_hand.columns);
    menu_hand.row = (u8)(letter / menu_hand.columns);
    MenuSwordLetterHandPlace();
    MenuSoundHand();
}

/* One more letter of a reading leads the hand to what it may mean. */
static void add_to_reading(char typed)
{
    enum { WAITS = 90 };
    size_t length = reading_left == 0 ? 0 : strlen(reading);
    int found = -1;

    typed |= 'a' - 'A';
    if (length < READING_MOST) {
        reading[length] = typed;
        reading[length + 1] = '\0';
        found = find_reading();
    }
    if (found < 0) {                    /* or it begins another one */
        reading[0] = typed;
        reading[1] = '\0';
        found = find_reading();
    }
    if (found < 0) {
        reading_left = 0;
        MenuSoundWrong();
        return;
    }
    reading_left = WAITS;
    if (menu_step == STEP_SWORD_NAME_PLACE) {
        hand_to_letters();
    }
    show_letter((unsigned)found);
}

/* On the name a letter is erased, and the hand goes back one. */
static void erase_place(void)
{
    MenuSound24();
    game.swordtech_names[menu_request.operand][menu_hand.column] = BLANK;
    if (menu_hand.column > 0) {
        menu_hand.column--;
        MenuSwordNameHandPlace();
    }
}

/* What has been typed on a keyboard. True when that ended the name. */
static bool read_typed(void)
{
    char typed;

    if (reading_left != 0) {
        reading_left--;
    }
    while ((typed = typing_next()) != 0) {
        if (typed == TYPED_DONE) {
            MenuSwordNameDone();
            return true;
        }
        if (typed == TYPED_ERASE) {
            reading_left = 0;
            if (menu_step == STEP_SWORD_NAME_PLACE) {
                erase_place();
            } else {
                MenuSoundHandAlways();
                hand_to_name();
            }
        } else if ((typed >= 'a' && typed <= 'z') || (typed >= 'A' && typed <= 'Z')) {
            add_to_reading(typed);
        }
    }
    return false;
}

/*
 * @routine_jp C3:BE37 MenuStepSwordNamePlace
 * WHAT IT DOES: STEP_SWORD_NAME_PLACE: the place in the name is chosen. A leaves a second hand on it and takes the hand
 * to the letters, where it last was. L and R change the half; START closes the menu.
 */
void MenuStepSwordNamePlace(void)
{
    MenuSwordNameDraw();
    MenuSwordNameHandMove();
    MenuSwordNameOtherHalf();
    if (read_typed()) {
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        hand_to_letters();
        return;
    }
    if (buttons.pressed & BUTTON_START) {
        MenuSwordNameDone();
    }
}

/*
 * @routine_jp C3:BF3F MenuSwordNameSetLetter
 * WHAT IT DOES: Puts the letter under the hand into the name.
 */
static void MenuSwordNameSetLetter(void)
{
    enum { FIRST_LETTER = 0x80 };

    game.swordtech_names[menu_request.operand][name_place] =
        (u8)(FIRST_LETTER + menu_hand.number + (menu_sword_second_half ? SWORD_HALF_LETTERS : 0));
}

/*
 * @routine_jp C3:BE7A MenuStepSwordNameLetter
 * WHAT IT DOES: STEP_SWORD_NAME_LETTER: a letter for the name is chosen.
 * HOW: Down on the last row and up on the first begin to scroll to the other half; the rest is still done in that
 * frame. A puts the letter into the name and goes on to the next place, from the sixth to the first. B goes back to the
 * name without a change. START closes the menu. The letters can be found by typing how they are read as well
 * (input/typing.h).
 */
void MenuStepSwordNameLetter(void)
{
    MenuSwordNameDraw();
    MenuSwordNameOtherHalf();
    if (read_typed()) {
        return;
    }
    if ((buttons.repeating & BUTTON_DOWN) && menu_hand.row == LAST_ROW && !menu_sword_second_half) {
        menu_step = STEP_SWORD_NAME_SCROLL_DOWN;
        menu_wait_frames = SCROLL_FRAMES;
    }
    if ((buttons.repeating & BUTTON_UP) && menu_hand.row == 0 && menu_sword_second_half) {
        menu_step = STEP_SWORD_NAME_SCROLL_UP;
        menu_wait_frames = SCROLL_FRAMES;
    }
    MenuSwordLetterHandMove();
    if (buttons.pressed & BUTTON_START) {
        MenuSwordNameDone();
        return;
    }
    if (buttons.pressed & BUTTON_A) {
        MenuSoundChosen();
        MenuSwordNameSetLetter();
        name_place = (u8)((name_place + 1) % NAME_LETTERS);
        hand_to_name();
        return;
    }
    if (buttons.pressed & BUTTON_B) {
        MenuSoundHandAlways();
        hand_to_name();
    }
}

/*
 * @routine_jp C3:BEEF MenuStepSwordNameScrollDown
 * WHAT IT DOES: STEP_SWORD_NAME_SCROLL_DOWN: scrolls from the first half of the letters to the second, where the hand
 * is on the first row.
 */
void MenuStepSwordNameScrollDown(void)
{
    if (menu_wait_frames == 0) {
        menu_sword_second_half = true;
        menu_hand.row = 0;
        menu_step = STEP_SWORD_NAME_LETTER;
        return;
    }
    set_letter_scroll((s16)(letter_lines[1].value + SCROLL_DOTS));
}

/*
 * @routine_jp C3:BF17 MenuStepSwordNameScrollUp
 * WHAT IT DOES: STEP_SWORD_NAME_SCROLL_UP: scrolls from the second half of the letters to the first, where the hand is
 * on the last row.
 */
void MenuStepSwordNameScrollUp(void)
{
    if (menu_wait_frames == 0) {
        menu_sword_second_half = false;
        menu_hand.row = LAST_ROW;
        menu_step = STEP_SWORD_NAME_LETTER;
        return;
    }
    set_letter_scroll((s16)(letter_lines[1].value - SCROLL_DOTS));
}
#endif
