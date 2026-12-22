/* The description of an item or spell, written a letter a frame by a task. */
#include "ff6.h"

/*
 * @routine C3:A796 MenuDescriptionWipe
 * WHAT IT DOES: Wipes the picture the description is drawn into.
 * HOW: $700 bytes of zeros at $7E:A271, 32 words in a turn of the original's loop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDescriptionWipe(void)
{
    enum { PICTURE_BYTES = 0x0700 };
    u16 at;

    for (at = 0; at != PICTURE_BYTES; at = (u16)(at + 2)) {
        wr16(menu_letter_strip + at, 0);
    }
}

/*
 * @routine C3:A80E MenuDescriptionTask
 * WHAT IT DOES: Task: the description under the list.
 * HOW: Jump table of three states: wipe and begin, write, begin again without wiping.
 * WAITS: no.
 * Entry: A is twice the state. Exit: false ends the task.
 */
bool MenuDescriptionTask(u16 a)
{
    return MenuDescriptionStateTable(a);
}

/*
 * @routine C3:A818 MenuDescriptionBegin
 * WHAT IT DOES: First state of the description: wipes the old one and begins.
 * HOW: Goes on into the third state's part.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool MenuDescriptionBegin(void)
{
    MenuDescriptionWipe();
    return MenuDescriptionBeginAgain();
}

/*
 * @routine C3:A81B MenuDescriptionBeginAgain
 * WHAT IT DOES: Third state of the description, after its end: writes it from the first letter again,
 * over the same letters.
 * HOW: The pen at $8D goes to the left edge, the task's letter count at $33CA and line at $344A to
 * 0, and the second state follows in this same frame.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool MenuDescriptionBeginAgain(void)
{
    u16 task;

    wr8(menu_letter_pen, 0);
    task = rd16(menu_task_slot);
    wr8(menu_task_state + task, 1);
    wr16(menu_task_across + task, 0);
    wr16(menu_task_down + task, 0);
    return MenuDescriptionWrite();
}

/* Whether the description must be begun anew: a page is turned with L or R in a list that
   scrolls, the hand moves (unless bit 5 of $45 is set), or bit 4 of $45 holds it back. */
static bool begin_anew(void)
{
    enum { LIST_ARROWS = 0xC0, L_AND_R = 0x30, DIRECTIONS = 0x0F, HAND_MAY_MOVE = 0x20, HELD_BACK = 0x10 };

    if ((rd8(menu_hands_shown) & LIST_ARROWS) && (rd8(menu_buttons_held) & L_AND_R)) {
        return true;
    }
    if (!(rd8(menu_mode_flags) & HAND_MAY_MOVE) && (rd8(menu_buttons_held + 1) & DIRECTIONS)) {
        return true;
    }
    return (rd8(menu_mode_flags) & HELD_BACK) != 0;
}

/*
 * @routine C3:A82F MenuDescriptionWrite
 * WHAT IT DOES: Second state of the description: writes one letter.
 * HOW: The text is at $9EC9. 0 is its end: state 2 follows and bit 0 of $45 is set. 1 begins the
 * second line, $380 bytes further on in the picture. After a letter the picture is made the second
 * block to be sent. When the hand moves, state 0 follows, which wipes the text. At menu step $17
 * the picture is wiped and the task ends.
 * WAITS: no.
 * Entry: the task at $2D. Exit: false ends the task, true keeps it.
 */
bool MenuDescriptionWrite(void)
{
    enum { STEP_ENDS_IT = 0x17, SECOND_LINE = 0x0380, END = 0, NEW_LINE = 1 };
    u16 task, at;
    u8 letter;

    if (rd8(menu_step) == STEP_ENDS_IT) {
        MenuDescriptionWipe();
        MenuLetterStripAsk();
        return false;
    }
    if (begin_anew()) {
        task = rd16(menu_task_slot);
        wr8(menu_task_state + task, 0);
        return true;
    }
    task = rd16(menu_task_slot);
    wr16(menu_scratch_bank_2, rd16(menu_task_down + task));
    at = rd16(menu_task_across + task);
    letter = rd8(menu_letter_text + at);
    if (letter == END) {
        set8(menu_mode_flags, 0x01);
        task = rd16(menu_task_slot);
        wr8(menu_task_state + task, 2);
        return true;
    }
    if (letter == NEW_LINE) {
        wr8(menu_letter_pen, 0);
        wr16(menu_task_down + task, SECOND_LINE);
    } else {
#if JP
        struct r_a8_x16 found = MenuLetterFind(letter, at);

        letter = found.a;
        at = found.x;
#else
        letter = MenuLetterNumber(letter);
#endif
        MenuLetterJoin(letter);
    }
    at++;
    task = rd16(menu_task_slot);
    wr16(menu_task_across + task, at);
    MenuLetterStripAsk();
    return true;
}

#if JP
/*
 * @routine_jp C3:B1EC MenuLetterFind
 * WHAT IT DOES: Finds which picture a letter of a Japanese description has.
 * HOW: The codes $1C to $1F each pick another part of the letters' pictures, and the letter is the
 * byte after them. All others are in the first part, by their own number.
 * WAITS: no.
 * Entry: A is the code, X its place in the text at $9EC9. Exit: A is the letter's number in its
 * part, X the place of the last byte read, $EB where the part begins.
 */
struct r_a8_x16 MenuLetterFind(u8 a, u16 x)
{
    switch (a) {
    case 0x1C:
        return MenuLetterPartSecond(x);
    case 0x1D:
        return MenuLetterSecondSet(x);
    case 0x1E:
        return MenuLetterThirdSet(x);
    case 0x1F:
        return MenuLetterFourthSet(x);
    default:
        return (struct r_a8_x16){ MenuLetterNumber(a), x };
    }
}
#endif

/*
 * @routine C3:A8A9 MenuLetterNumber
 * WHAT IT DOES: Turns a letter's code into its number among the small letters' pictures.
 * HOW: Takes the first code off, $80 in the US version and $20 in the Japanese, and says that the
 * pictures begin at 0.
 * WAITS: no.
 * Entry: the code. Exit: the number; $EB is 0.
 */
u8 MenuLetterNumber(u8 a)
{
    u8 number = (u8)(a - VER(0x80, 0x20));

    wr8(menu_scratch_address_2, 0);
    wr8(menu_scratch_address_2 + 1, 0);
    MenuLetterSetEnd();
    return number;
}

#if JP
/*
 * @routine_jp C3:B205 MenuLetterPartSecond
 * WHAT IT DOES: Code $1C: the letter is in the part of the pictures at $1340.
 * HOW: Sets $EB; the shared end reads the letter.
 * WAITS: no.
 * Entry: X is the code's place in the text. Exit: A is the letter, X its place.
 */
struct r_a8_x16 MenuLetterPartSecond(u16 x)
{
    wr16(menu_scratch_address_2, 0x1340);
    return MenuLetterAfterMark(x);
}
#endif
