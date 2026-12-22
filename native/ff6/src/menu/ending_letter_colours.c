/* ending_letter_colours.c: the ending's palettes of the credits' letters and of the flying scenes. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"

const u16 ending_figures_black[16];

enum { FRAMES_A_STEP = 4 };

/* Names and headings turn into two palettes. */
static void fade_letters(const u16 *names, const u16 *headings)
{
    MenuPaletteFadeStart(&picture.colours[ENDING_COLOURS_NAMES], names, FRAMES_A_STEP);
    MenuPaletteFadeStart(&picture.colours[ENDING_COLOURS_HEADINGS], headings, FRAMES_A_STEP);
}

/*
 * @routine C3:C6DC EndingLettersFadeOut
 * WHAT IT DOES: Lets the letters of the credits fade to black.
 */
void EndingLettersFadeOut(void)
{
    fade_letters(ending_figures_black, ending_figures_black);
}

/*
 * @routine C3:C703 EndingLettersFadeIn
 * WHAT IT DOES: Lets the letters of the credits come up in their usual colours.
 */
void EndingLettersFadeIn(void)
{
    fade_letters(ending_figures_colours[COLOURS_CREDIT_NAMES], ending_figures_colours[COLOURS_CREDIT_HEADINGS]);
}

/*
 * @routine C3:C72A EndingLettersFadeInOther
 * WHAT IT DOES: Lets the letters of the credits come up in the colours for scenes that asked for the others.
 */
void EndingLettersFadeInOther(void)
{
    fade_letters(ending_figures_colours[COLOURS_CREDIT_NAMES_OTHER],
                 ending_figures_colours[COLOURS_CREDIT_HEADINGS_OTHER]);
}

/*
 * @routine C3:C751 EndingSceneColours
 * WHAT IT DOES: Sets the six palettes of the flying scenes' sprites that the credits' letters do not have.
 */
void EndingSceneColours(void)
{
    static const struct { u8 to, colours; } palettes[] = {
        { 128, COLOURS_FLIGHT_128 }, { 144, COLOURS_FLIGHT_144 }, { 160, COLOURS_FLIGHT_160 },
        { 176, COLOURS_FLIGHT_176 }, { 224, COLOURS_FLIGHT_224 }, { 240, COLOURS_FLIGHT_240 }
    };

    for (unsigned i = 0; i < COUNT(palettes); i++) {
        MenuPaletteCopy(&picture.colours[palettes[i].to], ending_figures_colours[palettes[i].colours]);
    }
}
