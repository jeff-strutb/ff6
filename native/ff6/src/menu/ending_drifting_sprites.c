/* ending_drifting_sprites.c: sprites of the ending that drift at a steady speed, and the full cast names that rise. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"

enum { BEGINS, RUNS };                  /* a task's states */

/* Starts one of the sprites of this part: it stands still, not tied to layer 1, with its own list of pictures. */
MenuTask *ending_sprite_start(u8 group, MenuTaskRoutine *run, u16 list)
{
    MenuTask *task = MenuTaskStart(group, run);

    task->across = 0;
    task->down = 0;
    task->speed_across = 0;
    task->speed_down = 0;
    task->with_layer = false;
    task->turned = false;
    task->pictures = &ending_figures_pictures;
    task->list = list;
    return task;
}

/*
 * @routine C3:DEC0 EndingDriftStep
 * WHAT IT DOES: Moves a task's sprite by its speed and draws it.
 */
void EndingDriftStep(MenuTask *task)
{
    menu_task_move(task);
    MenuTaskDraw(task);
}

/*
 * @routine C3:DE84 EndingDriftTimedTask
 * @routine C3:DE8C EndingDriftTimedBegin
 * @routine C3:DE94 EndingDriftTimedRun
 * WHAT IT DOES: Task: a sprite that drifts until its count of frames is used up.
 */
bool EndingDriftTimedTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->state = RUNS;
        MenuPicturesBegin(task);
    }
    if (task->counter == 0) {
        return false;
    }
    EndingDriftStep(task);
    task->counter--;
    return true;
}

/*
 * @routine C3:DEAB EndingDriftTask
 * @routine C3:DEB3 EndingDriftBegin
 * @routine C3:DEBB EndingDriftRun
 * WHAT IT DOES: Task: a sprite that drifts for as long as the scene lasts.
 */
bool EndingDriftTask(MenuTask *task)
{
    if (task->state == ENDING_DRIFT_BEGINS) {
        task->state = ENDING_DRIFT_RUNS;
        MenuPicturesBegin(task);
    }
    EndingDriftStep(task);
    return true;
}

/*
 * @routine C3:DF4B EndingFullNameCount
 * WHAT IT DOES: Counts a frame of a name's part; when none are left the next state follows.
 */
static void EndingFullNameCount(MenuTask *task)
{
    if (task->counter == 0) {
        task->state++;
    } else {
        task->counter--;
    }
}

/*
 * @routine C3:DF32 EndingFullNameSetPart
 * WHAT IT DOES: Sets the speed and the length of a name's next part, and goes to the state in which it lasts.
 */
static void EndingFullNameSetPart(MenuTask *task, u16 frames, s16 speed_down)
{
    task->speed_down = speed_down;
    task->counter = frames;
    task->state++;
}

/*
 * @routine C3:DEDD EndingFullNameTask
 * @routine C3:DEFD EndingFullNameEnd
 * @routine C3:DEFF EndingFullNameBegin
 * @routine C3:DF13 EndingFullNameRun
 * @routine C3:DF1B EndingFullNameRise
 * @routine C3:DF23 EndingFullNameStand
 * @routine C3:DF2A EndingFullNameLeave
 * WHAT IT DOES: Task: one word of a cast member's full name. It waits below, in black, for ending_full_name_wait
 * frames, rises for 150, a quarter of a dot in each, stands for 240, rises for 300 more, and is gone. With
 * ending_names_end it goes at once.
 */
bool EndingFullNameTask(MenuTask *task)
{
    enum { WAIT, WAITS, RISE, RISES, STAND, STANDS, LEAVE, LEAVES, GONE };
    enum { UP = -64 };

    if (ending_names_end) {
        return false;
    }
    switch (task->state) {
    case WAIT:
        EndingFullNameSetPart(task, ending_full_name_wait, 0);
        MenuPicturesBegin(task);
        break;
    case RISE:
        EndingFullNameSetPart(task, 150, UP);
        break;
    case STAND:
        EndingFullNameSetPart(task, 240, 0);
        break;
    case LEAVE:
        EndingFullNameSetPart(task, 300, UP);
        break;
    case GONE:
        return false;
    default:                            /* the part lasts */
        break;
    }
    EndingFullNameCount(task);
    EndingDriftStep(task);
    return true;
}
