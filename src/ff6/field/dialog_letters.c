/* Drawing the dialogue's letters: each is shifted to the pen's place, given a
   shadow, and joined into a strip of cells that goes to video memory. */
#include "ff6.h"

/*
 * The letter being drawn, three cells of 16 rows: the bits at $7E:9003 with
 * their overflow to the right at $9023, and the shadow at $9043 and $9063.
 * The strip it is joined into has two cells of 16 pixels: bits at $9103 and
 * $9123, shadow at $9143 and $9163. A row is a word, its high byte on the left.
 */
enum { LETTER_ROWS = 11, ROW_END = LETTER_ROWS * 2, CELL_BYTES = 0x20, LINE_START = 4 };

/* The drawing that ends a line: a last blank letter pushes the strip out. */
static void draw_closing_blank(void)
{
    wr8(dialog_letter, 0xFF);
    wr8(dialog_letter + 1, 0);
    FieldDialogShiftLetter();
    FieldDialogJoinLetter();
    (void)FieldDialogMakeTiles();
    wr8(dialog_pen, LINE_START);
}

/* The page is full: the clearing of the window is set up, and then a button is awaited. */
static void ask_for_button(void)
{
    wr8(dialog_clear_step, 9);
    wr8(dialog_key_wait, 2);
}

/*
 * @routine C0:84D0 FieldDialogDrawLetter
 * WHAT IT DOES: Draws the letter $CD at the pen and moves the pen on by the
 * letter's width; if the letter does not fit, starts a new line instead.
 * HOW: The widths are at C4:8FC0, the pen is $BF, the right edge $C8. The
 * letter is shifted into place, joined into the strip and made ready for video
 * memory at $C3, with $C5 to say so. When the pen passes a multiple of 16 the
 * strip moves one cell along and the place in video memory $C1 by $20. A letter
 * that does not fit is dropped and not carried to the next line.
 * WAITS: no.
 * Entry: nothing. Exit: the new pen place, or what the new line hands back.
 */
u16 FieldDialogDrawLetter(void)
{
    u8 width = rd8(letter_widths + rd16(dialog_letter));
    u8 pen = (u8)(width + rd8(dialog_pen));
    u16 letter;

    if (pen >= rd8(dialog_right_edge)) {
        return FieldDialogNewLine();
    }
    FieldDialogShiftLetter();
    FieldDialogJoinLetter();
    (void)FieldDialogMakeTiles();
    wr16(dialog_send_cell, rd16(dialog_cell));
    inc8(dialog_send_ready);

    letter = rd16(dialog_letter);
    pen = rd8(dialog_pen) & 0x0F;
    pen = (u8)(pen + rd8(letter_widths + letter));
    if (pen & 0xF0) {
        FieldDialogShiftStrip();
        wr16(dialog_cell, (u16)(rd16(dialog_cell) + 0x20));
    }

    letter = rd16(dialog_letter);
    pen = rd8(dialog_pen);
    pen = (u8)(pen + rd8(letter_widths + letter));
    wr8(dialog_pen, pen);
    return pen;
}

/*
 * @routine C0:851A FieldDialogNewLine
 * WHAT IT DOES: Ends the line of text and puts the pen at the start of the
 * next; after the fourth line it asks for a button before the text goes on.
 * HOW: Draws a last blank, then sets the pen to 4 and the place in video memory
 * $C1 to the next multiple of $200 within $800. Back at 0 the window is full:
 * $CC and $D3 set up the button wait and the clearing.
 * WAITS: no.
 * Entry: nothing. Exit: 2 if the window is full, else $7E; both are leftovers.
 */
u16 FieldDialogNewLine(void)
{
    u16 cell;

    draw_closing_blank();
    cell = rd16(dialog_cell);
    wr16(dialog_send_cell, cell);
    wr16(dialog_cell, (u16)(((cell & 0x0600) + 0x0200) & 0x07FF));
    inc8(dialog_send_ready);
    FieldDialogClearStrip();
    if (rd16(dialog_cell) != 0) {
        return 0x7E;
    }
    ask_for_button();
    return 2;
}

/*
 * @routine C0:8554 FieldDialogNewPage
 * WHAT IT DOES: Ends the page of text: the next letter goes to the window's
 * top left, after a button.
 * HOW: Draws a last blank, puts the pen to 4 and the place in video memory to
 * 0, empties the strip and sets up the button wait and the clearing.
 * WAITS: no.
 * Entry: nothing. Exit: 2, a leftover.
 */
u16 FieldDialogNewPage(void)
{
    draw_closing_blank();
    wr16(dialog_send_cell, rd16(dialog_cell));
    inc8(dialog_send_ready);
    wr16(dialog_cell, rd16(zero_word));
    FieldDialogClearStrip();
    ask_for_button();
    return 2;
}

