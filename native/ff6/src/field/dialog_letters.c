/*
 * dialog_letters.c: drawing the dialogue's letters, each with a shadow, into the
 * tiles of the text.
 */
#include <string.h>

#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_map.h"

u8 dialog_pen;
u8 dialog_cell;

enum {
    CELL_DOTS = 16, TILE_SIDE = 8,
    BLANK_ROWS = 4,                     /* above every letter in its cell */
    STRIP_ROWS = CELL_DOTS - BLANK_ROWS,
    STRIP_COLUMNS = 2 * CELL_DOTS
};
enum { DOT_LETTER = 1, DOT_SHADOW = 2 };    /* where both are the dot has both */

/* The cell the pen is in and the one after it. The first is put on the screen with each letter; what a letter leaves in
   the second shows once the pen has come there and the next letter is drawn, or the line is ended. */
static u8 letter_strip[STRIP_ROWS][STRIP_COLUMNS];

/*
 * @routine C0:88A9 FieldDialogClearStrip
 * WHAT IT DOES: Empties the strip that letters are drawn into.
 */
void FieldDialogClearStrip(void)
{
    memset(letter_strip, 0, sizeof letter_strip);
}

/*
 * @routine C0:8967 FieldDialogShiftStrip
 * WHAT IT DOES: Moves the strip one cell on: the second cell becomes the first and the second is emptied.
 */
static void FieldDialogShiftStrip(void)
{
    for (unsigned row = 0; row < STRIP_ROWS; row++) {
        memcpy(letter_strip[row], letter_strip[row] + CELL_DOTS, CELL_DOTS);
        memset(letter_strip[row] + CELL_DOTS, 0, CELL_DOTS);
    }
}

/*
 * @routine C0:898A FieldDialogShiftLetter
 * @routine C0:88D3 FieldDialogJoinLetter
 * WHAT IT DOES: Joins a letter into the strip at the pen's place, with its shadow one dot to the right and one down.
 */
static void FieldDialogJoinLetter(u16 letter)
{
    unsigned pen = dialog_pen % CELL_DOTS;

    for (unsigned row = 0; row < DIALOG_LETTER_ROWS; row++) {
        for (unsigned column = 0; column < DIALOG_LETTER_COLUMNS; column++) {
            if (dialog_font[letter].dots[row][column] != 0) {
                letter_strip[row][pen + column] |= DOT_LETTER;
                letter_strip[row + 1][pen + column + 1] |= DOT_SHADOW;
            }
        }
    }
}

/*
 * @routine C0:8642 FieldDialogMakeTiles
 * @routine C0:8609 FieldDialogSendLetter
 * WHAT IT DOES: Puts the strip's first cell into the text's tiles, where the pen is.
 */
static void FieldDialogMakeTiles(void)
{
    u32 first = DIALOG_FIRST_TILE + dialog_cell * DIALOG_CELL_TILES;
    Tile *tiles = tile_at(&field_layer3_tiles, first);

    for (unsigned y = 0; y < CELL_DOTS; y++) {
        for (unsigned x = 0; x < CELL_DOTS; x++) {
            Tile *tile = &tiles[x / TILE_SIDE * 2 + y / TILE_SIDE];

            u8 dot = y < BLANK_ROWS ? 0 : letter_strip[y - BLANK_ROWS][x];
            if (chapter_menu && (dot & DOT_LETTER)) {
                dot = (locked_rows & (1u << (dialog_cell / DIALOG_CELLS_IN_LINE))) ? 3 : DOT_LETTER;
            }
            tile->dots[y % TILE_SIDE][x % TILE_SIDE] = dot;
        }
    }
    tiles_changed(&field_layer3_tiles, first, DIALOG_CELL_TILES);
}

/* The page is full: the button is awaited, first until it is up and then until it is down. Then the page is cleared. */
static void ask_for_button(void)
{
    dialog_clear_step = (u8)(1 + 2 * dialog_lines());
    dialog_key_wait = DIALOG_KEY_RELEASE;
}

/* The line is over: the cell the pen is in is put on the screen with what the last letter left in it, and the pen goes
   to the beginning of another line. */
static void end_line(u8 next_cell)
{
    FieldDialogMakeTiles();
    FieldDialogClearStrip();
    dialog_pen = DIALOG_LEFT_EDGE;
    dialog_cell = next_cell;
}

/*
 * @routine C0:851A FieldDialogNewLine
 * WHAT IT DOES: Ends the line of text and puts the pen at the start of the next; after the fourth line it asks for a
 * button before the text goes on.
 */
void FieldDialogNewLine(void)
{
    unsigned next_line = (dialog_cell / DIALOG_CELLS_IN_LINE + 1u) % dialog_lines();

    end_line((u8)(next_line * DIALOG_CELLS_IN_LINE));
    if (next_line == 0) {
        ask_for_button();
    }
}

/*
 * @routine C0:8554 FieldDialogNewPage
 * WHAT IT DOES: Ends the page of text: the next letter goes to the window's top left, after a button.
 */
void FieldDialogNewPage(void)
{
    end_line(0);
    ask_for_button();
}

static bool is_blank(u16 letter)
{
    for (unsigned row = 0; row < DIALOG_LETTER_ROWS; row++) {
        for (unsigned column = 0; column < DIALOG_LETTER_COLUMNS; column++) {
            if (dialog_font[letter].dots[row][column] != 0) {
                return false;
            }
        }
    }
    return true;
}

/*
 * @routine C0:84D0 FieldDialogDrawLetter
 * WHAT IT DOES: Draws a letter at the pen and moves the pen on by the letter's width; if the letter does not fit,
 * starts a new line instead. Says whether the letter is done with.
 * HOW: A letter that did not fit is to be drawn again once the text goes on, which may be after a button. Only a blank
 * is left out at the end of a line.
 */
bool FieldDialogDrawLetter(u16 letter)
{
    u8 width = letter_widths[letter];

    if (dialog_pen + width >= DIALOG_RIGHT_EDGE) {
        FieldDialogNewLine();
        return is_blank(letter);
    }
    FieldDialogJoinLetter(letter);
    FieldDialogMakeTiles();
    if (dialog_pen % CELL_DOTS + width >= CELL_DOTS) {
        FieldDialogShiftStrip();
        dialog_cell++;
    }
    dialog_pen += width;
    return true;
}
