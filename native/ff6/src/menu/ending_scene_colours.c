/* ending_scene_colours.c: fades of single palettes in the ending's cast scenes, from black and back to it. */
#include "menu/ending_figures.h"
#include "menu/ending_scenes.h"

/* The palettes, by their first colour. */
enum {
    PALETTE_OWN_NAME = 0,
    PALETTE_SCENE_1 = 16, PALETTE_SCENE_2 = 32, PALETTE_SCENE_5 = 80, PALETTE_SCENE_6 = 96,
    PALETTE_FULL_NAME = ENDING_COLOURS_FULL_NAME, PALETTE_WORD_AS = ENDING_COLOURS_WORD_AS,
    PALETTE_FIGURES = ENDING_COLOURS_FIGURES
};

/* A step each `every` frames. */
static void fade_to(unsigned palette, unsigned set, u8 every)
{
    MenuPaletteFadeStart(&picture.colours[palette], ending_colours[set], every);
}

static void fade_to_black(unsigned palette)
{
    static const u16 black[16];

    MenuPaletteFadeStart(&picture.colours[palette], black, 4);
}

/*
 * @routine C3:E145 EndingSceneToBlack
 * WHAT IT DOES: Starts the fade of a scene's picture to black.
 */
void EndingSceneToBlack(void)
{
    fade_to_black(PALETTE_SCENE_5);
    fade_to_black(PALETTE_SCENE_6);
    EndingSceneToBlackHalf();
}

/*
 * @routine C3:E16B EndingSceneToBlackHalf
 * WHAT IT DOES: Starts the fade of the first two of its palettes to black.
 */
void EndingSceneToBlackHalf(void)
{
    fade_to_black(PALETTE_SCENE_1);
    fade_to_black(PALETTE_SCENE_2);
}

/*
 * @routine C3:E192 EndingSceneFromBlack
 * WHAT IT DOES: Starts the fade of a scene's picture from black to its colours.
 */
void EndingSceneFromBlack(void)
{
    fade_to(PALETTE_SCENE_1, ENDING_SET_SCENE_1, 2);
    fade_to(PALETTE_SCENE_2, ENDING_SET_SCENE_2, 2);
    fade_to(PALETTE_SCENE_5, ENDING_SET_SCENE_5, 2);
    fade_to(PALETTE_SCENE_6, ENDING_SET_SCENE_6, 2);
}

/*
 * @routine C3:E1DF EndingOwnNameShow
 * WHAT IT DOES: Fades in the player's own name and the word "as".
 */
void EndingOwnNameShow(void)
{
    fade_to(PALETTE_OWN_NAME, ENDING_SET_LETTERS, 4);
    fade_to(PALETTE_WORD_AS, ENDING_SET_LETTERS, 4);
}

/*
 * @routine C3:E206 EndingFullNameTakesOver
 * WHAT IT DOES: Fades out the player's own name and the word "as" and fades in the full name. The own name slides away
 * for the next 240 frames; ending_scene_frame begins again here to count them.
 */
void EndingFullNameTakesOver(void)
{
    ending_scene_frame = 0;
    ending_slide_until = 240;
    MenuTaskStart(TASKS_FRONT, EndingThirdLayerSlide);
    EndingOwnNameFadeOut();
    fade_to_black(PALETTE_WORD_AS);
    EndingFullNameFadeIn();
}

/*
 * @routine C3:E22D EndingFullNameFadeIn
 * WHAT IT DOES: Fades in the full name.
 */
void EndingFullNameFadeIn(void)
{
    fade_to(PALETTE_FULL_NAME, ENDING_SET_LETTERS, 4);
}

/*
 * @routine C3:E241 EndingOwnNameFadeOut
 * WHAT IT DOES: Fades the player's own name to black.
 */
void EndingOwnNameFadeOut(void)
{
    fade_to_black(PALETTE_OWN_NAME);
}

/*
 * @routine C3:E255 EndingFullNameFadeOut
 * WHAT IT DOES: Fades the full name to black.
 */
void EndingFullNameFadeOut(void)
{
    fade_to_black(PALETTE_FULL_NAME);
}

/*
 * @routine C3:E28A EndingFiguresFadeIn
 * WHAT IT DOES: Fades in a scene's moving figures.
 */
void EndingFiguresFadeIn(void)
{
    fade_to(PALETTE_FIGURES, ENDING_SET_FIGURES, 2);
}

/*
 * @routine C3:E29E EndingFiguresFadeOut
 * WHAT IT DOES: Fades a scene's moving figures to black.
 */
void EndingFiguresFadeOut(void)
{
    fade_to_black(PALETTE_FIGURES);
}

/*
 * @routine C3:E468 EndingFiguresFadeInWarm
 * WHAT IT DOES: Fades in a scene's moving figures in the other set of colours, light to dark red.
 */
void EndingFiguresFadeInWarm(void)
{
    fade_to(PALETTE_FIGURES, ENDING_SET_FIGURES_WARM, 1);
}