/*
 * @routine C0:88A9 FieldDialogClearStrip
 * WHAT IT DOES: Empties the two cells of the strip and their shadow.
 * HOW: 128 zeros through the work RAM port from $7E:9103.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogClearStrip(void)
{
    wr8(WMADDH, 0x7E);
    wr16(WMADDL, PTR(letter_strip));
    for (int i = 0; i < 0x80; i++) {
        wr8(WMDATA, 0);
    }
}

static void join(u32 strip, u32 letter)
{
    u8 bits = rd8(strip);
    wr8(strip, bits | rd8(letter));
}

/*
 * @routine C0:88D3 FieldDialogJoinLetter
 * WHAT IT DOES: Joins the shifted letter and its shadow into the strip.
 * HOW: With the pen in the left half of a cell (bit 3 of $BF clear) bytes go
 * straight over; in the right half everything lies 8 pixels further right, so
 * a row's left byte joins the strip's right one, and its right byte the left
 * one of the next cell. The letter's third part (right half of its overflow)
 * is always empty and left out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogJoinLetter(void)
{
    u16 row;

    if (!(rd8(dialog_pen) & 0x08)) {
        row = rd16(zero_word);
        do {
            join(letter_strip + 1 + row, letter_shifted + 1 + row);
            join(letter_strip + row, letter_shifted + row);
            join(letter_strip + 33 + row, letter_shifted + 33 + row);
            join(letter_strip + 65 + row, letter_shifted + 65 + row);
            join(letter_strip + 64 + row, letter_shifted + 64 + row);
            join(letter_strip + 97 + row, letter_shifted + 97 + row);
            row = (u16)(row + 2);
        } while (row != CELL_BYTES);
        return;
    }
    row = rd16(zero_word);
    do {
        join(letter_strip + row, letter_shifted + 1 + row);
        join(letter_strip + 33 + row, letter_shifted + row);
        join(letter_strip + 32 + row, letter_shifted + 33 + row);
        join(letter_strip + 64 + row, letter_shifted + 65 + row);
        join(letter_strip + 97 + row, letter_shifted + 64 + row);
        join(letter_strip + 96 + row, letter_shifted + 97 + row);
        row = (u16)(row + 2);
    } while (row != CELL_BYTES);
}

/*
 * @routine C0:8967 FieldDialogShiftStrip
 * WHAT IT DOES: Moves the strip one cell on: the right cell becomes the left
 * one and the right one is emptied, bits and shadow alike.
 * HOW: Byte by byte over the 32 bytes of a cell.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogShiftStrip(void)
{
    u16 i = rd16(zero_word);

    do {
        wr8(letter_strip + i, rd8(letter_strip + 32 + i));
        wr8(letter_strip + 64 + i, rd8(letter_strip + 96 + i));
        wr8(letter_strip + 32 + i, 0);
        wr8(letter_strip + 96 + i, 0);
        i++;
    } while (i != CELL_BYTES);
}

/* A row of the letter, and its shadow one pixel to the right and one row down. */
static void put_row(u16 row, u16 bits)
{
    wr16(letter_shifted + row, bits);
    wr16(letter_shifted + 66 + row, bits >> 1);
}

static void clear_overflow(u16 part)
{
    wr16(WMADDL, part);
    for (int i = 0; i < 24; i++) {
        wr8(WMDATA, 0);
    }
}

/*
 * @routine C0:898A FieldDialogShiftLetter
 * WHAT IT DOES: Takes the letter $CD from the font and shifts it to the pen's
 * place inside its half cell, with a shadow one pixel right and one row down.
 * HOW: The font (C4:8E00, Japanese C4:9200) has 11 words to a letter, drawn
 * four pixels in from the left. So with the pen's low three bits below 4 the
 * rows go left by 4 less that, at 4 they stay, and above it they go right by
 * the rest, the bits that fall out being caught in the overflow part, which is
 * cleared first. $1E and $20 are scratch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogShiftLetter(void)
{
    u16 letter, glyph, row;
    u8 pen;

    wr8(WMADDH, 0x7E);
    clear_overflow(PTR(letter_shifted + 32));
    clear_overflow(PTR(letter_shifted + 96));

    letter = rd16(dialog_letter);
    wr16(field_scratch_3, (u16)(letter * 2));
    wr16(field_scratch_4, (u16)(letter * 4));
    glyph = (u16)(letter * 16);
    glyph = (u16)(glyph + rd16(field_scratch_3));
    glyph = (u16)(glyph + rd16(field_scratch_4));

    pen = rd8(dialog_pen) & 0x07;
    if (pen == 4) {
        row = rd16(zero_word);
        do {
            put_row(row, rd16(dialog_font + glyph));
            glyph = (u16)(glyph + 2);
            row = (u16)(row + 2);
        } while (row != ROW_END);
    } else if (pen < 4) {
        /* $0002 holds all ones, so this is 4 less the pen */
        wr8(field_scratch_3, (u8)((pen ^ rd8(all_ones_word)) + 5));
        wr8(field_scratch_3 + 1, 0);
        for (row = 0; row < ROW_END; row += 2) {
            u16 shift = rd16(field_scratch_3);
            u16 bits = rd16(dialog_font + row + glyph);
            do {
                bits = (u16)(bits << 1);
            } while (--shift != 0);
            put_row(row, bits);
        }
    } else {
        wr8(field_scratch_3, (u8)(pen - 4));
        wr8(field_scratch_3 + 1, 0);
        for (row = 0; row < ROW_END; row += 2) {
            u16 shift = rd16(field_scratch_3);
            u16 bits = rd16(dialog_font + row + glyph);
            u16 over;
            do {
                u16 out = (u16)(bits << 15);
                bits >>= 1;
                wr16(letter_shifted + 32 + row, (u16)(rd16(letter_shifted + 32 + row) >> 1 | out));
            } while (--shift != 0);
            put_row(row, bits);
            /* the bit the shadow's shift dropped leads its overflow */
            over = rd16(letter_shifted + 32 + row);
            wr16(letter_shifted + 98 + row, (u16)(over >> 1 | bits << 15));
        }
    }
}
