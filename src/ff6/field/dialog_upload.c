/* Sending the dialogue window's text to video memory, where it lies from $3800
   on, and the cursor of a choice. */
#include "ff6.h"

enum { TEXT_VRAM = 0x3800, COLUMN_ROWS = 12 };

/* The last five writes that every transfer on channel 0 makes. */
static void start_transfer(u32 from, u16 count)
{
    wr16(A1T0L, PTR(from));
    wr8(A1B0, BANK(from));
    wr8(DASB0, BANK(from));
    wr16(DAS0L, count);
    wr8(MDMAEN, 1);
}

/* Words to video memory: from one byte that does not move, or from work RAM. */
static void fill_vram_by_word(void)
{
    wr8(DMAP0, 0x09);
    wr8(BBAD0, 0x18);
}

static void copy_vram_by_word(void)
{
    wr8(DMAP0, 0x41);
    wr8(BBAD0, 0x18);
}

/*
 * @routine C0:857E FieldDialogClearVram
 * WHAT IT DOES: Empties the text's whole area in video memory.
 * HOW: Channel 0 fills 4 KB from word $3800 on with the zero byte at $00:0000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogClearVram(void)
{
    wr8(MDMAEN, 0);
    wr16(VMADDL, TEXT_VRAM);
    wr8(VMAIN, 0x80);
    fill_vram_by_word();
    start_transfer(0x000000, 0x1000);
}

/*
 * @routine C0:85B0 FieldDialogClearPart
 * WHAT IT DOES: In the vertical blank, empties one of the eight parts of the
 * dialogue window's text while a page is being cleared.
 * HOW: $CC counts down from 9 elsewhere, a frame for each part. At 0 and at 9
 * nothing is done; 8 to 1 pick a place in video memory from C0:85F3, the
 * window's top first, and $1C0 bytes are filled with the zero at $00:0000.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the table index. Exit: nothing.
 */
void FieldDialogClearPart(u16 a)
{
    u8 step = rd8(dialog_clear_step);

    if (step == 0 || step == 9) {
        return;
    }
    wr16(VMADDL, rd16(dialog_clear_places + W(HI(a), (step - 1) << 1)));
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    fill_vram_by_word();
    start_transfer(0x000000, 0x01C0);
}

/*
 * @routine C0:8603 FieldDialogSendIfReady
 * WHAT IT DOES: In the vertical blank, sends the last drawn letter to video
 * memory if there is one.
 * HOW: $C5 says there is one and is cleared.
 * WAITS: no.
 * Entry: A's high byte is only handed back. Exit: 0 with A's high byte as it
 * was if nothing was to do, else 1.
 */
u16 FieldDialogSendIfReady(u16 a)
{
    if (rd8(dialog_send_ready) == 0) {
        FieldDialogSendNothing();
        return W(HI(a), 0);
    }
    wr8(dialog_send_ready, 0);
    return FieldDialogSendLetter();
}

/*
 * @routine C0:8609 FieldDialogSendLetter
 * WHAT IT DOES: Sends the cell that holds the last drawn letter to video memory.
 * HOW: Channel 0 copies the four tiles at $7E:9083 to word $3800 plus $C3.
 * WAITS: no.
 * Entry: nothing. Exit: 1, a leftover.
 */
u16 FieldDialogSendLetter(void)
{
    wr8(MDMAEN, 0);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, (u16)(rd16(dialog_send_cell) + TEXT_VRAM));
    copy_vram_by_word();
    start_transfer(letter_tiles, 0x40);
    FieldDialogSendNothing();
    return 1;
}

/*
 * @routine C0:8641 FieldDialogSendNothing
 * WHAT IT DOES: Nothing: the shared return of the two routines before it.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDialogSendNothing(void)
{
}

/* Two tiles, 8 pixels wide and 16 high: 4 blank rows, then the bits of each row
   in the first plane and its shadow in the second. */
static void lay_column(u32 tiles, u32 bits, u32 shadow)
{
    for (int i = 0; i < 8; i++) {
        wr8(tiles + i, 0);
    }
    for (int row = 0; row < COLUMN_ROWS; row++) {
        wr8(tiles + 8 + row * 2, rd8(bits + row * 2));
        wr8(tiles + 9 + row * 2, rd8(shadow + row * 2));
    }
}

/*
 * @routine C0:8642 FieldDialogMakeTiles
 * WHAT IT DOES: Turns the strip's left cell and its shadow into the four tiles
 * at $7E:9083 that go to video memory.
 * HOW: The left column takes the high bytes of the strip's rows, the right one
 * the low bytes. The original writes out all 64 moves.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldDialogMakeTiles(void)
{
    lay_column(letter_tiles, letter_strip + 1, letter_strip + 65);
    lay_column(letter_tiles + 32, letter_strip, letter_strip + 64);
    return 0;
}

static void send_zeros(int count)
{
    while (count-- > 0) {
        wr8(WMDATA, 0);
    }
}

/*
 * @routine C0:879A FieldChoiceMakeCursor
 * WHAT IT DOES: Makes the tiles of the cursor that points at a line of a
 * choice, and behind them the blank ones that take it away again.
 * HOW: Through the work RAM port to $7E:9083: 8 zeros, then the 12 rows at
 * C0:8832, each followed by itself one pixel to the right as the shadow, then
 * 32 zeros from $90A3 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldChoiceMakeCursor(void)
{
    u16 row;

    wr16(WMADDL, PTR(letter_tiles));
    wr8(WMADDH, 0x7E);
    send_zeros(8);
    row = rd16(zero_word);
    do {
        u8 bits = rd8(choice_cursor_rows + row);
        wr8(WMDATA, bits);
        wr8(WMDATA, bits >> 1);
        row++;
    } while (row != COLUMN_ROWS);
    send_zeros(32);
}

/*
 * @routine C0:883E FieldChoiceMoveCursor
 * WHAT IT DOES: In the vertical blank, takes the choice's cursor from its old
 * line and puts it at the new one.
 * HOW: Only if $0582 asks for it, which is cleared. Channel 0 sends the 32 blank
 * bytes at $7E:90A3 to the old place $C3, then the cursor at $9083 to the new
 * one $0580, both counted from word $3800.
 * WAITS: no.
 * Entry: A's high byte is only handed back. Exit: 0 with A's high byte as it
 * was if nothing was to do, else 1.
 */
u16 FieldChoiceMoveCursor(u16 a)
{
    if (rd8(choice_cursor_ready) == 0) {
        return W(HI(a), 0);
    }
    wr8(choice_cursor_ready, 0);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0);
    wr16(VMADDL, (u16)(rd16(dialog_send_cell) + TEXT_VRAM));
    copy_vram_by_word();
    start_transfer(letter_tiles + 32, 0x20);
    wr8(MDMAEN, 0);
    wr16(VMADDL, (u16)(rd16(choice_cursor_cell) + TEXT_VRAM));
    start_transfer(letter_tiles, 0x20);
    return 1;
}
