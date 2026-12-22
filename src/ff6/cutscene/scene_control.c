/* The cutscene program's four entries, the loop each scene runs in, and the fade out that ends them. */
#include "ff6.h"

/*
 * Each scene is a list of steps. $19 is the step now, its top bit ends the scene, and $15 counts down
 * a frame at a time for the steps that wait. Beside the steps run up to 128 small tasks, two bytes
 * each in the tables at $3200 to $3C00, whose number is in $1D while they are at work.
 */
enum {
    LAST_STEP_DONE = 0x80, /* top bit of the step */
    BUTTON_A = 0x80,
    FADE_FRAMES = 15
};

/* The step to run this frame, as its place in the scene's table. False once the last step is done. */
static bool step_due(u16 *index)
{
    u8 step = rd8(cutscene_step);

    *index = (u8)(step << 1);
    return (step & LAST_STEP_DONE) == 0;
}

/* The A button cuts a scene short, which is noted for the event that started it. */
static bool cut_short(void)
{
    if ((rd8(cutscene_pad_pressed) & BUTTON_A) == 0) {
        return false;
    }
    wr8(menu_request, 0xFF);
    return true;
}

/* One frame of the scene: every task, then the vertical blank. */
static void run_frame(void)
{
    CutsceneTasksRun();
    CutsceneFrameWait();
}

/* Darkens the screen over 15 frames while the tasks go on. */
static void fade_out(void)
{
    wr16(cutscene_countdown, FADE_FRAMES);
    CutsceneTaskStart(0, at_CutsceneFadeOutTask);
    while (rd16(cutscene_countdown) != 0) {
        run_frame();
    }
}

/*
 * @routine F0:5000 CutsceneEntryFirst
 * WHAT IT DOES: Door to the title scene.
 * HOW: A jump, so that the address does not depend on what follows.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneEntryFirst(void)
{
    CutsceneTitleRun();
}

/*
 * @routine F0:5003 CutsceneEntrySecond
 * WHAT IT DOES: Door to the march with the credits.
 * HOW: A jump.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneEntrySecond(void)
{
    CutsceneMarchRun();
}

/*
 * @routine F0:5006 CutsceneEntryThird
 * WHAT IT DOES: Door to the scene with the shrinking picture.
 * HOW: A jump.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneEntryThird(void)
{
    CutsceneShrinkRun();
}

/*
 * @routine F0:5009 CutsceneEntryFourth
 * WHAT IT DOES: Door to the program's fourth scene.
 * HOW: A jump.
 * WAITS: as the scene does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneEntryFourth(void)
{
    CutsceneSplitScene();
}

/*
 * @routine F0:500C CutsceneTitleRun
 * WHAT IT DOES: The whole title scene, from the empty screen to the sound's stop.
 * HOW: Puts the machine in order, runs the steps, stops the sound and leaves the screen off. The US
 * version shows a page of its own before the title. The registers, the data bank and the direct page are
 * saved and put back.
 * WAITS: as the steps do.
 * Entry: nothing. Exit: $0200 is $FF if the A button ended the scene, 0 if it ran to its end.
 */
void CutsceneTitleRun(void)
{
    CutsceneSetUpMachine();
    CutsceneTitleSetUp();
#if !JP
    CutsceneNoticeLoop();
#endif
    CutsceneTitleLoop();
    CutsceneStopSound();
    CutsceneScreenOff();
}

