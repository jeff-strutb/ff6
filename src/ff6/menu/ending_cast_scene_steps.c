/* The timed steps of the ending's cast scenes: names in, names out, and the scene's end. */
#include "ff6.h"

/* Frames from step to step. */
enum { NAME_PAUSE = 240, LONG_PAUSE = 360, OUT_PAUSE = 120, CHANGE_PAUSE = 180 };

/* Numbers of the second cast member of two scenes, as in the records. */
enum { SABIN = 5, CELES = 6 };

/* Steps of the ending that others go to. */
enum { STEP_LEAVE = 1, STEP_NAME_OUT = 56, STEP_SABIN_OUT = 79, STEP_DONE = 0xFF };

/* True until the vertical blanks have counted the scene's pause down. */
static bool still_pausing(void)
{
    return rd16(menu_wait_frames) != 0;
}

/* The player's own name and the word "as" fade in. */
static void show_own_name(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    EndingOwnNameShow();
    wr16(menu_wait_frames, NAME_PAUSE);
}

/* The full name takes the place of the player's own. */
static void show_full_name(u16 pause)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    EndingFullNameTakesOver();
    wr16(menu_wait_frames, pause);
}

/* Scene and figures fade to black; the full name follows in the next step. */
static void scene_to_black(void)
{
    wr8(menu_step, STEP_NAME_OUT);
    wr16(menu_wait_frames, OUT_PAUSE);
    EndingSceneToBlack();
    EndingFiguresFadeOut();
}

/* The second cast member of a scene: the same as at its opening, with the screen on. */
static void change_member(u8 who)
{
    if (still_pausing()) {
        return;
    }
    wr16(menu_layer3_down, rd16(zero_word));
    wr8(menu_chosen_number, who);
    EndingWordAsStart();
    EndingFullNameFadeOut();
    EndingOwnNameLoad();
    EndingOwnNameShow();
    (void)inc8(menu_step);
    wr16(menu_wait_frames, OUT_PAUSE);
}

/* The first member's full name, black by now, is taken away. */
static void end_full_name(void)
{
    if (still_pausing()) {
        return;
    }
    wr8(ending_names_end, 1);
    (void)inc8(menu_step);
    wr16(menu_wait_frames, CHANGE_PAUSE);
}

/* The second member's full name, which waits a shorter time before it rises. */
static void second_full_name(void)
{
    wr16(menu_wait_frames, CHANGE_PAUSE);
    wr8(ending_names_end, 0);
    wr16(menu_all_hands_places, 20);
    EndingFullNameStart();
    EndingFullNameTakesOver();
}

/*
 * @routine C3:E269 EndingStop
 * WHAT IT DOES: Ends the loop of the ending's steps.
 * HOW: The step number $FF, which the loop looks for.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingStop(void)
{
    wr8(menu_step, STEP_DONE);
}

/*
 * @routine C3:E2B2 EndingShadowOwnName
 * WHAT IT DOES: Second step of Shadow's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingShadowOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E2C1 EndingShadowFullName
 * WHAT IT DOES: Third step of Shadow's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingShadowFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E2D0 EndingShadowOut
 * WHAT IT DOES: Last step of Shadow's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingShadowOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E2E7 EndingFullNameOut
 * WHAT IT DOES: The end of most cast scenes: the full name fades to black too.
 * HOW: Does nothing until the count at $20 is over. The step after it leaves the ending's loop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingFullNameOut(void)
{
    if (still_pausing()) {
        return;
    }
    wr16(menu_wait_frames, OUT_PAUSE);
    wr8(menu_step, STEP_LEAVE);
    EndingFullNameFadeOut();
}

/*
 * @routine C3:E319 EndingCyanOwnName
 * WHAT IT DOES: Second step of Cyan's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingCyanOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E328 EndingCyanFullName
 * WHAT IT DOES: Third step of Cyan's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingCyanFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E337 EndingCyanOut
 * WHAT IT DOES: Last step of Cyan's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingCyanOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
}

/*
 * @routine C3:E364 EndingEdgarOwnName
 * WHAT IT DOES: Second step of Edgar and Sabin's scene: the name the player gave fades in, with
 * the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingEdgarOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E373 EndingEdgarFullName
 * WHAT IT DOES: Third step of Edgar and Sabin's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingEdgarFullName(void)
{
    show_full_name(NAME_PAUSE);
}

/*
 * @routine C3:E382 EndingSabinOwnName
 * WHAT IT DOES: Edgar's full name fades out, and Sabin's name as the player gave it comes in with
 * the word "as".
 * HOW: Puts the third layer's place down back to 0, and draws the new name for the vertical blank to
 * send while its colours are still black.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingSabinOwnName(void)
{
    change_member(SABIN);
}

/*
 * @routine C3:E3A2 EndingEdgarNameGone
 * WHAT IT DOES: Takes Edgar's full name off the screen.
 * HOW: A value at $47 ends the tasks of the full name.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 180 frames to the next step.
 */
