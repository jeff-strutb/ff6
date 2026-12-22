/* The cutscene of the body that breaks in two: its run, its steps and its pictures. */
#include "ff6.h"

/* Rates and lengths are in frames. */
enum { FRAMES_BEFORE_DRIFT = 0x0168, FULL_BRIGHTNESS = 0x0F, FADE_FRAMES = 0x000F };

/* The two sprite palettes and the first background palette, as they lie in the colours to send. */
#define BACKGROUND_COLOURS 0x3000
#define HALVES_COLOURS 0x3180
#define BURST_COLOURS 0x31A0

/*
 * @routine F0:6CF2 CutsceneSplitScene
 * WHAT IT DOES: Shows the scene in which a large body breaks slowly in two while flashes burst out of it.
 * This is what the cutscene program's fourth entry leads to.
 * HOW: Sets up the program's memory and interrupts, loads the scene, runs it to its end and
 * turns the screen off. The original keeps the caller's registers, data bank and direct page.
 * WAITS: for the vertical blank, once for each frame of the scene.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSplitScene(void)
{
    CutsceneSetUpMachine();
    CutsceneSplitLoad();
    CutsceneSplitLoop();
    CutsceneScreenOff();
}

/*
 * @routine F0:6D0F CutsceneSplitLoad
 * WHAT IT DOES: Puts screen, variables, video memory and tasks in order and loads the scene's pictures.
 * HOW: The settings all cutscenes share, then this scene's own over them.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneSplitLoad(void)
{
    CutsceneScreenSetup();
    CutsceneSplitScreenSettings();
    CutsceneVariablesClear();
    CutsceneVideoClear();
    CutsceneTasksClear();
    CutsceneSplitGraphics();
}

/*
 * @routine F0:6D22 CutsceneSplitScreenSettings
 * WHAT IT DOES: This scene's own screen settings.
 * HOW: Sprites of 8 and 16 dots with their tiles at $6000; three layers and the sprites on the
 * main screen, the first layer on the subscreen; the sprites are mixed half and half with it.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneSplitScreenSettings(void)
{
    wr8(OBSEL, 0x03);
    wr8(CGWSEL, 0x82);
    wr8(CGADSUB, 0x50);
    wr8(TM, 0x17);
    wr8(TS, 0x01);
    wr8(COLDATA, 0xE0);
}

/*
 * @routine F0:6D47 CutsceneSplitLoop
 * WHAT IT DOES: The scene's main loop: one step, the tasks and a frame, until the steps are over;
 * then the picture fades out.
 * HOW: $19 is the step; its top bit ends the scene. The fade is a task, and the wait timer at
 * $15 gives it its 15 frames.
 * WAITS: for the vertical blank in every round.
 * Entry: the scene is loaded. Exit: nothing.
 */
void CutsceneSplitLoop(void)
{
    for (;;) {
        u8 step = rd8(cutscene_step);

        if ((step & 0x80) != 0) {
            break;
        }
        CutsceneSplitStepTable((u16)(step << 1), false);
        CutsceneTasksRun();
        CutsceneFrameWait();
    }
    wr16(cutscene_countdown, FADE_FRAMES);
    (void)CutsceneTaskStart(0, at_CutsceneFadeOutTask);
    while (rd16(cutscene_countdown) != 0) {
        CutsceneTasksRun();
        CutsceneFrameWait();
    }
}

/* Starts the task that shows one half: it stands still for a while, then drifts. */
static void start_half(u16 pictures, u16 speed_x, u16 speed_y, u8 x, u8 y)
{
    enum { GROUP = 2 };
    u16 half = CutsceneTaskStart(GROUP, at_CutsceneHalfTask).x;

    wr16(cutscene_task_list + half, pictures);
    wr16(cutscene_task_speed_y + half, speed_y);
    wr16(cutscene_task_speed_x + half, speed_x);
    wr16(cutscene_task_wait + half, FRAMES_BEFORE_DRIFT);
    wr8(cutscene_task_x + 1 + half, x);
    wr8(cutscene_task_y + 1 + half, y);
}

