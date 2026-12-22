/* Fades of single palettes in the ending's cast scenes, from black and back to it. */
#include "ff6.h"

/* The colours in work RAM, sixteen to a palette: layers first, then sprites. */
enum {
    PALETTE_OWN_NAME = 0x3049,
    PALETTE_SCENE_1 = 0x3069,
    PALETTE_SCENE_2 = 0x3089,
    PALETTE_SCENE_5 = 0x30E9,
    PALETTE_SCENE_6 = 0x3109,
    PALETTE_FULL_NAME = 0x3149,
    PALETTE_WORD_AS = 0x3169,
    PALETTE_FIGURES = 0x31C9
};

/* The colours to reach. */
enum {
    COLOURS_BLACK = VER(0xC310F4, 0xC3115F),
    COLOURS_FIGURES_WARM = VER(0xC2955C, 0xC29554),
    COLOURS_SCENE_1 = VER(0xC2967C, 0xC29674),
    COLOURS_SCENE_2 = VER(0xC2969C, 0xC29694),
    COLOURS_SCENE_5 = VER(0xC296DC, 0xC296D4),
    COLOURS_SCENE_6 = VER(0xC296FC, 0xC296F4),
    COLOURS_LETTERS = VER(0xC29754, 0xC2974C),
    COLOURS_FIGURES = VER(0xC29774, 0xC2976C)
};

/* Starts the fade of one palette into others, a step every `frames` frames. */
static void fade_palette(u8 frames, u16 palette, u32 colours)
{
    wr8(menu_scratch_bank_2, BANK(colours));
    wr16(menu_scratch_address_1, palette);
    wr16(menu_scratch_address_2, PTR(colours));
    MenuPaletteFadeStart(frames, PTR(colours), palette);
}

/*
 * @routine C3:E145 EndingSceneToBlack
 * WHAT IT DOES: Starts the fade of a scene's picture to black.
 * HOW: The palettes 5 and 6 here, then 1 and 2; a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneToBlack(void)
{
    fade_palette(4, PALETTE_SCENE_5, COLOURS_BLACK);
    fade_palette(4, PALETTE_SCENE_6, COLOURS_BLACK);
    EndingSceneToBlackHalf();
}

/*
 * @routine C3:E16B EndingSceneToBlackHalf
 * WHAT IT DOES: Starts the fade of palettes 1 and 2 to black.
 * HOW: A step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneToBlackHalf(void)
{
    fade_palette(4, PALETTE_SCENE_1, COLOURS_BLACK);
    fade_palette(4, PALETTE_SCENE_2, COLOURS_BLACK);
}

/*
 * @routine C3:E192 EndingSceneFromBlack
 * WHAT IT DOES: Starts the fade of a scene's picture from black to its colours.
 * HOW: Palettes 1, 2, 5 and 6, a step every two frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneFromBlack(void)
{
    fade_palette(2, PALETTE_SCENE_1, COLOURS_SCENE_1);
    fade_palette(2, PALETTE_SCENE_2, COLOURS_SCENE_2);
    fade_palette(2, PALETTE_SCENE_5, COLOURS_SCENE_5);
    fade_palette(2, PALETTE_SCENE_6, COLOURS_SCENE_6);
}

/*
 * @routine C3:E1DF EndingOwnNameShow
 * WHAT IT DOES: Fades in the player's own name and the word "as".
 * HOW: The third layer's palette and the second sprite palette, a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingOwnNameShow(void)
{
    fade_palette(4, PALETTE_OWN_NAME, COLOURS_LETTERS);
    fade_palette(4, PALETTE_WORD_AS, COLOURS_LETTERS);
}

/*
 * @routine C3:E206 EndingFullNameTakesOver
 * WHAT IT DOES: Fades out the player's own name and the word "as" and fades in the full name.
 * HOW: Also starts the task that moves the third layer, and the own name with it, until the count
 * of frames at $CF, begun again here, reaches the 240 at $64.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFullNameTakesOver(void)
{
    wr8(ending_scene_frame, 0);
    wr8(ending_scene_frame + 1, 0);
    wr16(menu_number_kept, 240);
    (void)MenuTaskStart(0, at_EndingThirdLayerSlide);
    EndingOwnNameFadeOut();
    fade_palette(4, PALETTE_WORD_AS, COLOURS_BLACK);
    EndingFullNameFadeIn();
}

/*
 * @routine C3:E22D EndingFullNameFadeIn
 * WHAT IT DOES: Fades in the full name.
 * HOW: The first sprite palette, a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFullNameFadeIn(void)
{
    fade_palette(4, PALETTE_FULL_NAME, COLOURS_LETTERS);
}

/*
 * @routine C3:E241 EndingOwnNameFadeOut
 * WHAT IT DOES: Fades the third layer's letters to black.
 * HOW: A step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingOwnNameFadeOut(void)
{
    fade_palette(4, PALETTE_OWN_NAME, COLOURS_BLACK);
}

/*
 * @routine C3:E255 EndingFullNameFadeOut
 * WHAT IT DOES: Fades the full name to black.
 * HOW: The first sprite palette, a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFullNameFadeOut(void)
{
    fade_palette(4, PALETTE_FULL_NAME, COLOURS_BLACK);
}

/*
 * @routine C3:E28A EndingFiguresFadeIn
 * WHAT IT DOES: Fades in a scene's moving figures.
 * HOW: The fifth sprite palette, a step every two frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFiguresFadeIn(void)
{
    fade_palette(2, PALETTE_FIGURES, COLOURS_FIGURES);
}

/*
 * @routine C3:E29E EndingFiguresFadeOut
 * WHAT IT DOES: Fades a scene's moving figures to black.
 * HOW: The fifth sprite palette, a step every four frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFiguresFadeOut(void)
{
    fade_palette(4, PALETTE_FIGURES, COLOURS_BLACK);
}

/*
 * @routine C3:E468 EndingFiguresFadeInWarm
 * WHAT IT DOES: Fades in a scene's moving figures in the other set of colours, light to dark red.
 * HOW: The fifth sprite palette, a step every frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingFiguresFadeInWarm(void)
{
    fade_palette(1, PALETTE_FIGURES, COLOURS_FIGURES_WARM);
}
