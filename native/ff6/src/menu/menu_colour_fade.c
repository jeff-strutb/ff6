/* menu_colour_fade.c: palettes of sixteen colours, copied at once or faded into others by a task. */
#include <string.h>

#include "menu/menu_core.h"

enum { COLOURS = 16 };

/*
 * @routine C3:0F8E MenuPaletteCopy
 * WHAT IT DOES: Copies sixteen colours at once.
 */
void MenuPaletteCopy(u16 *colours, const u16 *from)
{
    memcpy(colours, from, COLOURS * sizeof *from);
}

/* One part of a colour, five bits from `shift` on, a step towards its goal. Down it goes at once, up only when the
   steps left are no more than the way to go. */
static u16 step_part(u16 colour, u16 goal, unsigned shift, u16 steps_left)
{
    enum { MOST = 31 };
    unsigned now = colour >> shift & MOST;
    unsigned to = goal >> shift & MOST;

    if (to < now) {
        now--;
    } else if (to > now && to - now >= steps_left) {
        now++;
    }
    return (u16)(now << shift);
}

/*
 * @routine C3:1051 MenuColourStep
 * WHAT IT DOES: Moves one colour a step towards another, red, green and blue each by itself.
 */
static u16 MenuColourStep(u16 colour, u16 goal, u16 steps_left)
{
    return step_part(colour, goal, 0, steps_left) | step_part(colour, goal, 5, steps_left)
        | step_part(colour, goal, 10, steps_left);
}

/*
 * @routine C3:1037 MenuPaletteFadeStep
 * WHAT IT DOES: Moves sixteen colours one step towards sixteen others.
 */
static void MenuPaletteFadeStep(u16 *colours, const u16 *goal, u16 steps_left)
{
    for (unsigned i = 0; i < COLOURS; i++) {
        colours[i] = MenuColourStep(colours[i], goal[i], steps_left);
    }
}

/*
 * @routine C3:0FDD MenuPaletteFadeTask
 * @routine C3:0FE5 MenuPaletteFadeBegin
 * @routine C3:0FF6 MenuPaletteFadeRun
 * WHAT IT DOES: Task: fades one palette into another, a step each time its pause is over. The first frame only makes
 * ready.
 */
static bool MenuPaletteFadeTask(MenuTask *task)
{
    enum { BEGINS, RUNS };
    enum { STEPS = 31 };

    if (task->state == BEGINS) {
        task->counter = STEPS;
        task->state = RUNS;
        return true;
    }
    if (task->own.fade.pause == 0) {
        task->own.fade.pause = task->own.fade.every;
        MenuPaletteFadeStep(task->own.fade.colours, task->own.fade.goal, task->counter);
        task->counter--;
        if (task->counter == 0) {
            return false;
        }
    }
    task->own.fade.pause--;
    return true;
}

/*
 * @routine C3:0FAA MenuPaletteFadeStart
 * WHAT IT DOES: Starts a task that fades sixteen colours into sixteen others.
 */
void MenuPaletteFadeStart(u16 *colours, const u16 *goal, u8 every)
{
    MenuTask *task = MenuTaskStart(TASKS_FRONT, MenuPaletteFadeTask);

    task->own.fade.colours = colours;
    task->own.fade.goal = goal;
    task->own.fade.every = every;
    task->own.fade.pause = 0;
}
