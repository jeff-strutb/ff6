/*
 * dialog_script.c: the text of a message: reading it byte by byte, its codes,
 * and the names and numbers it has put into the text.
 */
#include "data/btlgfx_targets_tables.h"
#include "data/field_events_tables.h"
#include "field/field_events.h"

u16 dialog_item;
u32 dialog_number;
u8 choice_count;
u8 choice_cells[CHOICE_LINES];
bool dialog_expanding;

/* The bytes of a text below FIRST_LETTER. The names of the characters are CODE_NAMES up to and without CODE_PAUSE. */
enum {
    CODE_END = 0x00,
    CODE_NEW_LINE = 0x01,
    CODE_NAMES = 0x02,
    CODE_PAUSE = 0x10,                  /* a second */
    CODE_PAUSE_QUARTERS = 0x11,         /* operand: quarter seconds */
    CODE_NO_WAIT = 0x12,                /* the text goes on by itself, without the button */
    CODE_NEW_PAGE = 0x13,
    CODE_BLANKS = 0x14,                 /* operand: how many */
    CODE_CHOICE_LINE = 0x15,
    CODE_WAIT_QUARTERS = 0x16,          /* operand: waits for the button, but at most so many quarter seconds */
    CODE_NUMBER = 0x19,
    CODE_ITEM = 0x1A,
    CODE_SPELL = 0x1B,
    CODE_LETTER_PAGES = 0x1B,           /* a code above it, less it, is the page of the letter that follows */
    FIRST_LETTER = 0x20
};

enum { QUARTER = 15 };                  /* frames */
enum { LETTERS_IN_PAGE = 256, BLANK = 0xFF };
#define LETTERS_OF_NAMES VER(0x60, 0)        /* names are stored so far above the letters of texts */
#define DIGIT_0 VER(0x54, 0x53)
#define BLANK_IN_RUN VER(0x7F, 0xFF)

/* What a code stands for, spelt out as text, ended by a zero; the letters come from here while dialog_expanding. What
   was behind the end stays. */
static u8 expansion[256];
static unsigned expansion_at;

/* Draws the next letter of what is spelt out. After the last the script goes on, one byte further. */
static void draw_expanded_letter(void)
{
    const u8 *next = &expansion[expansion_at];
    unsigned bytes = 1;
    u16 letter = next[0];

    if (JP && next[0] < FIRST_LETTER) { /* the letter's page and the letter in it */
        letter = (u16)((u8)(next[0] - CODE_LETTER_PAGES) * LETTERS_IN_PAGE + next[1]);
        bytes = 2;
    }
    dialog_expanding = true;
    if (!FieldDialogDrawLetter(letter)) {
        return;
    }
    dialog_expanding = next[bytes] != 0;
    if (dialog_expanding) {
        expansion_at += bytes;
    } else {
        dialog_script++;
    }
}

/* What stands in the expansion ends at `end`, and its first letter is drawn. If there is none the script goes on. */
static void begin_expansion(unsigned end)
{
    if (end == 0) {
        dialog_script++;
        return;
    }
    expansion[end] = 0;
    expansion_at = 0;
    draw_expanded_letter();
}

/* Spells out a stored name of at most `longest` letters. */
static void expand_name(const u8 *name, unsigned longest)
{
    unsigned at = 0;

    while (at < longest && name[at] != NOTHING) {
        expansion[at] = (u8)(name[at] - LETTERS_OF_NAMES);
        at++;
    }
    begin_expansion(at);
}

/* The same for a character's name in the fifth page of letters, which there is in Japanese. */
static void expand_paged_name(const u8 *name)
{
    enum { PAGE_CODE = CODE_LETTER_PAGES + 4 };
    unsigned at = 0;

    for (unsigned n = 0; n < NAME_LETTERS && name[n] != NOTHING; n++) {
        expansion[at] = PAGE_CODE;
        expansion[at + 1] = name[n];
        at += 2;
    }
    begin_expansion(at);
}

/* Spells out the number that a text can show, seven digits at the most, without leading zeros. No amount is a 0. */
static void expand_number(void)
{
    enum { HIGHEST_DIGIT = 1000000 };
    unsigned at = 0;

    for (u32 unit = HIGHEST_DIGIT; unit != 0; unit /= 10) {
        if (dialog_number >= unit || unit == 1) {
            expansion[at] = (u8)(DIGIT_0 + dialog_number / unit % 10);
            at++;
        }
    }
    begin_expansion(at);
}

/* Spells out a run of blanks. Nothing is drawn in this step: the script moves on to the operand, which is passed when
   the last blank is drawn. */
static void expand_blanks(u8 count)
{
    if (count == 0) {
        dialog_script += 2;
        return;
    }
    for (unsigned at = 0; at < count; at++) {
        expansion[at] = BLANK_IN_RUN;
    }
    expansion[count] = 0;
    expansion_at = 0;
    dialog_expanding = true;
    dialog_script++;
}

/* The bytes that stand for several letters: in Japanese for a phrase or a character's name, in English for a pair. */
enum { FIRST_PHRASE = 0xD8, FIRST_NAME = 0xF0, FIRST_PAIR = 0x80 };

