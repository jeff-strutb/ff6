/* The scene of one mode 7 picture that shrinks away, first slowly, then fast, while a glow comes over it. */
#include "ff6.h"

/*
 * The picture chip's scale is in 256ths of a picture dot for each screen dot: a small scale is a huge
 * picture. The scene starts at 1, the largest there is, and only ever adds to it.
 */

/*
 * @routine F0:69E1 CutsceneShrinkSetUp
 * WHAT IT DOES: Prepares the scene with the shrinking picture.
 * HOW: Registers, the picture mode, the program's variables, empty video memory, empty task list, then the
 * picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkSetUp(void)
{
    CutsceneScreenSetup();
    CutsceneShrinkPicture();
    CutsceneVariablesClear();
    CutsceneVideoClear();
    CutsceneTasksClear();
    CutsceneShrinkLoad();
}

/*
 * @routine F0:69F4 CutsceneShrinkPicture
 * WHAT IT DOES: Sets the picture registers for the scene.
 * HOW: Mode 7, with nothing shown outside the picture's own area.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkPicture(void)
{
    wr8(OBSEL, 0x03);
    wr16(OAMADDL, rd16(zero_word));
    wr8(BGMODE, 7);
    wr8(M7SEL, 0x80);
}

/*
 * @routine F0:6A48 CutsceneShrinkStart
 * WHAT IT DOES: First step: the picture's colours come up out of the dark and it starts to shrink.
 * HOW: Two rows of colours go black and are faded in, a shade every three frames; a task does the
 * shrinking. 16 frames.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkStart(void)
{
    enum { BLACK_COLOURS = VER(0x7465, 0x73F1), PICTURE_COLOURS = VER(0x6CD2, 0x6C5E) };

    CutsceneShrinkVariables();
    CutscenePaletteCopy(0x3100, BLACK_COLOURS);
    CutscenePaletteCopy(0x3000, BLACK_COLOURS);
    CutsceneFadeStart(2, 0x3100, PICTURE_COLOURS);
    CutsceneFadeStart(2, 0x3000, PICTURE_COLOURS);
    CutsceneTaskStart(0, at_CutsceneShrinkTask);
    inc8(cutscene_step);
    wr8(cutscene_brightness, 0x0F);
    wr16(cutscene_countdown, 16);
}

/*
 * @routine F0:6A87 CutsceneShrinkGlow
 * WHAT IT DOES: Second step: starts the glow and gives it ten seconds.
 * HOW: 600 frames. The scale goes to the picture chip each frame, waiting or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkGlow(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
        wr16(cutscene_countdown, 600);
        CutsceneTaskStart(0, at_CutsceneGlowTask);
    }
    CutsceneShrinkShow();
}

/*
 * @routine F0:6A9E CutsceneShrinkFaster
 * WHAT IT DOES: Third step: once the ten seconds are over, a second at twice the speed.
 * HOW: 60 frames; the task that shrinks the picture goes by the step's number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkFaster(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
        wr16(cutscene_countdown, 60);
    }
    CutsceneShrinkShow();
}

/*
 * @routine F0:6AAD CutsceneShrinkFastest
 * WHAT IT DOES: Fourth step: once the second is over, twice as fast again, for one frame.
 * HOW: As the step before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkFastest(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
        wr16(cutscene_countdown, 1);
    }
    CutsceneShrinkShow();
}

/*
 * @routine F0:6ABC CutsceneShrinkLastWait
 * WHAT IT DOES: Fifth step: waits for the countdown.
 * HOW: Goes to the last step when it is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkLastWait(void)
{
    if (rd16(cutscene_countdown) == 0) {
        inc8(cutscene_step);
    }
    CutsceneShrinkShow();
}

/*
 * @routine F0:6AC6 CutsceneShrinkEnd
 * WHAT IT DOES: Last step: ends the scene.
 * HOW: $FF as the step ends the loop; $0200 becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkEnd(void)
{
    wr8(cutscene_step, 0xFF);
    wr8(menu_request, 0);
}

/* A picture chip register that takes a word as two bytes, the low one first. */
static void write_twice(u32 port, u32 low, u32 high)
{
    wr8(port, rd8(low));
    wr8(port, rd8(high));
}