void EndingEdgarNameGone(void)
{
    end_full_name();
}

/*
 * @routine C3:E3B2 EndingSabinFullName
 * WHAT IT DOES: Sabin's full name takes the place of the player's own.
 * HOW: Starts the name's tasks with a wait of 20 frames. The last step of the scene is not the next
 * number, but 79.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 180 frames to the next step.
 */
void EndingSabinFullName(void)
{
    if (still_pausing()) {
        return;
    }
    wr8(menu_step, STEP_SABIN_OUT);
    second_full_name();
}

/*
 * @routine C3:E3CD EndingSabinOut
 * WHAT IT DOES: Last step of Edgar and Sabin's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingSabinOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
}

/*
 * @routine C3:E3FD EndingMogOwnName
 * WHAT IT DOES: Second step of Mog's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingMogOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E40C EndingMogFullName
 * WHAT IT DOES: Third step of Mog's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingMogFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E41B EndingMogOut
 * WHAT IT DOES: Last step of Mog's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingMogOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E459 EndingGogoOwnName
 * WHAT IT DOES: Second step of Gogo's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingGogoOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E47C EndingGogoFullName
 * WHAT IT DOES: Third step of Gogo's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingGogoFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E48B EndingGogoOut
 * WHAT IT DOES: Last step of Gogo's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingGogoOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
}

/*
 * @routine C3:E513 EndingGauOwnName
 * WHAT IT DOES: Second step of Gau's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingGauOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E522 EndingGauFullName
 * WHAT IT DOES: Third step of Gau's scene: the full name takes the place of the player's own, and
 * the figure comes.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step. Starts the figure first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingGauFullName(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    EndingGauFigure();
    EndingFullNameTakesOver();
    wr16(menu_wait_frames, LONG_PAUSE);
}

/*
 * @routine C3:E534 EndingGauOut
 * WHAT IT DOES: Last step of Gau's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingGauOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E564 EndingTerraOwnName
 * WHAT IT DOES: Second step of Terra's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingTerraOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E573 EndingTerraFullName
 * WHAT IT DOES: Third step of Terra's scene: the full name takes the place of the player's own,
 * and the figure comes.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step. Starts the figure first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingTerraFullName(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    EndingTerraFigure();
    EndingFullNameTakesOver();
    wr16(menu_wait_frames, LONG_PAUSE);
}

/*
 * @routine C3:E585 EndingTerraOut
 * WHAT IT DOES: Last step of Terra's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingTerraOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E5B7 EndingLockeOwnName
 * WHAT IT DOES: Second step of Locke and Celes' scene: the name the player gave fades in, with the
 * word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingLockeOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E5C6 EndingLockeFullName
 * WHAT IT DOES: Third step of Locke and Celes' scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingLockeFullName(void)
{
    show_full_name(NAME_PAUSE);
}

/*
 * @routine C3:E5D5 EndingCelesOwnName
 * WHAT IT DOES: Locke's full name fades out, and Celes' name as the player gave it comes in with
 * the word "as".
 * HOW: As for Sabin.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingCelesOwnName(void)
{
    change_member(CELES);
}

/*
 * @routine C3:E5F5 EndingLockeNameGone
 * WHAT IT DOES: Takes Locke's full name off the screen.
 * HOW: A value at $47 ends the tasks of the full name.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 180 frames to the next step.
 */
void EndingLockeNameGone(void)
{
    end_full_name();
}

/*
 * @routine C3:E605 EndingCelesFullName
 * WHAT IT DOES: Celes' full name takes the place of the player's own.
 * HOW: Starts the name's tasks with a wait of 20 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 180 frames to the next step.
 */
void EndingCelesFullName(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    second_full_name();
}

/*
 * @routine C3:E61E EndingCelesOut
 * WHAT IT DOES: Last step of Locke and Celes' scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingCelesOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E651 EndingRelmOwnName
 * WHAT IT DOES: Second step of Relm's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingRelmOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E660 EndingRelmFullName
 * WHAT IT DOES: Third step of Relm's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingRelmFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E66F EndingRelmOut
 * WHAT IT DOES: Last step of Relm's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingRelmOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E69C EndingStragoOwnName
 * WHAT IT DOES: Second step of Strago's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingStragoOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E6AB EndingStragoFullName
 * WHAT IT DOES: Third step of Strago's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingStragoFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E6BA EndingStragoOut
 * WHAT IT DOES: Last step of Strago's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingStragoOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
}

/*
 * @routine C3:E6DF EndingStillSceneMoves
 * WHAT IT DOES: Second step of the scene that begins at rest: the moving part of its picture starts.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 480 frames to the next step.
 */
