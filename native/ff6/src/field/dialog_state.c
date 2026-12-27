/*
 * dialog_state.c: the message window's state: cleared for a new map, a message
 * chosen, and its round from frame to frame.
 */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "input/pads.h"
#include "input/touch.h"
#include "system/chapters.h"
#include "system/state.h"

DialogWindow dialog_window_state;
DialogState dialog_state;
const u8 *dialog_script;
STATE_LINK(dialog_script);
DialogKeyWait dialog_key_wait;
u8 dialog_clear_step;
u16 dialog_pause;
DialogTimeLimit dialog_time_limit;
u8 dialog_answer;
bool chapter_menu;
u16 locked_rows;

static u16 message;                     /* the one opened last */
static bool answer_key_held;            /* a direction button has moved the hand and is still down */

/*
 * @routine C0:7F64 DialogReset
 * @routine C0:857E FieldDialogClearVram
 * WHAT IT DOES: Puts the dialogue to its start for a new map: no text, no waits, no choice, and its tiles empty.
 */
void DialogReset(void)
{
    chapter_menu = false;
    locked_rows = 0;
    dialog_state = DIALOG_NONE;
    dialog_clear_step = 0;
    dialog_key_wait = DIALOG_KEY_NONE;
    answer_key_held = false;
    dialog_answer = 0;
    choice_count = 0;
    dialog_expanding = false;
    dialog_cell = 0;
    dialog_pause = 0;
    dialog_time_limit = (DialogTimeLimit){ .on = false, .frames = 0 };
    dialog_pen = DIALOG_LEFT_EDGE;
    FieldDialogClearStrip();
    tiles_clear(&field_layer3_tiles, DIALOG_FIRST_TILE, DIALOG_TILES);
}

/*
 * @routine C0:7FBF DialogOpenMessage
 * WHAT IT DOES: Starts the text of a message.
 */
void DialogOpenMessage(u16 number)
{
    const u8 *with_touch = field_touch_message(number);

    message = number;
    dialog_script = with_touch != NULL ? with_touch : block(&dialog_messages, number).at;
    /* The chapter list carries the first event flag and, for each row that can be locked, those of which one opens it. */
    chapter_menu = dialog_script[0] == 0x17 && dialog_script[1] == 0x18;
    locked_rows = 0;
    if (chapter_menu) {
        enum { FIRST_FLAG = 2, MASKS = 3, ROWS = CHAPTER_LINES - 1, ALWAYS = 0x8000 };
        unsigned won = ALWAYS;
        for (unsigned bit = 0; bit < CHAPTERS; bit++) {
            if (event_flag(dialog_script[FIRST_FLAG] + bit)) {
                won |= 1u << bit;
            }
        }
        for (unsigned row = 0; row < ROWS; row++) {
            if (!(won & script_word(&dialog_script[MASKS + 2 * row]))) {
                locked_rows |= (u16)(1u << row);
            }
        }
        dialog_script += MASKS + 2 * ROWS;
    }
    dialog_state = DIALOG_RUNS;
}

/* The open message from its beginning, in the present language. */
void DialogOpenAgain(void)
{
    DialogOpenMessage(message);
}

/* The two tiles at the left of a choice's line, where the hand stands. */
static u32 hand_tile(void)
{
    return DIALOG_FIRST_TILE + (u32)choice_cells[dialog_answer] * DIALOG_CELL_TILES;
}

static void move_hand(u32 hand_before)
{
    enum { HAND_TILES = 2 };

    tiles_clear(&field_layer3_tiles, hand_before, HAND_TILES);
    tiles_write(&field_layer3_tiles, hand_tile(), choice_cursor, HAND_TILES);
}

/* Whether an answer has been touched, which then is the one the hand is at: of those on the touched line of text the
   last that begins left of the finger, or else the first. */
static bool answer_touched(void)
{
    enum { TEXT_LEFT = 16, CELL_DOTS = 16 };
    u32 hand_before = hand_tile();
    int column, line, found = -1;

    if (!touch_tapped_picture(&column, &line)) {
        return false;
    }
    line = field_text_line_at(line);
    for (int answer = 0; answer < choice_count; answer++) {
        int cell = choice_cells[answer];

        if (cell / DIALOG_CELLS_IN_LINE == line
            && (found < 0 || TEXT_LEFT + cell % DIALOG_CELLS_IN_LINE * CELL_DOTS <= column)) {
            found = answer;
        }
    }
    if (found < 0) {
        return false;
    }
    dialog_answer = (u8)found;
    move_hand(hand_before);
    return true;
}

/* Lets the player go through the answers, one step to each press, and draws the hand at the one he is at. */
static void choose_answer(void)
{
    u32 hand_before = hand_tile();

    if (!(buttons.held & BUTTONS_DIRECTIONS)) {
        answer_key_held = false;
    } else if (answer_key_held) {
        return;
    } else if (buttons.held & (BUTTON_UP | BUTTON_LEFT)) {
        if (dialog_answer > 0) {
            dialog_answer--;
            answer_key_held = true;
        }
    } else if (dialog_answer + 1 != choice_count) {
        dialog_answer++;
        answer_key_held = true;
    }
    move_hand(hand_before);
}

