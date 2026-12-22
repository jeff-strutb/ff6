/* shrink_scene.c: the scene of one picture that shrinks away, first slowly, then fast, while a glow comes over it. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "system/game.h"

/*
 * The scale is in 256ths of a dot of the picture for each dot of the screen: a small scale is a huge picture. The
 * scene starts at 1, the largest there is, and only ever adds to it.
 */

/*
 * @routine F0:69F4 CutsceneShrinkPicture
 * WHAT IT DOES: The scene's own settings of the picture: one that can be scaled, with nothing around it.
 */
static void CutsceneShrinkPicture(void)
{
    enum { SEE_THROUGH = 1 };

    picture.mode = 7;
    picture.mode7.outside = SEE_THROUGH;
}

/*
 * @routine F0:69E1 CutsceneShrinkSetUp
 * WHAT IT DOES: Prepares the scene with the shrinking picture.
 */
void CutsceneShrinkSetUp(void)
{
    CutsceneScreenSetup();
    CutsceneShrinkPicture();
    CutsceneVariablesClear();
    CutsceneTasksClear();
    CutsceneShrinkLoad();
}

/*
 * @routine F0:6BC3 CutsceneShrinkVariables
 * WHAT IT DOES: Sets the picture's starting place and scale: its middle in the middle of the screen, as large as can
 * be.
 */
static void CutsceneShrinkVariables(void)
{
    picture.mode7.centre_x = 64;
    picture.mode7.centre_y = 32;
    picture.mode7.scroll_x = -96;
    picture.mode7.scroll_y = -64;
    picture.mode7.a = 1;
    picture.mode7.b = 0;
    picture.mode7.c = 0;
    picture.mode7.d = 1;
}

/*
 * @routine F0:6B9D CutsceneShrinkStep
 * WHAT IT DOES: Makes the picture smaller by one step of the scale: every other frame at first, every frame in the
 * scene's step SHRINK_FASTER, two at once from SHRINK_FASTEST on, also while the screen darkens.
 */
static void CutsceneShrinkStep(void)
{
    s16 smaller = 0;

    if (cutscene_step >= SHRINK_FASTEST) {
        smaller = 2;
    } else if (cutscene_step == SHRINK_FASTER || cutscene_frame_count % 2 == 0) {
        smaller = 1;
    }
    picture.mode7.a = (s16)(picture.mode7.a + smaller);
    picture.mode7.d = (s16)(picture.mode7.d + smaller);
}

/*
 * @routine F0:6B8C CutsceneShrinkTask
 * WHAT IT DOES: The task that shrinks the picture and lets it drift up, a line every eighth frame.
 */
static bool CutsceneShrinkTask(SceneTask *task)
{
    (void)task;
    CutsceneShrinkStep();
    if (cutscene_frame_count % 8 == 0) {
        picture.mode7.scroll_y++;
    }
    return true;
}

/*
 * @routine F0:6B18 CutsceneGlowTask
 * @routine F0:6B20 CutsceneGlowStart
 * @routine F0:6B51 CutsceneGlowStep
 * WHAT IT DOES: The task that lets a bluish glow come over the picture: half of the picture and half of a colour that
 * gets a shade stronger every 32 frames. After 15 shades it stays as it is.
 */
static bool CutsceneGlowTask(SceneTask *task)
{
    enum { FRAMES_A_SHADE = 32, SHADES = 15, FIRST_GREEN = 2, FIRST_BLUE = 8 };

    if (task->state == 0) {
        task->state = 1;
        picture.math_with_sub = false;
        picture.math_subtract = false;
        picture.math_half = true;
        picture.math_layers = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
        picture.main = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES;
        picture.sub = picture.main;
        task->wait = FRAMES_A_SHADE;
    }
    if (task->wait == 0) {
        if (task->own.glow.shade < SHADES) {
            u8 shade = task->own.glow.shade;

            picture.fixed_colour = (u16)(shade | (FIRST_GREEN + shade) << 5 | (FIRST_BLUE + shade) << 10);
            task->own.glow.shade++;
        }
        task->wait = FRAMES_A_SHADE;
    }
    task->wait--;
    return true;
}

/*
 * @routine F0:6A48 CutsceneShrinkStart
 * WHAT IT DOES: First step: the picture's colours come up out of the dark and it starts to shrink.
 */
void CutsceneShrinkStart(void)
{
    enum { ROW_PICTURE = 0 };

    CutsceneShrinkVariables();
    CutscenePaletteCopy(SPRITE_ROW, COLOURS_BLACK);
    CutscenePaletteCopy(ROW_PICTURE, COLOURS_BLACK);
    CutsceneFadeStart(2, SPRITE_ROW, COLOURS_SHRINK);
    CutsceneFadeStart(2, ROW_PICTURE, COLOURS_SHRINK);
    CutsceneTaskStart(GROUP_FRONT, CutsceneShrinkTask);
    cutscene_step++;
    picture.off = false;
    picture.brightness = 15;
    cutscene_countdown = 16;
}

/*
 * @routine F0:6A87 CutsceneShrinkGlow
 * WHAT IT DOES: Second step: starts the glow and gives it ten seconds.
 */
void CutsceneShrinkGlow(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = 600;
        CutsceneTaskStart(GROUP_FRONT, CutsceneGlowTask);
    }
}

/*
 * @routine F0:6A9E CutsceneShrinkFaster
 * WHAT IT DOES: Third step: once the ten seconds are over, a second at twice the speed.
 */
void CutsceneShrinkFaster(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = 60;
    }
}

/*
 * @routine F0:6AAD CutsceneShrinkFastest
 * WHAT IT DOES: Fourth step: once the second is over, twice as fast again, for one frame.
 */
void CutsceneShrinkFastest(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
        cutscene_countdown = 1;
    }
}

/*
 * @routine F0:6ABC CutsceneShrinkLastWait
 * WHAT IT DOES: Fifth step: waits for the countdown.
 */
void CutsceneShrinkLastWait(void)
{
    if (cutscene_countdown == 0) {
        cutscene_step++;
    }
}

/*
 * @routine F0:6AC6 CutsceneShrinkEnd
 * WHAT IT DOES: Last step: ends the scene.
 */
void CutsceneShrinkEnd(void)
{
    cutscene_step = SCENE_OVER;
    menu_request.which = SCENE_RAN_TO_ITS_END;
}