static void expand_phrase(u8 code)
{
    Bytes phrase = block(&dialog_phrases, code - FIRST_PHRASE);

    for (unsigned at = 0; at < phrase.size; at++) {
        expansion[at] = phrase.at[at];
    }
    begin_expansion(phrase.size);
}

static void expand_pair(u8 code)
{
    const LetterPair *pair = &letter_pairs[code - FIRST_PAIR];

    expansion[0] = pair->first;
    expansion[1] = pair->second;
    begin_expansion(2);
}

static void draw_script_letter(u16 letter, unsigned bytes)
{
    if (FieldDialogDrawLetter(letter)) {
        dialog_script += bytes;
    }
}

/* A byte that is a letter, or stands for several. */
static void step_letter(u8 code)
{
    if (JP ? code < FIRST_PHRASE || code == BLANK : code < FIRST_PAIR) {
        draw_script_letter(code, 1);
    } else if (!JP) {
        expand_pair(code);
    } else if (code < FIRST_NAME) {
        expand_phrase(code);
    } else {
        expand_name(game.characters[code - FIRST_NAME].name, NAME_LETTERS);
    }
}

static void expand_character_name(u8 code)
{
    const u8 *name = game.characters[code - CODE_NAMES].name;

    if (JP) {
        expand_paged_name(name);
    } else {
        expand_name(name, NAME_LETTERS);
    }
}

/* The line of a choice: the hand's place is noted, and a blank is drawn there for it. */
static void begin_choice_line(void)
{
    if (!(locked_rows & (1u << (dialog_cell / DIALOG_CELLS_IN_LINE)))) {
        choice_cells[choice_count++] = dialog_cell;
    }
    draw_script_letter(BLANK, 1);
}

/*
 * @routine C0:825F FieldDialogStep
 * WHAT IT DOES: Takes one step through the text: draws one letter, or carries out one code.
 * HOW: While something is spelt out the next letter comes from there. Else it is the script's next byte: a code, a
 * letter, or a byte that stands for more: a pair of letters in English; in Japanese a phrase, or a
 * character's name in the letters of the first page.
 * The code for a spell's name shows the first spell of all, for nothing in the game says which it should be, and no
 * event opens the one message that has it.
 */
void FieldDialogStep(void)
{
    /* behind the little picture that a name begins with */
    const int ITEM_LETTERS = VER(12, 8);
    const int SPELL_LETTERS = VER(6, 4);
    u8 code, operand;

    if (dialog_expanding) {
        draw_expanded_letter();
        return;
    }
    code = dialog_script[0];
    if (code == CODE_END) {
        FieldDialogNewPage();
        dialog_state = DIALOG_ENDED;
        return;
    }
    if (code >= FIRST_LETTER) {
        step_letter(code);
        return;
    }
    if (code >= CODE_NAMES && code < CODE_PAUSE) {
        expand_character_name(code);
        return;
    }

    operand = dialog_script[1];
    switch (code) {
    case CODE_NEW_LINE:
        FieldDialogNewLine();
        dialog_script++;
        break;
    case CODE_PAUSE:
        dialog_pause = 4 * QUARTER;
        dialog_script++;
        break;
    case CODE_PAUSE_QUARTERS:
        dialog_pause = (u16)(operand * QUARTER);
        dialog_script += 2;
        break;
    case CODE_NO_WAIT:
        dialog_time_limit = (DialogTimeLimit){ .on = true, .frames = 1 };
        dialog_script++;
        break;
    case CODE_NEW_PAGE:
        FieldDialogNewPage();
        dialog_script++;
        break;
    case CODE_BLANKS:
        expand_blanks(operand);
        break;
    case CODE_CHOICE_LINE:
        begin_choice_line();
        break;
    case CODE_WAIT_QUARTERS:
        dialog_time_limit = (DialogTimeLimit){ .on = true, .frames = (u16)(operand * QUARTER) };
        dialog_key_wait = DIALOG_KEY_PRESS;
        dialog_script += 2;
        break;
    case CODE_NUMBER:
        expand_number();
        break;
    case CODE_ITEM:
        expand_name(item_names[dialog_item] + 1, ITEM_LETTERS);
        break;
    case CODE_SPELL:
        expand_name(spell_names[0] + 1, SPELL_LETTERS);
        break;
    default:
        draw_script_letter((u16)((code - CODE_LETTER_PAGES) * LETTERS_IN_PAGE + operand), 2);
        break;
    }
}

/*
 * @routine C0:824D FieldDialogWrapAndStep
 * WHAT IT DOES: Starts a new line when the word ahead would not fit into the window, or else takes the text's next
 * step. Only the English text wraps its words; the Japanese one has a line's end wherever it needs one.
 */
void FieldDialogWrapAndStep(void)
{
    if (!JP && dialog_pen + DialogMeasureWord(dialog_expanding) >= DIALOG_RIGHT_EDGE) {
        FieldDialogNewLine();
        return;
    }
    FieldDialogStep();
}
