/*
 * message_script.c: the text of battle messages: what is said in scenes, and the names of attacks and items shown at
 * the top. A message is a string of letters and codes, ended by 0; bytes below 0x20 are codes, some with an operand
 * behind them.
 */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "data/btlgfx_menus_tables.h"

#include <string.h>

MessageText message_text;
Cell message_map[MESSAGE_ROWS][MESSAGE_COLUMNS];

void message_text_start(void)
{
    message_text = (MessageText){ 0 };
    memset(message_map, 0, sizeof message_map);
    BattleGfxMessageClearPicture();
}

typedef enum {
    CODE_NEW_LINE = 0x01, CODE_CHARACTER = 0x02, CODE_PAUSE_SECOND = 0x05, CODE_PAUSE = 0x06, CODE_WAIT_BUTTON = 0x07,
    CODE_COMMAND = 0x0C, CODE_ITEM = 0x0E, CODE_ATTACK = 0x0F, CODE_NUMBER_1 = 0x10, CODE_NUMBER_2 = 0x11,
    CODE_NAME = 0x12, CODE_NUMBER_3 = 0x13, CODE_NUMBER_4 = 0x14,
#if JP
    CODE_PAGE_1 = 0x1C, CODE_PAGE_4 = 0x1F,     /* one of 256 more letters of the font, by the operand */
#endif
    CODES = 0x20
} MessageCode;

/* What the operand of CODE_NAME says: the kind of thing that message_values names. */
typedef enum { NAMES_MEMBER, NAMES_ITEM, NAMES_ATTACK, NAMES_COMMAND } NameKind;

static bool code_has_operand(u8 code)
{
    switch (code) {
    case CODE_CHARACTER:
    case CODE_PAUSE:
    case CODE_COMMAND:
    case CODE_ITEM:
    case CODE_ATTACK:
    case CODE_NAME:
        return true;
    default:
#if JP
        return code >= CODE_PAGE_1 && code <= CODE_PAGE_4;
#else
        return false;
#endif
    }
}

/* A letter as texts and names have it. */
static Flow print_letter(u8 letter)
{
    enum { NUMBER_IN_FONT = VER(0x60, 0) };     /* the font has it so much further up */

    return BattleGfxMessagePutLetter((u8)(letter - NUMBER_IN_FONT));
}

