/* The ending's scenes: the program that runs them, and the steps they all share. */
#include "ff6.h"

/* The first steps of a scene; its own numbers follow. */
enum { STEP_END = 0x00, STEP_GONE = 0x01, STEP_LEAVE = 0xFF };

/*
 * @routine C3:C51C EndingSceneRun
 * WHAT IT DOES: Shows one scene of the ending, from a black screen to a black screen.
 * HOW: Sets the interrupt jumps, the window colours, the video registers and the tasks up, wipes
 * video memory, and sets 1356 bytes from $0600 on aside in bank $7F while the scene runs. All
 * registers are saved and put back.
 * WAITS: as the scene does.
 * Entry: the scene's first step at $0201. Exit: nothing.
 */
void EndingSceneRun(void)
{
    u8 scene;

    wr16(zero_word, 0);
    wr8(WMADDH, 0x7E);
    MenuSetInterruptJumps();
    MenuClearVariables();
    wr16(menu_all_hands_places, 0x012C);
    wr8(menu_shared_flag_2, 0);
    EndingAskNothing();
    EndingScreenOff();
    MenuScreenRegisters();
    MenuPadsSetup();
    MenuTasksClear();
    EndingClearVideo();
    EndingMemoryKeep();
    scene = rd8(menu_operand);
    wr8(menu_step, scene);
    EndingLoop();
    EndingMemoryPutBack();
    EndingScreenOff();
}

/*
 * @routine C3:C576 EndingScreenOff
 * WHAT IT DOES: Turns the screen, the interrupts and all transfers off.
 * HOW: Four registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingScreenOff(void)
{
    enum { BLANK = 0x8F };

    wr8(INIDISP, BLANK);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C3:C586 EndingAskNothing
 * WHAT IT DOES: Leaves nothing worth mention for the vertical blank to send.
 * HOW: Both requests become one byte from address 0; the first goes to the last word of video
 * memory, the second to word 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingAskNothing(void)
{
    enum { LAST_WORD = 0x7FFF };

    wr16(menu_send_second_to, 0);
    wr16(menu_send_second_from, 0);
    wr8(menu_send_second_from + 2, 0);
    wr16(menu_send_first_from, 0);
    wr8(menu_send_first_from + 2, 0);
    wr16(menu_send_second_size, 1);
    wr16(menu_send_first_size, 1);
    wr16(menu_send_first_to, LAST_WORD);
}

/*
 * @routine C3:C59F EndingAddToLayer1
 * WHAT IT DOES: Colour is added to the first layer alone.
 * HOW: One register.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingAddToLayer1(void)
{
    wr8(CGADSUB, 0x01);
}

/*
 * @routine C3:C5A5 EndingLoop
 * WHAT IT DOES: Runs a scene, frame by frame, until its step is $FF.
 * HOW: Each round does the step at $26 by a jump table, then all tasks, then waits.
 * WAITS: for a vertical blank each round.
 * Entry: the step at $26. Exit: nothing.
 */
void EndingLoop(void)
{
    for (;;) {
        u8 step = rd8(menu_step);
        u16 index = (u16)(step << 1);

        if (step == STEP_LEAVE) {
            return;
        }
        EndingStepTable(index, index);
        (void)MenuTasksRun();
        MenuWaitVblank();
    }
}

/*
 * @routine C3:C5BE EndingStepEnd
 * WHAT IT DOES: Step 0: waits for the scene's time to pass and lets the picture go dark.
 * HOW: The vertical blank counts $20 down. Then a task darkens the picture in 15 frames.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepEnd(void)
{
    enum { DARK_AFTER = 15, GROUP = 0 };

    if (rd16(menu_wait_frames) != 0) {
        return;
    }
    wr8(menu_step, STEP_GONE);
    wr16(menu_wait_frames, DARK_AFTER);
    (void)MenuTaskStart(GROUP, at_EndingDarkenTask);
}

/*
 * @routine C3:C5D4 EndingStepGone
 * WHAT IT DOES: Step 1: leaves the scene when the picture is dark.
 * HOW: Waits for the count at $20, then sets step $FF.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepGone(void)
{
    if (rd16(menu_wait_frames) == 0) {
        EndingStop();
    }
}

/*
 * @routine C3:C5DC EndingOtherLetterColours
 * WHAT IT DOES: Chooses the second pair of palettes that the credits' letters can come up in.
 * HOW: Sets $B4, which the letters' task looks at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingOtherLetterColours(void)
{
    wr8(menu_shared_flag_2, 1);
}

/*
 * @routine C3:C66C EndingLightenStart
 * WHAT IT DOES: Starts the task that lets the picture come up from the dark.
 * HOW: Task routine C3:D1CC, in group 0: a step of brightness each frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLightenStart(void)
{
    enum { GROUP = 0 };

    (void)MenuTaskStart(GROUP, at_EndingBrightenTask);
}

/*
 * @routine C3:C675 EndingShowNow
 * WHAT IT DOES: Shows a picture at once in place of letting it come up slowly.
 * HOW: Lowest brightness for one frame, then full brightness.
 * WAITS: for a vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EndingShowNow(void)
{
    enum { DARKEST = 1, FULL = 0x0F };

    wr8(menu_brightness, DARKEST);
    MenuWaitVblank();
    wr8(menu_brightness, FULL);
}

/*
 * @routine C3:C8A6 EndingStepWait
 * WHAT IT DOES: Step 3: waits for the count at $20, then sets step 0.
 * HOW: Step 0 finds the count at 0 as well and lets the picture go dark in the next frame.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EndingStepWait(void)
{
    if (rd16(menu_wait_frames) == 0) {
        wr8(menu_step, STEP_END);
    }
}