void EndingStillSceneMoves(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    EndingMapPiecesStillScene();
    wr16(menu_wait_frames, 480);
}

/*
 * @routine C3:E6EE EndingStillScenePause
 * WHAT IT DOES: Third step of the scene that begins at rest: a pause.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingStillScenePause(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    wr16(menu_wait_frames, LONG_PAUSE);
}

/*
 * @routine C3:E6FA EndingStillSceneOut
 * WHAT IT DOES: Last step of the scene that begins at rest: the picture breaks up in a mosaic and fades to
 * black.
 * HOW: Does nothing until the count at $20 is over. The first layer drifts meanwhile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingStillSceneOut(void)
{
    if (still_pausing()) {
        return;
    }
    wr8(menu_step, STEP_NAME_OUT);
    EndingMosaicStart();
    wr16(menu_wait_frames, OUT_PAUSE);
    EndingSceneToBlack();
    EndingSceneDriftOut();
}

/*
 * @routine C3:E72A EndingTitleScenePause
 * WHAT IT DOES: Second step of the scene with the title: a pause.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 236 frames to the next step.
 */
void EndingTitleScenePause(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    wr16(menu_wait_frames, 236);
}

/*
 * @routine C3:E736 EndingTitleSceneTitle
 * WHAT IT DOES: Third step of the scene with the title: the title fades in, and the moving part of
 * the picture
 * changes to its other list.
 * HOW: Does nothing until the count at $20 is over. The order for the other list is a 1 at $99.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 364 frames to the next step.
 */
void EndingTitleSceneTitle(void)
{
    if (still_pausing()) {
        return;
    }
    wr8(menu_screen_value_1, 1);
    (void)inc8(menu_step);
    wr16(menu_wait_frames, 364);
    EndingFullNameFadeIn();
}

/*
 * @routine C3:E749 EndingTitleSceneOut
 * WHAT IT DOES: Last step of the scene with the title: the picture breaks up in a mosaic and fades
 * to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the title follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingTitleSceneOut(void)
{
    if (still_pausing()) {
        return;
    }
    wr8(menu_step, STEP_NAME_OUT);
    EndingMosaicStart();
    wr16(menu_wait_frames, OUT_PAUSE);
    EndingSceneToBlack();
}

/*
 * @routine C3:E794 EndingSetzerOwnName
 * WHAT IT DOES: Second step of Setzer's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingSetzerOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E7A3 EndingSetzerFullName
 * WHAT IT DOES: Third step of Setzer's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingSetzerFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E7B2 EndingSetzerOut
 * WHAT IT DOES: Fourth step of Setzer's scene: the picture fades to black, the figures stay.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingSetzerOut(void)
{
    if (still_pausing()) {
        return;
    }
    (void)inc8(menu_step);
    wr16(menu_wait_frames, OUT_PAUSE);
    EndingSceneToBlack();
}

/*
 * @routine C3:E7C1 EndingSetzerNameOut
 * WHAT IT DOES: Last step of Setzer's scene: the full name and the four figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The figures have the third sprite palette. The
 * step after it leaves the ending's loop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingSetzerNameOut(void)
{
    enum { PALETTE_THIRD = 0x3189, COLOURS_BLACK = VER(0xC310F4, 0xC3115F) };

    if (still_pausing()) {
        return;
    }
    wr16(menu_wait_frames, OUT_PAUSE);
    wr8(menu_step, STEP_LEAVE);
    EndingFullNameFadeOut();
    wr8(menu_scratch_bank_2, BANK(COLOURS_BLACK));
    wr16(menu_scratch_address_1, PALETTE_THIRD);
    wr16(menu_scratch_address_2, PTR(COLOURS_BLACK));
    MenuPaletteFadeStart(4, PTR(COLOURS_BLACK), PALETTE_THIRD);
}

/*
 * @routine C3:E804 EndingUmaroOwnName
 * WHAT IT DOES: Second step of Umaro's scene: the name the player gave fades in, with the word "as".
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 240 frames to the next step.
 */
void EndingUmaroOwnName(void)
{
    show_own_name();
}

/*
 * @routine C3:E813 EndingUmaroFullName
 * WHAT IT DOES: Third step of Umaro's scene: the full name takes the place of the player's own.
 * HOW: Does nothing until the count at $20 is over; then goes to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 360 frames to the next step.
 */
void EndingUmaroFullName(void)
{
    show_full_name(LONG_PAUSE);
}

/*
 * @routine C3:E822 EndingUmaroOut
 * WHAT IT DOES: Last step of Umaro's scene: picture and figures fade to black.
 * HOW: Does nothing until the count at $20 is over. The step that fades the full name follows.
 * The first layer goes on drifting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; 120 frames to the next step.
 */
void EndingUmaroOut(void)
{
    if (still_pausing()) {
        return;
    }
    scene_to_black();
    EndingSceneDriftOut();
}
