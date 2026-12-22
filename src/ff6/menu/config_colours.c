/* The colour bars of the settings: taking a colour apart, changing it, putting it to use. */
#include "ff6.h"

enum { COLOUR_EDITED = 0x38, WINDOW_DESIGN = 0x0F, WINDOW_COLOUR_BYTES = 14, MOST = 0x1F };

/* Left or right for one part of the colour; it stops at 0 and at 31. */
static void step_part(u32 part)
{
    enum { RIGHT = 0x01 };

    if (rd8(menu_buttons_repeating + 1) & RIGHT) {
        if (rd8(part) != MOST) {
            (void)inc8(part);
        }
    } else if (rd8(part) != 0) {
        (void)dec8(part);
    }
}

/* Has the machine multiply the window design by the bytes of its colours. */
static void find_design_colours(void)
{
    wr8(WRMPYA, rd8(config_display) & WINDOW_DESIGN);
    wr8(WRMPYB, WINDOW_COLOUR_BYTES);
}

/*
 * @routine C3:3F3C MenuConfigChangeRed
 * WHAT IT DOES: Changes the red part of the colour under the bars.
 * HOW: Takes the colour apart, changes the part at $E2 by one, puts the colour together again
 * and sets it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeRed(void)
{
    MenuColourTakeApart();
    step_part(menu_scratch_byte_3);
    MenuColourPutTogether();
    MenuConfigSetColour();
}

/*
 * @routine C3:3F5B MenuConfigChangeGreen
 * WHAT IT DOES: Changes the green part of the colour under the bars.
 * HOW: The same with the part at $E1.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeGreen(void)
{
    MenuColourTakeApart();
    step_part(menu_scratch_byte_2);
    MenuColourPutTogether();
    MenuConfigSetColour();
}

/*
 * @routine C3:3F7A MenuConfigChangeBlue
 * WHAT IT DOES: Changes the blue part of the colour under the bars.
 * HOW: The same with the part at $E0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigChangeBlue(void)
{
    MenuColourTakeApart();
    step_part(menu_scratch_byte_1);
    MenuColourPutTogether();
    MenuConfigSetColour();
}

/*
 * @routine C3:3F99 MenuLetterColourSet
 * WHAT IT DOES: Gives the menu's letters the colour the player has chosen.
 * HOW: The word at $1D55 goes to three places in the copy of colour memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLetterColourSet(void)
{
    u16 colour = rd16(text_colour_chosen);

    wr16(menu_colours + 6, colour);
    wr16(menu_colours + 42, colour);
    wr16(menu_colours + 46, colour);
}

/*
 * @routine C3:3FAD MenuWindowColoursRefresh
 * WHAT IT DOES: Copies a window design's seven colours into palette 7 of the colour copy.
 * HOW: 14 bytes by words from $1D57.
 * WAITS: no.
 * Entry: Y the design's offset in the table of colours. Exit: nothing.
 */