/* The letters of a name, up to where the empty ones behind it begin. */
static Flow print_letters(const u8 *letters, u8 count)
{
    struct { u8 next; } *k;

    (void)FLOW_ENTER(k);
    while (k->next < count && letters[k->next] != NOTHING) {
        if (print_letter(letters[k->next]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->next++;
    }
    return flow_done();
}

/*
 * @routine C1:5FA5 BattleGfxMessageBlanks
 * WHAT IT DOES: Writes some blanks.
 */
static Flow BattleGfxMessageBlanks(u8 count)
{
    struct { u8 written; } *k;

    (void)FLOW_ENTER(k);
    while (k->written < count) {
        if (print_letter(NOTHING) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        k->written++;
    }
    return flow_done();
}

/*
 * @routine C1:5E2F BattleGfxMessagePause
 * @routine C1:5E9C BattleGfxMessagePauseFor
 * @routine C1:5EA4 BattleGfxMessagePauseSecond
 * WHAT IT DOES: Pauses the message for some frames, then shows it as it stands.
 */
static Flow BattleGfxMessagePause(u8 frames)
{
    enum { PAUSING, SHOWING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case PAUSING:
        if (BattleGfxWaitFrames(frames) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:5E91 BattleGfxMessageWaitButton
 * WHAT IT DOES: Stays until the player presses A, and keeps in mind that the text had a wait of its own.
 */
static Flow BattleGfxMessageWaitButton(void)
{
    (void)FLOW_ENTER_PLAIN();
    message_text.waited = true;
    message_text.waits = true;
    do {
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    } while ((buttons.repeating & BUTTON_A) == 0);
    message_text.waits = false;
    return flow_done();
}

/*
 * @routine C1:5EA9 BattleGfxMessageCharacterName
 * WHAT IT DOES: Writes the name of the character with a number; nothing if nobody has it.
 */
static Flow BattleGfxMessageCharacterName(u8 number)
{
    for (u8 n = 0; n < CHARACTERS; n++) {
        if (game.characters[n].number == number) {
            return print_letters(game.characters[n].name, NAME_LETTERS);
        }
    }
    return FLOW_DONE;
}

/*
 * @routine C1:5F13 BattleGfxMessageCommandName
 * @routine C1:5F09 BattleGfxMessageCommand
 * @routine C1:5F10 BattleGfxMessageCommandSetAside
 * WHAT IT DOES: Writes the name of a battle command; nothing for none.
 */
static Flow BattleGfxMessageCommandName(u8 command)
{
    if (command == NO_COMMAND) {
        return FLOW_DONE;
    }
    return print_letters(command_names[command], sizeof command_names[0]);
}

/*
 * @routine C1:5FB5 BattleGfxMessageAttackName
 * @routine C1:5FB0 BattleGfxMessageAttack
 * @routine C1:5EFD BattleGfxMessageAttackSetAside
 * WHAT IT DOES: Writes the name of an attack: a spell without the little picture of its kind, an esper, or any other;
 * nothing for none.
 */
static Flow BattleGfxMessageAttackName(u8 attack)
{
    if (attack == NOTHING) {
        return FLOW_DONE;
    }
    if (attack < FIRST_ESPER_ATTACK) {
        return print_letters(spell_names[attack] + 1, sizeof spell_names[0] - 1);
    }
    if (attack < FIRST_OTHER_ATTACK) {
        return print_letters(esper_names[attack - FIRST_ESPER_ATTACK], sizeof esper_names[0]);
    }
    return print_letters(attack_names[attack - FIRST_OTHER_ATTACK], sizeof attack_names[0]);
}

/*
 * @routine C1:6045 BattleGfxMessageItemName
 * @routine C1:6040 BattleGfxMessageItem
 * @routine C1:5F03 BattleGfxMessageItemSetAside
 * WHAT IT DOES: Writes the name of an item without the little picture of its kind; blanks for none.
 */
static Flow BattleGfxMessageItemName(u8 item)
{
    if (item == NOTHING) {
        return BattleGfxMessageBlanks(sizeof item_names[0]);
    }
    return print_letters(item_names[item] + 1, sizeof item_names[0] - 1);
}

/*
 * @routine C1:5EE3 BattleGfxMessageName
 * @routine C1:5F3D BattleGfxMessageMemberName
 * WHAT IT DOES: Writes a name that the battle has set aside.
 */
static Flow BattleGfxMessageName(NameKind kind)
{
    switch (kind) {
    case NAMES_MEMBER:
        return print_letters(member_looks[message_values[1]].name, NAME_LETTERS);
    case NAMES_ITEM:
        return BattleGfxMessageItemName((u8)message_values[0]);
    case NAMES_ATTACK:
        return BattleGfxMessageAttackName((u8)message_values[0]);
    case NAMES_COMMAND:
        return BattleGfxMessageCommandName((u8)message_values[0]);
    }
    return FLOW_DONE;
}

/*
 * @routine C1:5F80 BattleGfxMessageNumber
 * @routine C1:5F72 BattleGfxMessageNumberFirst
 * @routine C1:5F7A BattleGfxMessageNumberSecond
 * @routine C1:5F6A BattleGfxMessageNumberThird
 * @routine C1:5F62 BattleGfxMessageNumberFourth
 * WHAT IT DOES: Writes a number of up to eight digits without the noughts in front.
 */
static Flow BattleGfxMessageNumber(u32 number)
{
    enum { MAKING, WRITING };
    enum { DIGIT_ZERO = VER(0xB4, 0x53) };
    struct {
        u8 digits[LONG_NUMBER_PLACES];
        u8 next;
    } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case MAKING:
        BattleGfxLongNumberDigits(number, DIGIT_ZERO, k->digits);
        while (k->next < LONG_NUMBER_PLACES - 1 && k->digits[k->next] == DIGIT_ZERO) {
            k->next++;
        }
        step->at = WRITING;
        // fall through
    case WRITING:
        while (k->next < LONG_NUMBER_PLACES) {
            if (print_letter(k->digits[k->next]) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->next++;
        }
    }
    return flow_done();
}

/* The message line's old text rolls out upward, a dot at a time. */
static Flow roll_line_out(void)
{
    enum { ROLLING, SHOWING };
    enum { ROWS = 16 };
    struct { u8 rows; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case ROLLING:
            if (k->rows == ROWS) {
                return flow_done();
            }
            k->rows++;
            BattleGfxMessageRollUp();
            step->at = SHOWING;
            // fall through
        case SHOWING:
            if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            step->at = ROLLING;
        }
    }
}

/* The next of a dialogue's four lines, which take turns. The first two times it is free anyway; from the third on the
   whole text slides up. */
static Flow next_dialogue_line(void)
{
    enum { TAKING_LINE, SHOWING, SLIDING };
    enum { FREE_LINES = 2, SLIDE_FRAMES = 4 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case TAKING_LINE:
        BattleGfxMessageClearPicture();
        /* The text begins in the first line without a new one, so the count is one behind the line. */
        message_text.line_next %= DIALOGUE_LINES;
        message_text.line_next++;
        message_text.first_tile = LETTERS_FONT + message_text.line_next % DIALOGUE_LINES * MESSAGE_TILES;
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (message_text.lines_full < FREE_LINES) {
            message_text.lines_full++;
            break;
        }
        list_scroll_frames = SLIDE_FRAMES;
        menu_steps[0] = MENU_STEP_SLIDE_TEXT;
        step->at = SLIDING;
        // fall through
    case SLIDING:
        do {
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } while (menu_steps[0] != MENU_STEP_NOTHING);
    }
    return flow_done();
}

/*
 * @routine C1:6089 BattleGfxMessageNewLine
 * @routine C1:5E19 BattleGfxMessageOneFrame
 * WHAT IT DOES: Begins a new line.
 */
static Flow BattleGfxMessageNewLine(void)
{
    message_text.width = 0;
    return message_text.dialogue ? next_dialogue_line() : roll_line_out();
}

/*
 * @routine C1:5E4C BattleGfxMessageCode
 * @routine_jp C1:60C7 BattleGfxMessageKanjiPageOne
 * @routine_jp C1:60CE BattleGfxMessageKanjiPageTwo
 * @routine_jp C1:60D5 BattleGfxMessageKanjiPageThree
 * @routine_jp C1:60DC BattleGfxMessageKanjiPageFour
 * WHAT IT DOES: Does what one of a message's codes asks for. operand: the byte behind it, for those that have one. A
 * number that stands for no code does nothing.
 */
static Flow BattleGfxMessageCode(u8 code, u8 operand)
{
    enum { FRAMES_OF_A_SECOND = 60 };

#if JP
    if (code >= CODE_PAGE_1 && code <= CODE_PAGE_4) {
        return BattleGfxMessagePutLetter((u16)((code - CODE_PAGE_1 + 1) * 256 + operand));
    }
#endif
    switch (code) {
    case CODE_NEW_LINE:
        return BattleGfxMessageNewLine();
    case CODE_CHARACTER:
        return BattleGfxMessageCharacterName(operand);
    case CODE_PAUSE_SECOND:
        return BattleGfxMessagePause(FRAMES_OF_A_SECOND);
    case CODE_PAUSE:
        return BattleGfxMessagePause(operand);
    case CODE_WAIT_BUTTON:
        return BattleGfxMessageWaitButton();
    case CODE_COMMAND:
        return BattleGfxMessageCommandName(operand);
    case CODE_ITEM:
        return BattleGfxMessageItemName(operand);
    case CODE_ATTACK:
        return BattleGfxMessageAttackName(operand);
    case CODE_NUMBER_1:
        return BattleGfxMessageNumber(message_values[0]);
    case CODE_NUMBER_2:
        return BattleGfxMessageNumber(message_values[1]);
    case CODE_NAME:
        return BattleGfxMessageName(operand);
    case CODE_NUMBER_3:
        return BattleGfxMessageNumber(message_values[2]);
    case CODE_NUMBER_4:
        return BattleGfxMessageNumber(message_values[3]);
    default:
        return FLOW_DONE;
    }
}

/*
 * @routine C1:5DD2 BattleGfxMessageRun
 * WHAT IT DOES: Writes a whole message on the screen, letters and codes in turn, and stays until its end.
 */
Flow BattleGfxMessageRun(const u8 *text)
{
    enum { STARTING, WRITING, SHOWING };
    struct { u16 at; } *k;                      /* from the start of the text */
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case STARTING:
        message_text.waited = false;
        message_text.waits = false;
        message_text.width = 0;
        step->at = WRITING;
        // fall through
    case WRITING:
        while (text[k->at] != 0) {
            u8 letter = text[k->at];
            bool operand = letter < CODES && code_has_operand(letter);
            Flow flow = letter < CODES ? BattleGfxMessageCode(letter, operand ? text[k->at + 1] : 0) : print_letter(letter);

            if (flow == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->at += operand ? 2 : 1;
        }
        step->at = SHOWING;
        // fall through
    case SHOWING:
        if (BattleGfxMessageSendPicture() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
