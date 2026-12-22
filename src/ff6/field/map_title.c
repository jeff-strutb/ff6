/* The window with the map's name, shown on entering a map. */
#include "ff6.h"

enum { SHOWN_FRAMES = 0x64, SCREEN_WIDTH = 0xE0, CONTROL_CODES = 0x20 };

#if JP
/* The letters of the title times twelve dots, left in the multiplier. A code under $20 is
   the first byte of a letter of two. */
static void measure_title(void)
{
    u16 at = rd16(zero_word);
    u16 letters = at;
    u8 code;

    while ((code = rd8(rd24(dialog_script) + at)) != 0) {
        if (code < CONTROL_CODES) {
            at++;
        }
        letters++;
        at++;
    }
    wr8(WRMPYA, LO(letters));
    wr8(WRMPYB, 12);
}
#else
/* Adds up the widths of the title's letters at $C0. */
static void measure_title(void)
{
    u16 at;
    u8 code;

    wr8(dialog_word_width, 0);
    at = rd16(zero_word);
    while ((code = rd8(rd24(dialog_script) + at)) != 0) {
        u8 width = rd8(letter_widths + code);

        wr8(dialog_word_width, (u8)(width + rd8(dialog_word_width)));
        at++;
    }
}
#endif

/*
 * @routine C0:7FE5 MapShowTitle
 * WHAT IT DOES: On entering a map, draws its name in the middle of a window that stays 100 frames.
 * HOW: Nothing if bit 6 of $1EB9 forbids it or no name is wanted ($0745). The map's title
 * number at $0520 picks an offset from E6:8400, and the text place goes to $C9. The space
 * left beside the text, halved, is where it starts ($BF); the number of whole letter
 * cells in that, times $20, is its place in video memory ($C1). Then the text routine is
 * run letter after letter, each sent to video memory at once, until it reports the end
 * in the top bit of $0568.
 * The US version adds up each letter's width; the Japanese one counts letters of 12 dots.
 * WAITS: no.
 * Entry: A, whose high byte is part of the title table's index (0 in the game). Exit: A.
 */
u16 MapShowTitle(u16 a)
{
    u8 value, title;
    u16 state;

    wr8(map_name_clock, 0);
    value = rd8(event_flags + 57) & 0x40;
    if (value != 0 || rd8(map_name_wanted) == 0) {
        wr8(map_name_wanted, 0);
        return W(HI(a), value);
    }

    wr8(map_name_clock, SHOWN_FRAMES);
    wr8(dialog_script + 2, VER(0xCE, 0xE6));
    title = (u8)(rd8(map_properties) << 1);
    wr16(dialog_script, (u16)(rd16(object_colour_sets + 1024 + W(HI(a), title)) + VER(0xF100, 0x84C0)));
    measure_title();
    value = (u8)(SCREEN_WIDTH - rd8(VER(dialog_word_width, RDMPYL))) >> 1;
    wr8(dialog_pen, value);
    wr16(WRDIVL, value);
    wr8(WRDIVB, 0x10);
    wr8(WRMPYA, rd8(RDDIVL));
    wr8(WRMPYB, 0x20);
    wr16(dialog_cell, rd16(RDMPYL));

    state = 0x20;
    do {
#if JP
        (void)FieldDialogStep(state);
#else
        FieldDialogWrapAndStep(state);
#endif
        state = FieldDialogSendLetter();
        state = W(HI(state), rd8(dialog_state));
    } while (!(state & 0x80));
    wr8(dialog_key_wait, 0);
    wr8(dialog_clear_step, 0);
    return MapNameOpenWindow();
}
