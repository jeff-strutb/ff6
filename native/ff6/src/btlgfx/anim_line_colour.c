/* Battle animations: a colour laid over the screen that changes from line to line. */
#include "btlgfx/btlgfx_anim_screen.h"

/*
 * A line's light has a strength of 0 to 31 in some of its parts; the parts that
 * it does not have stay as the line above has them. The first line has none.
 */
u8 colour_wave_at, colour_wave_darkness;

static const LightParts BLUE_LIGHT = { .blue = true };

/* What is left of a strength when some is taken off. The darkness may be below 0, which makes the light stronger. */
static u8 strength_less(int strength, u8 darkness)
{
    enum { MOST = 31 };

    strength -= (s8)darkness;
    if (strength < 0) {
        return 0;
    }
    return strength > MOST ? MOST : (u8)strength;
}

static void light_line(unsigned line, LightParts parts, u8 strength)
{
    enum { PART = 0x1F, GREEN_AT = 5, BLUE_AT = 10 };
    int colour = line_blend[line - 1].fixed;

    if (parts.red) {
        colour = (colour & ~PART) | strength;
    }
    if (parts.green) {
        colour = (colour & ~(PART << GREEN_AT)) | strength << GREEN_AT;
    }
    if (parts.blue) {
        colour = (colour & ~(PART << BLUE_AT)) | strength << BLUE_AT;
    }
    line_blend[line].fixed = (u16)colour;
}

/*
 * @routine C1:CC90 BattleGfxAnimBlueFromEdges
 * @routine C2:BC38 BattleGfxBlueFromEdges
 * WHAT IT DOES: Script command: blue light over the picture, strongest in the middle and fading to the top and the
 * bottom.
 * HOW: The parameter is added to the darkness. Each line gets a quarter of its distance from the edge less the
 * darkness.
 */
void BattleGfxAnimBlueFromEdges(void)
{
    colour_wave_darkness += anim_script[1];
    line_blend[0].fixed = 0;
    for (unsigned line = 1; line < BATTLE_PICTURE_LINES; line++) {
        unsigned from_top = line - 1;
        unsigned from_bottom = BATTLE_PICTURE_LINES - line;
        unsigned distance = from_top < from_bottom ? from_top : from_bottom;

        light_line(line, BLUE_LIGHT, strength_less((int)(distance / 4), colour_wave_darkness));
    }
    colour_wave_at++;
    anim_script++;
}

/*
 * @routine C1:D1DB BattleGfxAnimSetDarkness
 * WHAT IT DOES: Script command: sets how much is taken from the strength of the coloured lines.
 */
void BattleGfxAnimSetDarkness(void)
{
    colour_wave_darkness = anim_script[1];
    anim_script++;
}

/*
 * @routine C1:D1E3 BattleGfxAnimBlueWaves
 * WHAT IT DOES: Script command: waves of blue light that run over the screen.
 * HOW: The parameter is added to the darkness first. The waves start one line on each frame.
 */
void BattleGfxAnimBlueWaves(void)
{
    colour_wave_darkness += anim_script[1];
    line_blend[0].fixed = 0;
    for (unsigned line = 1; line < BATTLE_PICTURE_LINES; line++) {
        u8 strength = colour_wave_strengths[(colour_wave_at + line - 1) % LIGHT_WAVE_LINES];

        light_line(line, BLUE_LIGHT, strength_less(strength, colour_wave_darkness));
    }
    colour_wave_at++;
    anim_script++;
}

/*
 * @routine C1:D253 BattleGfxAnimClearLineColours
 * WHAT IT DOES: Script command: takes the coloured light off the picture.
 */
void BattleGfxAnimClearLineColours(void)
{
    for (unsigned line = 0; line < BATTLE_PICTURE_LINES; line++) {
        line_blend[line].fixed = 0;
    }
}

/*
 * @routine C1:D2D1 BattleGfxAnimColourWaves
 * WHAT IT DOES: Draws waves of coloured light over the picture, each wave in the next colour of a row of eight.
 * HOW: The parameter is taken from the strength. Which colour is first changes with the darkness, once in 32 frames.
 */
static void BattleGfxAnimColourWaves(const LightParts *colours)
{
    enum { FRAMES_A_COLOUR = 32 };
    unsigned colour = colour_wave_darkness / FRAMES_A_COLOUR;
    unsigned place = colour_wave_at % LIGHT_WAVE_LINES;

    line_blend[0].fixed = 0;
    for (unsigned line = 1; line < BATTLE_PICTURE_LINES; line++) {
        light_line(line, colours[colour], strength_less(colour_wave_strengths[place], anim_script[1]));
        place++;
        if (place == LIGHT_WAVE_LINES) {
            place = 0;
            colour = (colour + 1) % LIGHT_COLOURS;
        }
    }
    colour_wave_at++;
    colour_wave_darkness++;
    anim_script++;
}

/*
 * @routine C1:D2C9 BattleGfxAnimTwoColourWaves
 * WHAT IT DOES: Script command: waves of light that run over the screen in two colours by turns.
 */
void BattleGfxAnimTwoColourWaves(void)
{
    BattleGfxAnimColourWaves(colour_wave_colours[1]);
}

/*
 * @routine C1:D2CF BattleGfxAnimRainbowWaves
 * WHAT IT DOES: Script command: waves of light that run over the screen in changing colours.
 */
void BattleGfxAnimRainbowWaves(void)
{
    BattleGfxAnimColourWaves(colour_wave_colours[0]);
}