/*
 * @routine F0:6D7D CutsceneSplitOpen
 * WHAT IT DOES: The scene's first step: fades the colours in from black and puts the two halves up.
 * HOW: Three palettes are blackened and then faded to their own colours at a step each 4 frames. The
 * halves are tasks; after $168 frames one drifts up and to the right, the other down and to the
 * left, by 2 or 4 parts in 256 of a dot each frame. The timer is set for the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSplitOpen(void)
{
    enum { FADE_RATE = 4, STEP_FRAMES = 0x00B4, BLACK = VER(0x7465, 0x73F1) };

    wr8(cutscene_random_count, 0);
    wr8(cutscene_random_first, 0x80);
    CutscenePaletteCopy(BACKGROUND_COLOURS, BLACK);
    CutscenePaletteCopy(HALVES_COLOURS, BLACK);
    CutscenePaletteCopy(BURST_COLOURS, BLACK);
    (void)CutsceneFadeStart(FADE_RATE, BACKGROUND_COLOURS, VER(0x717D, 0x7109));
    (void)CutsceneFadeStart(FADE_RATE, HALVES_COLOURS, VER(0x71BD, 0x7149));
    (void)CutsceneFadeStart(FADE_RATE, BURST_COLOURS, VER(0x71DD, 0x7169));
    start_half(VER(0x707A, 0x7006), 0x0004, 0xFFFC, 0x72, 0x80);
    start_half(VER(0x70A6, 0x7032), 0xFFFE, 0x0004, 0x50, 0xA0);
    (void)inc8(cutscene_step);
    wr8(cutscene_brightness, FULL_BRIGHTNESS);
    wr16(cutscene_countdown, STEP_FRAMES);
}

/*
 * @routine F0:6EFD CutsceneHalfTask
 * WHAT IT DOES: The task of one half of the body.
 * HOW: Goes to the part for the task's state.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true: it never ends by itself.
 */
bool CutsceneHalfTask(u16 a)
{
    return SplitSceneHalfStateTable(a);
}

/*
 * @routine F0:6F05 CutsceneHalfBegin
 * WHAT IT DOES: A half's first call: starts its pictures and shows it.
 * HOW: Gives it $294 frames until it stops, the wait before the drift among them, so that it drifts for
 * 300. Runs on into the next part with A still 16 bits wide.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true, to go on.
 */
bool CutsceneHalfBegin(void)
{
    enum { FRAMES_UNTIL_REST = 0x0294 };
    u16 task = rd16(cutscene_task_now);

    (void)inc8(cutscene_task_state + task);
    CutscenePicturesBegin(task);
    wr16(cutscene_task_work + task, FRAMES_UNTIL_REST);
    return CutsceneHalfDrift_a16();
}

/* One frame of a half that has not come to rest: it waits, or once the wait is over it drifts. */
static void drift_half(u16 task)
{
    if (rd16(cutscene_task_wait + task) == 0) {
        u16 place = rd16(cutscene_task_x + task);

        wr16(cutscene_task_x + task, (u16)(place + rd16(cutscene_task_speed_x + task)));
        place = rd16(cutscene_task_y + task);
        wr16(cutscene_task_y + task, (u16)(place + rd16(cutscene_task_speed_y + task)));
    }
    (void)dec16(cutscene_task_work + task);
    if (rd16(cutscene_task_wait + task) != 0) {
        (void)dec16(cutscene_task_wait + task);
    }
}

/*
 * @routine F0:6F15 CutsceneHalfDrift
 * WHAT IT DOES: Shows a half: it stands still, then drifts slowly away from the other, then rests.
 * HOW: $3900 is the frames until it rests, $3600 those before it drifts. Places ($3300, $3400) and speeds
 * ($3700, $3800) are in parts of 256 of a dot. Come to with a 16-bit A, as from the first call, it does the
 * same: A is 8 bits wide again after a frame of waiting or drifting, and only a half at rest is
 * drawn with the wide A.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true, to go on.
 */
bool CutsceneHalfDrift(void)
{
    u16 task = rd16(cutscene_task_now);

    if (rd16(cutscene_task_work + task) != 0) {
        drift_half(task);
    }
    CutsceneTaskDraw();
    return true;
}

bool CutsceneHalfDrift_a16(void)
{
    u16 task = rd16(cutscene_task_now);

    if (rd16(cutscene_task_work + task) == 0) {
        CutsceneTaskDraw_a16();
        return true;
    }
    drift_half(task);
    CutsceneTaskDraw();
    return true;
}

