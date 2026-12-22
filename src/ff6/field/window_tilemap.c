/* The dialogue window's colours, and its frame and text cells in video memory. */
#include "ff6.h"

/* The same tilemap cell again and again, from where the video address is. */
static void put_blank_cells(u16 count)
{
    enum { BLANK_TILE = 0xFF, TEXT_ATTRIBUTES = 0x21 };

    while (count != 0) {
        wr8(VMDATAL, BLANK_TILE);
        wr8(VMDATAH, TEXT_ATTRIBUTES);
        count--;
    }
}

/* The window's frame and background: nine rows of 32 cells. */
static void put_frame(u16 vram)
{
    enum { FRAME_CELLS = 9 * 32, FRAME_ATTRIBUTES = 0x3E };

    wr16(VMADDL, vram);
    for (u16 cell = rd16(zero_word); cell != FRAME_CELLS; cell++) {
        wr8(VMDATAL, rd8(window_frame_cells + cell));
        wr8(VMDATAH, FRAME_ATTRIBUTES);
    }
}

/*
 * @routine C0:35FE FieldWindowLoad
 * WHAT IT DOES: Makes the dialogue window ready when a map is entered: its
 * tiles, its colours, and the tilemaps for its frame and its text.
 * HOW: The colours are the player's own, 7 colours for each window design in
 * $1D57; the design's number times 14 finds them, and they go to both copies
 * of the palettes. The frame is drawn twice, for the window at the top of the
 * screen (from row 1) and at the bottom (from row 18). The text layer's map
 * gets the four lines of text cells at the same two places, blank between.
 * $0000 always holds a zero word, which the loops start from.
 * WAITS: no; the screen is off.
 * Entry: a, passed on to the tile loader. Exit: nothing.
 */
void FieldWindowLoad(u16 a)
{
    enum { PALETTE_BYTES = 14, TOP_FRAME = 0x4020, BOTTOM_FRAME = 0x4240, TEXT_MAP = 0x4400 };

    u8 high = HI(FieldLoadWindowGraphics(a));

    wr8(WRMPYA, rd8(window_design));
    wr8(WRMPYB, PALETTE_BYTES);
    u16 to = rd16(zero_word);
    u16 from = rd16(RDMPYL);
    do {
        u8 v = rd8(window_design_colours + from);
        wr8(dialog_window_colours + to, v);
        wr8(dialog_window_colours_shown + to, v);
        to++;
        from++;
    } while (to != PALETTE_BYTES);

    wr8(VMAIN, 0x80);
    put_frame(TOP_FRAME);
    put_frame(BOTTOM_FRAME);

    wr16(VMADDL, TEXT_MAP);
    put_blank_cells(1 * 32);
    FieldWindowTextCells(W(high, 0x21));
    put_blank_cells(9 * 32);
    FieldWindowTextCells(W(high, 0x21));
    put_blank_cells(1 * 32);
}

/*
 * @routine C0:369B FieldWindowTextCells
 * WHAT IT DOES: Writes the tilemap cells for the dialogue window's four lines
 * of text, each two cells high. The letters themselves are drawn into the
 * tiles these cells name.
 * HOW: One line's 64 cells come from a table: a value with the top bit set is
 * a blank margin cell and is used as it is, any other is a tile number within
 * the line. Every line has 64 tiles, so the line's first tile goes up by 64
 * until it wraps to 0. The high byte of A is part of that counter; it is
 * always 0, as anything else would never end.
 * WAITS: no.
 * Entry: a, only its high byte counts; the video address is set. Exit: nothing.
 */
void FieldWindowTextCells(u16 a)
{
    enum { LINE_CELLS = 64, TEXT_ATTRIBUTES = 0x21 };

    u16 first_tile = rd16(zero_word);
    do {
        for (u16 cell = rd16(zero_word); cell != LINE_CELLS; cell++) {
            u8 tile = rd8(dialog_line_cells + cell);
            if ((tile & 0x80) == 0) {
                tile = (u8)(LO(first_tile) + rd8(dialog_line_cells + cell));
            }
            wr8(VMDATAL, tile);
            wr8(VMDATAH, TEXT_ATTRIBUTES);
        }
        first_tile = W(HI(a), LO(first_tile) + LINE_CELLS);
    } while (first_tile != 0);
}
