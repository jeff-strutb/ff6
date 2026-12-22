/* Two effects that change from line to line: the status screen's scrolling and the window that hides
   what runs over a list's edge. */
#include "ff6.h"

enum { THIS_BANK = 0xC3 };

/*
 * @routine C3:620B MenuStatusLineEffect
 * WHAT IT DOES: Sets up the scrolling of layer 3 on the status screen, by which lines of text stand
 * closer or further apart than the tiles allow.
 * HOW: Channel 5 gives the layer's scroll down from a list in ROM; bit 5 of $43 asks for it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStatusLineEffect(void)
{
    enum { TWICE_ONE_REGISTER = 0x02, LAYER_3_DOWN = 0x12, CHANNEL_5 = 0x20 };

    wr8(DMAP5, TWICE_ONE_REGISTER);
    wr8(BBAD5, LAYER_3_DOWN);
    wr16(A1T5L, VER(0x622A, 0x6873));
    wr8(A1B5, THIS_BANK);
    wr8(DASB5, THIS_BANK);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:69DC MenuWindowMaskStart
 * WHAT IT DOES: Sets up the picture chip's window that masks the screen, line by line.
 * HOW: Channel 2 gives the first window's left and right edges from a list in ROM: 8 to 247 on most
 * lines, nearly the whole width on the first and last ones. Bit 2 of $43 asks for it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowMaskStart(void)
{
    enum { TWO_REGISTERS = 0x01, WINDOW_EDGES = 0x26, CHANNEL_2 = 0x04 };

    wr8(DMAP2, TWO_REGISTERS);
    wr8(BBAD2, WINDOW_EDGES);
    wr16(A1T2L, VER(0x69FB, 0x718F));
    wr8(A1B2, THIS_BANK);
    wr8(DASB2, THIS_BANK);
    set8(menu_table_channels, CHANNEL_2);
}

/*
 * @routine C3:6A08 MenuWindowMaskStop
 * WHAT IT DOES: Ends the masking line by line and opens the window to the whole width.
 * HOW: Bit 2 of $43 off, edges 0 and 255.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowMaskStop(void)
{
    enum { CHANNEL_2 = 0x04 };

    clear8(menu_table_channels, CHANNEL_2);
    wr8(WH0, 0);
    wr8(WH1, 0xFF);
}