/*
 * @routine F0:6E27 CutsceneSplitBurstsBegin
 * WHAT IT DOES: The second step: flashes burst out at random; when its time is over the crack
 * begins to run.
 * HOW: Once the timer is 0 it goes to the next step, gives that $438 frames and starts the
 * crack's task. The carry goes on into the random numbers.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: nothing.
 */
void CutsceneSplitBurstsBegin(bool c)
{
    enum { STEP_FRAMES = 0x0438 };

    if (rd16(cutscene_countdown) == 0) {
        (void)inc8(cutscene_step);
        wr16(cutscene_countdown, STEP_FRAMES);
        c = CutsceneTaskStart(0, at_CutsceneCrackTask).c;
    }
    c = CutsceneBurstAnywhere(c);
    CutsceneBurstOnCrack(c);
}

/*
 * @routine F0:6E41 CutsceneSplitDarken
 * WHAT IT DOES: The third step: the flashes go on; when its time is over all colours begin to fade to black.
 * HOW: Three fades at a step each 8 frames, and $B4 frames for the step after.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: nothing.
 */
void CutsceneSplitDarken(bool c)
{
    enum { FADE_RATE = 8, STEP_FRAMES = 0x00B4, BLACK = VER(0x7465, 0x73F1) };

    if (rd16(cutscene_countdown) == 0) {
        (void)inc8(cutscene_step);
        wr16(cutscene_countdown, STEP_FRAMES);
        (void)CutsceneFadeStart(FADE_RATE, BACKGROUND_COLOURS, BLACK);
        (void)CutsceneFadeStart(FADE_RATE, HALVES_COLOURS, BLACK);
        c = CutsceneFadeStart(FADE_RATE, BURST_COLOURS, BLACK);
    }
    c = CutsceneBurstAnywhere(c);
    CutsceneBurstOnCrack(c);
}

/*
 * @routine F0:6E74 CutsceneSplitLastBursts
 * WHAT IT DOES: The fourth step: the flashes go on while the colours fade.
 * HOW: Goes to the last step once the timer is 0.
 * WAITS: no.
 * Entry: carry as the caller has it. Exit: nothing.
 */
void CutsceneSplitLastBursts(bool c)
{
    if (rd16(cutscene_countdown) == 0) {
        (void)inc8(cutscene_step);
    }
    c = CutsceneBurstAnywhere(c);
    CutsceneBurstOnCrack(c);
}

/*
 * @routine F0:6E81 CutsceneSplitEnd
 * WHAT IT DOES: The last step: ends the scene.
 * HOW: Sets the step's top bit and clears the byte at $0200.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneSplitEnd(void)
{
    enum { SCENE_OVER = 0xFF };

    wr8(cutscene_step, SCENE_OVER);
    wr8(menu_request, 0);
}

/* Sends a piece of the unpacked block in bank $7F to video memory as it is. */
static void send_unpacked(u16 from, u16 bytes, u16 to)
{
    wr16(cutscene_source, from);
    wr8(cutscene_source + 2, 0x7F);
    wr8(cutscene_scratch_4, 0);
    wr8(cutscene_scratch_4 + 1, 0);
    wr16(cutscene_target, bytes);
    CutsceneVideoCopy(to);
}

/*
 * @routine F0:6FFB CutsceneSplitGraphics
 * WHAT IT DOES: Unpacks the scene's graphics and sends them to video memory.
 * HOW: The block at EC:E900 goes to $7F:0000. It holds the background's tiles for $3000, its map
 * for $0000 and the sprites' tiles for $6000.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneSplitGraphics(void)
{
    enum { PACKED = 0xECE900, UNPACKED = 0x7F0000 };

    wr16(cutscene_unpack_from, PTR(PACKED));
    wr8(cutscene_unpack_from + 2, BANK(PACKED));
    wr16(cutscene_unpack_to, PTR(UNPACKED));
    wr8(cutscene_unpack_to + 2, BANK(UNPACKED));
    (void)BattleGfxUnpack();
    send_unpacked(0x0000, 0x0FE0, 0x3000);
    send_unpacked(0x0FE0, 0x0700, 0x0000);
    send_unpacked(0x16E0, 0x0DE0, 0x6000);
}
