/* cutscene_colours.c: rows of colours in the cutscenes: setting one, and fading one into another as a task. */
#include <string.h>

#include "cutscene/scenes.h"

/*
 * @routine F0:7324 CutscenePaletteCopy
 * WHAT IT DOES: Gives a row the 16 colours of a palette.
 */
void CutscenePaletteCopy(u8 row, CutscenePalette palette)
{
    memcpy(&picture.colours[row * SCENE_COLOURS], cutscene_palettes[palette], sizeof cutscene_palettes[palette]);
}

/* One of the three parts of a colour, a shade nearer to its goal: 0 to 31 both. */
static u8 fade_part(u8 now, u8 goal, u8 steps_left)
{
    if (goal < now) {
        return (u8)(now - 1);
    }
    if (goal > now && goal - now >= steps_left) {
        return (u8)(now + 1);
    }
    return now;
}

/*
 * @routine F0:73C2 CutsceneFadeColour
 * WHAT IT DOES: Gives a colour a step nearer to its goal.
 * HOW: Red, green and blue by themselves. A part that must fall falls by one at once; one that must rise waits until
 * the way left is as long as the steps left, so that it arrives with the last step.
 */
static u16 CutsceneFadeColour(u16 now, u16 goal, u8 steps_left)
{
    u8 red = fade_part(now & 31, goal & 31, steps_left);
    u8 green = fade_part(now >> 5 & 31, goal >> 5 & 31, steps_left);
    u8 blue = fade_part(now >> 10 & 31, goal >> 10 & 31, steps_left);

    return (u16)(red | green << 5 | blue << 10);
}

/*
 * @routine F0:735A CutsceneFadeTask
 * @routine F0:7362 CutsceneFadeBegin
 * @routine F0:7371 CutsceneFadeRun
 * @routine F0:73A8 CutsceneFadePalette
 * WHAT IT DOES: The task that fades a row: in its first frame nothing, then 31 steps, one each time its frames are
 * over.
 */
static bool CutsceneFadeTask(SceneTask *task)
{
    enum { FADE_STEPS = 31 };

    if (task->state == 0) {
        task->state = 1;
        task->own.fade.steps_left = FADE_STEPS;
        return true;
    }
    if (task->wait == 0) {
        task->wait = task->own.fade.wait_each;
        for (unsigned i = 0; i < SCENE_COLOURS; i++) {
            task->own.fade.colours[i] =
                CutsceneFadeColour(task->own.fade.colours[i], task->own.fade.goal[i], task->own.fade.steps_left);
        }
        task->own.fade.steps_left--;
        if (task->own.fade.steps_left == 0) {
            return false;
        }
    }
    task->wait--;
    return true;
}

/*
 * @routine F0:733A CutsceneFadeStart
 * WHAT IT DOES: Starts a task that fades a row of colours into a palette, a shade every `wait_each` frames.
 */
void CutsceneFadeStart(u8 wait_each, u8 row, CutscenePalette goal)
{
    SceneTask *task = CutsceneTaskStart(GROUP_FRONT, CutsceneFadeTask);

    task->own.fade.wait_each = wait_each;
    task->own.fade.colours = &picture.colours[row * SCENE_COLOURS];
    task->own.fade.goal = cutscene_palettes[goal];
}