/* The wait for the button has its time limit: when it is over the text goes on by itself, and no choice is made. */
static void count_time_limit(void)
{
    if (!dialog_time_limit.on) {
        return;
    }
    if (dialog_time_limit.frames != 0) {
        dialog_time_limit.frames--;
        return;
    }
    dialog_time_limit.on = false;
    dialog_key_wait = DIALOG_KEY_NONE;
    choice_count = 0;
}

static void wait_for_button(void)
{
    bool down = (buttons.held & BUTTON_A) != 0;

    if (choice_count >= 2) {
        choose_answer();
        down |= dialog_key_wait == DIALOG_KEY_PRESS && answer_touched();
    }
    if (dialog_key_wait == DIALOG_KEY_RELEASE && !down) {
        dialog_key_wait = DIALOG_KEY_PRESS;
    } else if (dialog_key_wait == DIALOG_KEY_PRESS && down) {
        if (chapter_menu) {
            /* Only open rows have a cursor stop. The branch table still includes every row. */
            dialog_answer = choice_cells[dialog_answer] / DIALOG_CELLS_IN_LINE;
        }
        dialog_key_wait = DIALOG_KEY_NONE;
        choice_count = 0;
        dialog_time_limit.on = false;
    }
}

static void show_text_colours(void)
{
    enum { LETTER_COLOUR = 1, SHADOW_COLOUR = 2, BOTH_COLOUR = 3 };
    u16 letters = game.settings.text_colour;

    field_colours_kept[SHADOW_COLOUR] = 0;
    field_colours[SHADOW_COLOUR] = 0;
    field_colours_kept[LETTER_COLOUR] = letters;
    field_colours[LETTER_COLOUR] = letters;
    if (chapter_menu) {
        letters = (letters & 0x7BDE) >> 1;
    }
    field_colours_kept[BOTH_COLOUR] = letters;
    field_colours[BOTH_COLOUR] = letters;
}

/*
 * @routine C0:85B0 FieldDialogClearPart
 * WHAT IT DOES: Empties one of the eight parts of the text while a page is being cleared: the lines from the top, of
 * each the left half and then the right.
 * HOW: The step says which: it is 8 for the first part and 1 for the last. A part is seven cells: the last two of a
 * line are left alone, for no letter reaches them.
 */
static void FieldDialogClearPart(void)
{
    enum { PARTS_IN_LINE = 2, PART_CELLS = 7 };

    if (dialog_clear_step != 0) {
        u32 part = dialog_lines() * PARTS_IN_LINE - dialog_clear_step;
        u32 cell = part / PARTS_IN_LINE * DIALOG_CELLS_IN_LINE + part % PARTS_IN_LINE * PART_CELLS;

        tiles_clear(&field_layer3_tiles, DIALOG_FIRST_TILE + cell * DIALOG_CELL_TILES, PART_CELLS * DIALOG_CELL_TILES);
    }
}

/*
 * @routine C0:814C DialogUpdate
 * WHAT IT DOES: The dialogue's part of each frame: the text's colours, the map name's time, the text's waits, the
 * choice of an answer, the clearing of a full page, and the next letter.
 * HOW: A plain rest holds everything. While a button is awaited the direction buttons move the hand of a choice of two
 * answers or more. When nothing holds the text the next letter is drawn, or, if the text is over, the window shuts.
 */
void DialogUpdate(void)
{
    show_text_colours();
    if (map_name_clock != 0) {
        map_name_clock--;
        if (map_name_clock == 0) {
            MapNameCloseWindow();
        }
    }

    if (dialog_state == DIALOG_NONE) {
        return;
    }
    if (dialog_pause != 0) {
        dialog_pause--;
        return;
    }
    count_time_limit();
    if (dialog_key_wait != DIALOG_KEY_NONE) {
        wait_for_button();
    } else if (dialog_clear_step != 0) {
        dialog_clear_step--;
        if (chapter_menu) {
            dialog_clear_step = 0;
            tiles_clear(&field_layer3_tiles, DIALOG_FIRST_TILE, DIALOG_TILES);
        } else {
            FieldDialogClearPart();
        }
    } else if (dialog_state == DIALOG_RUNS) {
        FieldDialogWrapAndStep();
        /* The list of chapters is not something that is said: a line of it comes at once. */
        for (unsigned line = dialog_cell / DIALOG_CELLS_IN_LINE; chapter_menu && dialog_state == DIALOG_RUNS
             && dialog_key_wait == DIALOG_KEY_NONE && dialog_cell / DIALOG_CELLS_IN_LINE == line;) {
            FieldDialogWrapAndStep();
        }
    } else {
        dialog_window_state = DIALOG_WINDOW_SHUTS;
        dialog_state = DIALOG_NONE;
    }
}