/*
 * @routine F0:502F CutsceneSetUpMachine
 * WHAT IT DOES: Puts the machine in the state the cutscene program counts on.
 * HOW: Data bank $7E, direct page 0, the zero word at $00 and the interrupt jumps.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSetUpMachine(void)
{
    wr16(zero_word, 0);
    CutsceneSetInterrupts();
}

/*
 * @routine F0:5043 CutsceneStopSound
 * WHAT IT DOES: Stops the music and the effects.
 * HOW: Command $F0 to the sound program.
 * WAITS: as the sound request does.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneStopSound(void)
{
    enum { STOP_EVERYTHING = 0xF0 };

    wr8(sound_command, STOP_EVERYTHING);
    SoundDoorRequest();
}

/*
 * @routine F0:504E CutsceneScreenOff
 * WHAT IT DOES: Turns the screen, the interrupts and all block transfers off.
 * HOW: Forced blank first, then the three enable registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneScreenOff(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine F0:5062 CutsceneSetInterrupts
 * WHAT IT DOES: Leads the two interrupts to the cutscene program's own handlers.
 * HOW: Writes a long jump for each into work RAM, where the cartridge's vectors point: the vertical
 * blank at $1500, the other at $1504.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSetInterrupts(void)
{
    enum { LONG_JUMP = 0x5C, PROGRAM_BANK = 0x7E };

    wr8(vblank_jump, LONG_JUMP);
    wr8(timer_jump, LONG_JUMP);
    wr16(vblank_jump + 1, at_CutsceneVblankInterrupt);
    wr16(timer_jump + 1, at_CutsceneEmptyInterrupt);
    wr8(vblank_jump + 3, PROGRAM_BANK);
    wr8(timer_jump + 3, PROGRAM_BANK);
}

/*
 * @routine F0:50A8 CutsceneTitleLoop
 * WHAT IT DOES: Runs the title scene's steps, a step's routine each frame, and fades out after them.
 * HOW: The step routine comes from a table by $19. The A button leaves the loop at once and is noted in
 * $0200. The fade out is a task that runs for 15 frames.
 * WAITS: for the vertical blank, each frame.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneTitleLoop(void)
{
    u16 index;

    while (step_due(&index)) {
        CutsceneTitleStepTable(index);
        if (cut_short()) {
            break;
        }
        run_frame();
    }
    fade_out();
}

#if !JP
/*
 * @routine F0:50F7 CutsceneNoticeLoop
 * WHAT IT DOES: Shows the page the US version has before its title, fades it out and starts over for the
 * title.
 * HOW: The same kind of loop as the title's, with a table of its own and no button to leave it. Then the
 * step and the scroll go back to 0, the tasks are cleared and the screen goes off.
 * WAITS: for the vertical blank, each frame.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneNoticeLoop(void)
{
    u16 index;

    while (step_due(&index)) {
        CutsceneNoticeStepTable(index);
        run_frame();
    }
    fade_out();
    wr8(cutscene_step, 0);
    wr16(cutscene_layer1_scroll_x, 0);
    wr16(cutscene_layer1_scroll_y, 0);
    CutsceneTasksClear();
    CutsceneScreenOff();
}
#endif

/*
 * @routine F0:55A0 CutsceneFadeOutTask
 * WHAT IT DOES: The task that darkens the screen at a scene's end.
 * HOW: Jumps by its state.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneFadeOutTask(u16 state)
{
    return CutsceneFadeOutStateTable(state);
}

/*
 * @routine F0:55A8 CutsceneFadeOutStart
 * WHAT IT DOES: First frame of the fade out: starts from full brightness.
 * HOW: Goes to the next state and runs on into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: as the next state.
 */
bool CutsceneFadeOutStart(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(cutscene_task_x + 1 + task, 0x0F);
    return CutsceneFadeOutStep();
}

/*
 * @routine F0:55B2 CutsceneFadeOutStep
 * WHAT IT DOES: Lowers the brightness by one each frame, and blanks the screen when the time is up.
 * HOW: $32 is what the vertical blank gives the brightness register; $80 there is forced blank. The task
 * ends when the scene's countdown reaches 0.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneFadeOutStep(void)
{
    u16 task;

    if (rd16(cutscene_countdown) == 0) {
        wr8(cutscene_brightness, 0x80);
        return false;
    }
    task = rd16(cutscene_task_now);
    wr8(cutscene_brightness, rd8(cutscene_task_x + 1 + task));
    dec8(cutscene_task_x + 1 + task);
    return true;
}

/*
 * @routine F0:57F3 CutsceneMarchRun
 * WHAT IT DOES: The whole march with the credits, from the empty screen to the sound's stop.
 * HOW: As the title scene, with its own preparation and steps.
 * WAITS: as the steps do.
 * Entry: nothing. Exit: $0200 is $FF if the A button ended the scene, 0 if it ran to its end.
 */
void CutsceneMarchRun(void)
{
    CutsceneSetUpMachine();
    CutsceneMarchSetUp();
    CutsceneMarchLoop();
    CutsceneStopSound();
    CutsceneScreenOff();
}

/*
 * @routine F0:5872 CutsceneMarchLoop
 * WHAT IT DOES: Runs the march's steps, a step's routine each frame, and fades out after them.
 * HOW: As the title's loop; the last thing is a call to the world map code in bank EE, which drew the
 * ground, to close down.
 * WAITS: for the vertical blank, each frame.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneMarchLoop(void)
{
    u16 index;

    while (step_due(&index)) {
        CutsceneMarchStepTable(index);
        if (cut_short()) {
            break;
        }
        run_frame();
    }
    fade_out();
    WorldDoorLowMemoryBack();
}

/*
 * @routine F0:69C4 CutsceneShrinkRun
 * WHAT IT DOES: The whole scene with the shrinking picture.
 * HOW: As the title scene, but the sound is left as it is.
 * WAITS: as the steps do.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkRun(void)
{
    CutsceneSetUpMachine();
    CutsceneShrinkSetUp();
    CutsceneShrinkLoop();
    CutsceneScreenOff();
}

/*
 * @routine F0:6A10 CutsceneShrinkLoop
 * WHAT IT DOES: Runs the steps of the scene with the shrinking picture and fades out after them.
 * HOW: As the title's loop, but no button leaves it.
 * WAITS: for the vertical blank, each frame.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkLoop(void)
{
    u16 index;

    while (step_due(&index)) {
        CutsceneShrinkStepTable(index);
        run_frame();
    }
    fade_out();
}
