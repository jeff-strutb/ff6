/* Colours of the world map's scenes: dimming the ground's, and the shade that lies over the picture. */
#include "world/world_ground.h"

enum { DIMMED_COLOURS = 128, PART = 31 };   /* a part of a colour is 0 to 31 */

typedef struct SplitColour { u8 red, green, blue; } SplitColour;
static SplitColour split[DIMMED_COLOURS];   /* $7E:BE62, $7E:BEE2, $7E:BF62: as they were at full strength */

/*
 * @routine EE:15C7 WorldPaletteSplit
 * WHAT IT DOES: Keeps the ground's 128 colours, taken apart into red, green and blue, so that they can be dimmed.
 */
void WorldPaletteSplit(void)
{
    for (unsigned i = 0; i < DIMMED_COLOURS; i++) {
        u16 colour = picture.colours[i];

        split[i] = (SplitColour){ colour & PART, colour >> 5 & PART, colour >> 10 & PART };
    }
}

/*
 * @routine EE:1608 WorldPaletteDim
 * WHAT IT DOES: Shows the ground's colours as WorldPaletteSplit kept them, at a strength of so many 256ths.
 * HOW: Each part of a colour is multiplied by the strength and loses its fraction. So even the greatest strength, 255,
 * takes one off every part that is not 0.
 */
void WorldPaletteDim(u8 strength)
{
    for (unsigned i = 0; i < DIMMED_COLOURS; i++) {
        u16 red = (u16)(split[i].red * strength / 256);
        u16 green = (u16)(split[i].green * strength / 256);
        u16 blue = (u16)(split[i].blue * strength / 256);

        picture.colours[i] = (u16)(red | green << 5 | blue << 10);
    }
}

/*
 * @routine EE:1930 WorldShadeTableBuild
 * WHAT IT DOES: Has a blue shade added to the picture that is strongest on the first line and fades downwards to
 * nothing.
 * HOW: Blue starts at 18 and loses an eighth a line, red and green start at 9 and lose a sixteenth, so that 144 lines
 * are coloured. It is drawn smooth from step to step.
 */
void WorldShadeTableBuild(void)
{
    enum { SHADED_LINES = 144, BLUE_FIRST = 18, RED_AND_GREEN_FIRST = 9 };
    s32 *shade = picture_lines(NSHVC_LINE_FIXED);

    for (s32 line = 0; line < SCREEN_LINES; line++) {
        if (line < SHADED_LINES) {
            s32 blue = (BLUE_FIRST * 8 - line) / 8;
            s32 red_and_green = (RED_AND_GREEN_FIRST * 16 - line) / 16;

            shade[line] = red_and_green | red_and_green << 5 | blue << 10;
        } else {
            shade[line] = 0;
        }
    }
    picture_shade_smooth(0, SCREEN_LINES);
}
