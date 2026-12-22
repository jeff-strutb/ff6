/* ending_cast_scene_steps.c: the timed steps of the ending's cast scenes: names in, names out, and the scene's end. */
#include "menu/ending_figures.h"

#include "menu/ending_scenes.h"

/* Every step does nothing until the scene's pause is over, and sets the next one, in frames. */
enum { NAME_PAUSE = 240, LONG_PAUSE = 360, OUT_PAUSE = 120, CHANGE_PAUSE = 180 };

/* Numbers of the second cast member of two scenes, as in the records. */
enum { SABIN = 5, CELES = 6 };

static bool still_pausing(void)
{
    return menu_wait_frames != 0;
}

/* The full name takes the place of the player's own. */
static void show_full_name(u16 pause)
{
    ending_step++;
    EndingFullNameTakesOver();
    menu_wait_frames = pause;
}

/* The second cast member of a scene: the same as at its opening, with the screen on. */
static void change_member(u8 who)
{
    picture.layer[LAYER_3].scroll_y = 0;
    EndingWordAsStart();
    EndingFullNameFadeOut();
    EndingOwnNameLoad(who);
    EndingOwnNameShow();
    ending_step++;
    menu_wait_frames = OUT_PAUSE;
}

/* The second member's full name, which waits a shorter time before it rises. */
static void second_full_name(u8 who)
{
    enum { NAME_WAITS = 20 };

    menu_wait_frames = CHANGE_PAUSE;
    ending_names_end = false;
    ending_full_name_wait = NAME_WAITS;
    EndingFullNameStart(who);
    EndingFullNameTakesOver();
}

/*
 * @routine C3:E2B2 EndingShadowOwnName
 * @routine C3:E319 EndingCyanOwnName
 * @routine C3:E364 EndingEdgarOwnName
 * @routine C3:E3FD EndingMogOwnName
 * @routine C3:E459 EndingGogoOwnName
 * @routine C3:E513 EndingGauOwnName
 * @routine C3:E564 EndingTerraOwnName
 * @routine C3:E5B7 EndingLockeOwnName
 * @routine C3:E651 EndingRelmOwnName
 * @routine C3:E69C EndingStragoOwnName
 * @routine C3:E794 EndingSetzerOwnName
 * @routine C3:E804 EndingUmaroOwnName
 * WHAT IT DOES: Second step of a cast member's scene: the name the player gave fades in, with the word "as".
 */
void EndingOwnNameStep(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    EndingOwnNameShow();
    menu_wait_frames = NAME_PAUSE;
}

/*
 * @routine C3:E2C1 EndingShadowFullName
 * @routine C3:E328 EndingCyanFullName
 * @routine C3:E40C EndingMogFullName
 * @routine C3:E47C EndingGogoFullName
 * @routine C3:E660 EndingRelmFullName
 * @routine C3:E6AB EndingStragoFullName
 * @routine C3:E7A3 EndingSetzerFullName
 * @routine C3:E813 EndingUmaroFullName
 * WHAT IT DOES: Third step of a cast member's scene: the full name takes the place of the player's own.
 */
