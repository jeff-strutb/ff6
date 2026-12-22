/* The graphics of the text window's frame and background on the map. */
#include "ff6.h"

/*
 * @routine C0:2DE6 FieldLoadWindowGraphics
 * WHAT IT DOES: Loads the graphics of the window style the player has chosen to $2E00 of video memory.
 * HOW: 28 characters of 32 bytes, word by word. The top bit plane of each is
 * filled with ones, so that the window uses only the upper eight colours of
 * its palette. The original writes the 16 words of a character out one by one.
 * WAITS: no; the screen is off while a map is loaded.
 * Entry: a's high byte, 0 from the caller, would be added to the style's table offset. Exit: 0.
 */
u16 FieldLoadWindowGraphics(u16 a)
{
    enum { CHARACTERS = 0x1C, LINES = 8, PLANE_3 = 0xFF00 };

    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x2E00);
    u8 style = rd8(window_design);
    u16 from = rd16(window_graphics_offsets + W(HI(a), (u8)(style * 2)));

    for (int character = 0; character < CHARACTERS; character++) {
        for (int line = 0; line < LINES; line++) {
            wr16(VMDATAL, rd16(window_graphics + from + line * 2));
        }
        for (int line = 0; line < LINES; line++) {
            wr16(VMDATAL, rd16(window_graphics + 16 + from + line * 2) | PLANE_3);
        }
        from = (u16)(from + 0x20);
    }
    return 0;
}