void MenuWindowColoursRefresh(u16 from)
{
    u16 to = rd16(zero_word);

    do {
        wr16(menu_colours + 226 + to, rd16(window_colours_own + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    } while (to != WINDOW_COLOUR_BYTES);
}

/*
 * @routine C3:3FC4 MenuConfigSetColour
 * WHAT IT DOES: Puts the changed colour among the player's settings and on the screen.
 * HOW: With a window colour chosen, 1 to 7 in bits 3 to 5 of $1D54, it goes to that place of
 * the design's row at $1D57 and the row is copied to the palettes; else it is the letters' colour.
 * WAITS: no.
 * Entry: the colour at $9A. Exit: nothing.
 */
void MenuConfigSetColour(void)
{
    u8 edited;

    find_design_colours();
    edited = rd8(config_other) & COLOUR_EDITED;
    if (edited != 0) {
        u8 at = (u8)((edited >> 2) + rd8(RDMPYL));

        wr8(text_colour_chosen + at, rd8(config_colour_mixed));
        wr8(text_colour_chosen + 1 + at, rd8(config_colour_mixed + 1));
        MenuWindowColoursRefresh(rd16(RDMPYL));
    } else {
        wr16(text_colour_chosen, rd16(config_colour_mixed));
        MenuLetterColourSet();
    }
    MenuConfigShowColour();
}

/*
 * @routine C3:41C3 MenuConfigShowColour
 * WHAT IT DOES: Draws the three bars for the colour that is chosen for change.
 * HOW: Finds the colour, the letters' at $1D55 or one of the window design's, and keeps it at
 * $9A. It is taken apart again before each bar, since the number writer uses $E0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuConfigShowColour(void)
{
    u8 edited;
    u16 colour;

    MenuConfigColourBarFrames();
    find_design_colours();
    edited = rd8(config_other) & COLOUR_EDITED;
    if (edited != 0) {
        u8 at = (u8)((edited >> 2) + rd8(RDMPYL));

        colour = rd16(text_colour_chosen + at);
    } else {
        colour = rd16(text_colour_chosen);
    }
    wr16(config_colour_mixed, colour);
    MenuColourTakeApart();
    MenuConfigBarBlue();
    MenuColourTakeApart();
    MenuConfigBarGreen();
    MenuColourTakeApart();
    MenuConfigBarRed();
}

/*
 * @routine C3:41FE MenuColourTakeApart
 * WHAT IT DOES: Takes a colour apart: red to $E2, green to $E1, blue to $E0, each 0 to 31.
 * HOW: Works on a copy at $E7.
 * WAITS: no.
 * Entry: the colour at $9A. Exit: nothing.
 */
void MenuColourTakeApart(void)
{
    wr16(menu_scratch_address_1, rd16(config_colour_mixed));
    wr8(menu_scratch_byte_3, rd8(menu_scratch_address_1) & 0x1F);
    wr8(menu_scratch_byte_1, (rd8(menu_scratch_address_1 + 1) & 0x7C) >> 2);
    wr8(menu_scratch_byte_2, (u8)((rd16(menu_scratch_address_1) & 0x03E0) >> 5));
}

/*
 * @routine C3:4221 MenuColourPutTogether
 * WHAT IT DOES: Makes a colour of its parts.
 * HOW: Blue and red are put into the word at $E7, green is moved up five bits and joined to it.
 * WAITS: no.
 * Entry: red at $E2, green at $E1, blue at $E0. Exit: the colour at $9A.
 */
void MenuColourPutTogether(void)
{
    u16 green;

    wr8(menu_scratch_address_1 + 1, (u8)(rd8(menu_scratch_byte_1) << 2));
    wr8(menu_scratch_address_1, rd8(menu_scratch_byte_3));
    green = (u16)(rd8(menu_scratch_byte_2) << 5);
    wr16(config_colour_mixed, green | rd16(menu_scratch_address_1));
}

/*
 * @routine C3:423D MenuConfigBarRed
 * WHAT IT DOES: Draws the bar and number of the red part.
 * HOW: The bar's place in the tile map becomes the place word of a text; the rest is common.
 * WAITS: no.
 * Entry: the part at $E2. Exit: nothing.
 */
void MenuConfigBarRed(void)
{
    enum { BAR = 0x452F, NUMBER = 0x4529 };

    wr16(menu_built_text, BAR);
    MenuConfigBar(rd8(menu_scratch_byte_3), NUMBER);
}

/*
 * @routine C3:4250 MenuConfigBarGreen
 * WHAT IT DOES: Draws the bar and number of the green part.
 * HOW: The same, two lines further down.
 * WAITS: no.
 * Entry: the part at $E1. Exit: nothing.
 */
void MenuConfigBarGreen(void)
{
    enum { BAR = 0x45AF, NUMBER = 0x45A9 };

    wr16(menu_built_text, BAR);
    MenuConfigBar(rd8(menu_scratch_byte_2), NUMBER);
}

/*
 * @routine C3:4263 MenuConfigBarBlue
 * WHAT IT DOES: Draws the bar and number of the blue part.
 * HOW: The same, four lines further down.
 * WAITS: no.
 * Entry: the part at $E0. Exit: nothing.
 */
void MenuConfigBarBlue(void)
{
    enum { BAR = 0x462F, NUMBER = 0x4629 };

    wr16(menu_built_text, BAR);
    MenuConfigBar(rd8(menu_scratch_byte_1), NUMBER);
}

/*
 * @routine C3:4276 MenuConfigBar
 * WHAT IT DOES: Draws one colour bar and its number.
 * HOW: The number is written first. Then the bar is built as a text at $7E:9E8B through the
 * work RAM port: a full tile for every four, one tile of a table for what is left over, and
 * the end; it is written over the empty frame in the bars' palette.
 * WAITS: no.
 * Entry: A the value, 0 to 31; X the number's place in the tile map; the bar's
 * place at $7E:9E89. Exit: nothing.
 */
void MenuConfigBar(u8 value, u16 number_at)
{
    enum { WHITE = 0x20, BARS = 0x30, FULL_TILE = VER(0xF8, 0x18) };
    u8 zero;
    u16 full;

    (void)MenuNumberByte(value);
    wr8(menu_text_attribute, WHITE);
    (void)MenuDigitsLastTwoOfThree(number_at);
    wr16(WMADDL, PTR(menu_built_text + 2));
    zero = rd8(zero_word);
    for (full = W(zero, value >> 2); full != 0; full--) {
        wr8(WMDATA, FULL_TILE);
    }
    wr8(WMDATA, rd8(config_bar_ends + W(zero, value & 3)));
    wr8(WMDATA, 0);
    wr8(menu_text_attribute, BARS);
    wr16(menu_scratch_address_1, PTR(menu_built_text));
    wr8(menu_scratch_bank_1, 0x7E);
    (void)MenuText();
}
