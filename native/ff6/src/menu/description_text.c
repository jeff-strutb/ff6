/* The description of an item or spell, written a letter a frame by a task. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "system/state.h"

/* What is to be written, and where the next letter goes. The pen is kept here because the small names and words of
   other screens are written with the same one. */
static Bytes description;
static LetterPen description_pen;
STATE_LINK(description.at);
STATE_LINK(description_pen.tiles);

/*
 * @routine C3:5738 MenuExplain
 * @routine C3:573C MenuExplainNumber
 * @routine C3:5745 MenuExplainCopy
 * @routine C3:5763 MenuExplainEnd
 * @routine C3:5767 MenuExplainZeroNumber
 * @routine C3:576D MenuExplainNothing
 * WHAT IT DOES: Chooses the text that the description's task writes: a thing's, or a blank for NOTHING.
 */
void MenuExplain(const BlockSet *texts, u8 number)
{
    static const u8 blank[] = { LETTER_EMPTY, 0 };

    description = number == NOTHING ? (Bytes){ blank, sizeof blank } : block(texts, number);
}

/*
 * @routine C3:A796 MenuDescriptionWipe
 * WHAT IT DOES: Wipes the two lines of tiles the description is drawn into.
 */
void MenuDescriptionWipe(void)
{
    MenuLettersClear(&menu_letters_3, LETTERS_3_STRIP, 2 * DESCRIPTION_LINE_TILES);
}

static void begin_line(unsigned line)
{
    MenuLettersBegin(&menu_letters_3, LETTERS_3_STRIP + line * DESCRIPTION_LINE_TILES);
    description_pen = menu_pen;
}

/* Whether the description must be begun anew: a page is turned with L or R in a list that scrolls, the hand moves
   (unless menu_shows.description_goes_on) or is led by a finger, or it is held back. */
static bool begin_anew(void)
{
    if (MenuTouchHandMoved()) {
        return true;
    }
    if ((menu_hands_shown & ARROWS) && (buttons.held & (BUTTON_L | BUTTON_R))) {
        return true;
    }
    if (!menu_shows.description_goes_on && (buttons.held & BUTTONS_DIRECTIONS)) {
        return true;
    }
    return menu_shows.no_description;
}

/*
 * @routine C3:A80E MenuDescriptionTask
 * @routine C3:A818 MenuDescriptionBegin
 * @routine C3:A81B MenuDescriptionBeginAgain
 * @routine C3:A82F MenuDescriptionWrite
 * WHAT IT DOES: Task: the description under the list, a letter a frame.
 * HOW: When the hand moves, the old one is wiped and the new one begins; at its end it is written again from its first
 * letter, over the same letters. Where the bag's three words are chosen from, it is wiped and the task ends.
 */
bool MenuDescriptionTask(MenuTask *task)
{
    enum { WIPES, WRITES, WRITES_AGAIN };
    enum { END = 0, NEW_LINE = 1 };
    const u8 *next;

    if (task->state != WRITES) {
        if (task->state == WIPES) {
            MenuDescriptionWipe();
        }
        begin_line(0);
        task->counter = 0;              /* how far it is in the text */
        task->state = WRITES;
    }
    if (menu_step == STEP_BAG_OPTIONS) {
        MenuDescriptionWipe();
        return false;
    }
    if (begin_anew()) {
        task->state = WIPES;
        return true;
    }
    if (task->counter >= description.size || description.at[task->counter] == END) {
        task->state = WRITES_AGAIN;
        return true;
    }
    if (description.at[task->counter] == NEW_LINE) {
        begin_line(1);
        task->counter++;
        return true;
    }
    next = description.at + task->counter;
    menu_pen = description_pen;
    MenuLetterJoin(MenuLetterNext(&next));
    description_pen = menu_pen;
    task->counter = (u16)(next - description.at);
    return true;
}

/*
 * @routine_jp C3:B1EC MenuLetterFind
 * @routine C3:A8A9 MenuLetterNumber
 * @routine_jp C3:B205 MenuLetterPartSecond
 * WHAT IT DOES: Finds the next letter of a text among those of dialog_font.
 * HOW: The US version's codes begin at 0x80. In the Japanese one the marks 0x1C to 0x1F each turn to a further set, and
 * the letter is behind them.
 */
u16 MenuLetterNext(const u8 **letters)
{
    u8 code = *(*letters)++;

#if JP
    static const u16 SETS[] = { 0x100, LETTER_SET_2, LETTER_SET_3, LETTER_SET_4 };
    enum { FIRST_MARK = 0x1C, LAST_MARK = 0x1F };

    if (code >= FIRST_MARK && code <= LAST_MARK) {
        return SETS[code - FIRST_MARK] + *(*letters)++;
    }
    return code;
#else
    enum { FIRST_CODE = 0x80 };

    return (u8)(code - FIRST_CODE) + LETTER_SET_1;
#endif
}