void EndingFullNameStep(void)
{
    if (still_pausing()) {
        return;
    }
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E373 EndingEdgarFullName
 * @routine C3:E5C6 EndingLockeFullName
 * WHAT IT DOES: The same for the first member of a scene of two, with a shorter pause.
 */
void EndingFullNameStepFirst(void)
{
    if (still_pausing()) {
        return;
    }
    show_full_name(NAME_PAUSE);
}

/*
 * @routine C3:E522 EndingGauFullName
 * WHAT IT DOES: Third step of Gau's scene: with the full name the figure comes.
 */
void EndingGauFullName(void)
{
    if (still_pausing()) {
        return;
    }
    EndingGauFigure();
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E573 EndingTerraFullName
 * WHAT IT DOES: Third step of Terra's scene: with the full name the figure comes.
 */
void EndingTerraFullName(void)
{
    if (still_pausing()) {
        return;
    }
    EndingTerraFigure();
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E337 EndingCyanOut
 * @routine C3:E3CD EndingSabinOut
 * @routine C3:E48B EndingGogoOut
 * @routine C3:E6BA EndingStragoOut
 * WHAT IT DOES: Last step of a cast member's own: picture and figures fade to black; the full name follows in the step
 * all these scenes share.
 */
void EndingOutStep(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step = ENDING_STEP_NAME_OUT;
    menu_wait_frames = OUT_PAUSE;
    EndingSceneToBlack();
    EndingFiguresFadeOut();
}

/*
 * @routine C3:E2D0 EndingShadowOut
 * @routine C3:E41B EndingMogOut
 * @routine C3:E534 EndingGauOut
 * @routine C3:E585 EndingTerraOut
 * @routine C3:E61E EndingCelesOut
 * @routine C3:E66F EndingRelmOut
 * @routine C3:E822 EndingUmaroOut
 * WHAT IT DOES: The same where the first layer goes on drifting meanwhile.
 */
void EndingOutStepDrifting(void)
{
    if (still_pausing()) {
        return;
    }
    EndingOutStep();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E2E7 EndingFullNameOut
 * WHAT IT DOES: The end of most cast scenes: the full name fades to black too, and then the scene is left.
 */
void EndingFullNameOut(void)
{
    if (still_pausing()) {
        return;
    }
    menu_wait_frames = OUT_PAUSE;
    ending_step = ENDING_STEP_GONE;
    EndingFullNameFadeOut();
}

/*
 * @routine C3:E382 EndingSabinOwnName
 * WHAT IT DOES: Edgar's full name fades out, and Sabin's name as the player gave it comes in with the word "as".
 */
void EndingSabinOwnName(void)
{
    if (still_pausing()) {
        return;
    }
    change_member(SABIN);
}

/*
 * @routine C3:E5D5 EndingCelesOwnName
 * WHAT IT DOES: Locke's full name fades out, and Celes' name as the player gave it comes in with the word "as".
 */
void EndingCelesOwnName(void)
{
    if (still_pausing()) {
        return;
    }
    change_member(CELES);
}

/*
 * @routine C3:E3A2 EndingEdgarNameGone
 * @routine C3:E5F5 EndingLockeNameGone
 * WHAT IT DOES: Takes the first member's full name, black by now, off the screen.
 */
void EndingFirstNameGone(void)
{
    if (still_pausing()) {
        return;
    }
    ending_names_end = true;
    ending_step++;
    menu_wait_frames = CHANGE_PAUSE;
}

/*
 * @routine C3:E3B2 EndingSabinFullName
 * WHAT IT DOES: Sabin's full name takes the place of the player's own. The scene's last step is not the next number.
 */
void EndingSabinFullName(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step = ENDING_STEP_SABIN_OUT;
    second_full_name(SABIN);
}

/*
 * @routine C3:E605 EndingCelesFullName
 * WHAT IT DOES: Celes' full name takes the place of the player's own.
 */
void EndingCelesFullName(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    second_full_name(CELES);
}

/*
 * @routine C3:E6DF EndingStillSceneMoves
 * WHAT IT DOES: Second step of the scene that begins at rest: the moving part of its picture starts.
 */
void EndingStillSceneMoves(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    EndingMapPiecesStillScene();
    menu_wait_frames = 480;
}

/*
 * @routine C3:E6EE EndingStillScenePause
 * WHAT IT DOES: Third step of the scene that begins at rest: a pause.
 */
void EndingStillScenePause(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    menu_wait_frames = LONG_PAUSE;
}

/* The picture breaks up in a mosaic and fades to black. */
static void break_up(void)
{
    ending_step = ENDING_STEP_NAME_OUT;
    EndingMosaicStart();
    menu_wait_frames = OUT_PAUSE;
    EndingSceneToBlack();
}

/*
 * @routine C3:E6FA EndingStillSceneOut
 * WHAT IT DOES: Last step of the scene that begins at rest: the picture breaks up, drifting, and fades to black.
 */
void EndingStillSceneOut(void)
{
    if (still_pausing()) {
        return;
    }
    break_up();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E72A EndingTitleScenePause
 * WHAT IT DOES: Second step of the scene with the title: a pause.
 */
void EndingTitleScenePause(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    menu_wait_frames = 236;
}

/*
 * @routine C3:E736 EndingTitleSceneTitle
 * WHAT IT DOES: Third step of the scene with the title: the title fades in, and the moving part of the picture goes
 * over to its last movement.
 */
void EndingTitleSceneTitle(void)
{
    if (still_pausing()) {
        return;
    }
    ending_map_pieces_other = true;
    ending_step++;
    menu_wait_frames = 364;
    EndingFullNameFadeIn();
}

/*
 * @routine C3:E749 EndingTitleSceneOut
 * WHAT IT DOES: Last step of the scene with the title: the picture breaks up and fades to black; the title follows.
 */
void EndingTitleSceneOut(void)
{
    if (still_pausing()) {
        return;
    }
    break_up();
}

/*
 * @routine C3:E7B2 EndingSetzerOut
 * WHAT IT DOES: Fourth step of Setzer's scene: the picture fades to black, the figures stay.
 */
void EndingSetzerOut(void)
{
    if (still_pausing()) {
        return;
    }
    ending_step++;
    menu_wait_frames = OUT_PAUSE;
    EndingSceneToBlack();
}

/*
 * @routine C3:E7C1 EndingSetzerNameOut
 * WHAT IT DOES: Last step of Setzer's scene: the full name and the four figures fade to black, and the scene is left.
 */
void EndingSetzerNameOut(void)
{
    enum { FRAMES_A_STEP = 4 };

    if (still_pausing()) {
        return;
    }
    menu_wait_frames = OUT_PAUSE;
    ending_step = ENDING_STEP_GONE;
    EndingFullNameFadeOut();
    MenuPaletteFadeStart(&picture.colours[ENDING_COLOURS_THIRD], ending_figures_black, FRAMES_A_STEP);
}