/*
 * @routine F0:6ACF CutsceneShrinkShow
 * WHAT IT DOES: Gives the picture chip the picture's centre and scale.
 * HOW: Six words from $3F and $44, each as two bytes to one register.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkShow(void)
{
    write_twice(M7X, mode7_centre_x, mode7_centre_x + 1);
    write_twice(M7Y, mode7_centre_y, mode7_centre_y + 1);
    write_twice(M7A, mode7_scale_x, mode7_scale_x + 1);
    write_twice(M7B, mode7_matrix_b, mode7_matrix_b + 1);
    write_twice(M7C, mode7_matrix_c, mode7_matrix_c + 1);
    write_twice(M7D, mode7_scale_y, mode7_scale_y + 1);
}

/*
 * @routine F0:6B18 CutsceneGlowTask
 * WHAT IT DOES: The task that lets a coloured glow come over the picture.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true: it never ends by itself.
 */
bool CutsceneGlowTask(u16 state)
{
    return CutsceneGlowStateTable(state);
}

/*
 * @routine F0:6B20 CutsceneGlowStart
 * WHAT IT DOES: First frame of the glow: colour mathematics on, and the first strength of each colour.
 * HOW: Half of the sum of the screen and the fixed colour. The three strengths are kept as the fixed colour
 * register wants them, with the bit that names the colour: blue 8, red 0, green 2. Goes to the next
 * state and runs on into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneGlowStart(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(CGWSEL, 0x80);
    wr8(CGADSUB, 0x57);
    wr8(TM, 0x17);
    wr8(TS, 0x17);
    wr8(cutscene_task_x + 1 + task, 0x88);
    wr8(cutscene_task_x + 2 + task, 0x20);
    wr8(cutscene_task_y + 1 + task, 0x42);
    wr8(cutscene_task_wait + task, 32);
    return CutsceneGlowStep();
}

/* One colour of the glow: shown and made a shade stronger while it is below its limit. */
static void strengthen(u32 strength, u8 limit)
{
    u8 now = rd8(strength);

    if (now < limit) {
        wr8(COLDATA, now);
        inc8(strength);
    }
}

/*
 * @routine F0:6B51 CutsceneGlowStep
 * WHAT IT DOES: Makes the glow a shade stronger every 32 frames.
 * HOW: Blue up to 22. The limits of red and green, $8F and $91, have the bit of blue in them, so they never
 * stop those two; the scene is over before they would run out of their range.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneGlowStep(void)
{
    u16 task = rd16(cutscene_task_now);

    if (rd8(cutscene_task_wait + task) == 0) {
        strengthen(cutscene_task_x + 1 + task, 0x97);
        strengthen(cutscene_task_x + 2 + task, 0x8F);
        strengthen(cutscene_task_y + 1 + task, 0x91);
        wr8(cutscene_task_wait + task, 32);
    }
    dec8(cutscene_task_wait + task);
    return true;
}

/*
 * @routine F0:6B8C CutsceneShrinkTask
 * WHAT IT DOES: The task that shrinks the picture and lets it drift.
 * HOW: The scale every frame by the scene's step; the scroll down goes on a line every eighth frame.
 * WAITS: no.
 * Entry: nothing. Exit: true: it never ends by itself.
 */
bool CutsceneShrinkTask(void)
{
    CutsceneShrinkStep();
    if ((rd8(cutscene_frame_count) & 7) == 0) {
        inc16(cutscene_layer1_scroll_y);
    }
    return true;
}

/*
 * @routine F0:6B9D CutsceneShrinkStep
 * WHAT IT DOES: Makes the picture smaller by one step of the scale.
 * HOW: Every other frame at first, every frame in the scene's step 3, two at once in step 4. Across and
 * down get the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkStep(void)
{
    enum { STEP_FASTER = 3, STEP_FASTEST = 4 };
    u8 step = rd8(cutscene_step);

    if (step == STEP_FASTEST) {
        inc16(mode7_scale_x);
        inc16(mode7_scale_x);
        inc16(mode7_scale_y);
        inc16(mode7_scale_y);
        return;
    }
    if (step == STEP_FASTER || (rd8(cutscene_frame_count) & 1) == 0) {
        inc16(mode7_scale_x);
        inc16(mode7_scale_y);
    }
}

/*
 * @routine F0:6BC3 CutsceneShrinkVariables
 * WHAT IT DOES: Sets the picture's starting place and scale.
 * HOW: Centre at 64 across and 32 down, scrolled 96 dots left and 64 up, scale 1 in both directions and no
 * slant.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkVariables(void)
{
    wr16(mode7_centre_x, 0x0040);
    wr16(mode7_centre_y, 0x0020);
    wr16(cutscene_layer1_scroll_x, 0xFFA0);
    wr16(cutscene_layer1_scroll_y, 0xFFC0);
    wr16(mode7_matrix_b, 0);
    wr16(mode7_matrix_c, 0);
    wr16(mode7_scale_x, 1);
    wr16(mode7_scale_y, 1);
}
