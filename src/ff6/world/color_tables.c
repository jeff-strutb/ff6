/* Colors of the world map scenes: dimming the palette, and the table that shades the picture downwards. */
#include "ff6.h"

/*
 * @routine EE:15C7 WorldPaletteSplit
 * WHAT IT DOES: Takes the first 128 colors of the palette in work RAM apart into red, green and
 * blue, so that they can be dimmed.
 * HOW: Three tables of one byte a color: red at $7E:BE62, green at $7E:BEE2, blue at $7E:BF62.
 * WAITS: no.
 * Entry: the palette at $7E:E000. Exit: the last color's blue.
 */
u8 WorldPaletteSplit(void)
{
    enum { COLORS = 128 };
    u16 i;
    u8 blue = 0;

    for (i = 0; i != COLORS; i++) {
        u32 color = world_colours + i * 2u;

        wr8(world_palette_red + i, rd8(color) & 0x1F);
        wr8(world_palette_green + i, (u8)(rd16(color) >> 5 & 0x1F));
        blue = rd8(world_colours + 1 + i * 2u) >> 2 & 0x1F;
        wr8(world_palette_blue + i, blue);
    }
    return blue;
}

/*
 * @routine EE:1608 WorldPaletteDim
 * WHAT IT DOES: Puts the first 128 colors of the palette in work RAM back together at a given
 * brightness.
 * HOW: Each of red, green and blue from the three tables is multiplied by the brightness in 256ths,
 * by the hardware multiplier. Green is taken from the product's high byte in its place, three bits
 * lower, and red and blue are gathered at $5A and $5B.
 * WAITS: no.
 * Entry: $58, brightness, 0 to 255; the tables of the split palette. Exit: nothing.
 */
void WorldPaletteDim(void)
{
    enum { COLORS = 128 };
    u8 i;

    for (i = 0; i != COLORS; i++) {
        u16 green;

        wr8(WRMPYA, rd8(world_scratch_1));
        wr8(WRMPYB, rd8(world_palette_red + i));
        wr8(world_scratch_2, rd8(RDMPYH));
        wr8(WRMPYB, rd8(world_palette_blue + i));
        wr8(world_scratch_2 + 1, (u8)(rd8(RDMPYH) << 2));
        wr8(WRMPYB, rd8(world_palette_green + i));
        green = (u16)((rd16(RDMPYL) & 0x1F00) >> 3);
        wr16(world_colours + i * 2u, green | rd16(world_scratch_2));
    }
}

/*
 * @routine EE:1930 WorldShadeTableBuild
 * WHAT IT DOES: Builds the table of fixed colors, one word to a screen line, that shades the
 * picture from strong at the top to nothing.
 * HOW: The first byte of a word is blue, the second red and green together, each with the bits
 * that tell the fixed color register which it is. Blue starts at 18 and loses an eighth a line,
 * red and green start at 9 and lose a sixteenth, so 144 lines are colored; the rest of the 512
 * bytes is 0, which changes nothing.
 * WAITS: no.
 * Entry: nothing. Exit: the table at $7E:6007.
 */
void WorldShadeTableBuild(void)
{
    enum { TABLE_BYTES = 0x200, SET_BLUE = 0x80, SET_RED_AND_GREEN = 0x60 };
    u16 i = 0;
    u16 red_and_green;

    wr16(world_scratch_1, 0x1200);
    wr16(world_scratch_2, 0x0900);
    do {
        wr8(world_shade_colors + i, rd8(world_scratch_1 + 1) | SET_BLUE);
        wr8(world_shade_colors + 1 + i, rd8(world_scratch_2 + 1) | SET_RED_AND_GREEN);
        i += 2;
        wr16(world_scratch_1, (u16)(rd16(world_scratch_1) - 0x0020));
        red_and_green = (u16)(rd16(world_scratch_2) - 0x0010);
        wr16(world_scratch_2, red_and_green);
    } while (red_and_green != 0);

    for (; i != TABLE_BYTES; i += 2) {
        wr16(world_shade_colors + i, 0);
    }
}
