/* ending_figures_tasks.c: tasks of the figures in the ending's cast scenes: hopping, walking, and coming one by one. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"
#include "menu/ending_scenes.h"

enum { BEGINS, RUNS };                  /* a task's states */

/*
 * @routine C3:E49F EndingGogoColoursTask
 * @routine C3:E4AB EndingGogoColoursWait
 * @routine C3:E4BA EndingGogoColoursIn
 * @routine C3:E4DF EndingGogoColoursOut
 * WHAT IT DOES: Task: lets the figure of Gogo's scene come out of the black after `counter` frames, and go back 60
 * frames later.
 */
bool EndingGogoColoursTask(MenuTask *task)
{
    enum { WAIT_IN, IN, WAIT_OUT, OUT };
    enum { SHOWN = 60, FRAMES_A_STEP = 1 };
    u16 *colours = &picture.colours[ENDING_COLOURS_FIGURES];

    switch (task->state) {
    case IN:
        MenuPaletteFadeStart(colours, ending_figures_colours[COLOURS_GOGO], FRAMES_A_STEP);
        task->counter = SHOWN;
        task->state = WAIT_OUT;
        return true;
    case OUT:
        MenuPaletteFadeStart(colours, ending_figures_black, FRAMES_A_STEP);
        return false;
    default:
        if (task->counter == 0) {
            task->state++;
        } else {
            task->counter--;
        }
        return true;
    }
}

/* Another list of pictures from its first on. */
static void show_list(MenuTask *task, u16 list)
{
    task->list = list;
    MenuPicturesBegin(task);
}

/*
 * @routine C3:EBD5 EndingSmallFigureSetWalking
 * WHAT IT DOES: Makes a small figure walk to the right, a quarter of a dot a frame.
 */
static void EndingSmallFigureSetWalking(MenuTask *task)
{
    task->state++;
    task->speed_across = 64;
    show_list(task, LIST_SMALL_WALKS);
}

/*
 * @routine C3:EB10 EndingSmallFigureBegin
 * WHAT IT DOES: First state in Mog's scene: the figure stands for 360 frames.
 */
static void EndingSmallFigureBegin(MenuTask *task)
{
    task->state = ENDING_SMALL_BEFORE_HOP;
    task->counter = 360;
    menu_task_place_y(task, 100);
    task->with_layer = true;
    show_list(task, LIST_SMALL_STANDS);
}

/*
 * @routine C3:EB35 EndingSmallFigureBeforeHop
 * WHAT IT DOES: Second state: when the time is over, takes the picture for the hop, which lasts 16 frames.
 */
static void EndingSmallFigureBeforeHop(MenuTask *task)
{
    if (task->counter == 0) {
        task->state = ENDING_SMALL_HOPS;
        task->counter = HOP_STEPS;
        show_list(task, LIST_SMALL_HOPS);
    }
    task->counter--;
}

/*
 * @routine C3:EB5E EndingSmallFigureHop
 * @routine C3:EBF0 EndingSmallFigureHopStep
 * WHAT IT DOES: Third state: the hop, up and down again, by a table of dots for each frame. It stands for 60 frames
 * then; the frame that finds the hop over still moves by the last step.
 */
static void EndingSmallFigureHop(MenuTask *task)
{
    enum { STANDS_AFTER = 60 };

    if (task->counter == 0) {
        task->state = ENDING_SMALL_BEFORE_WALK;
        task->counter = STANDS_AFTER;
    }
    task->counter--;
    menu_task_place_y(task, menu_task_y(task) + ending_hop_steps[task->who % HOP_STEPS]);
    task->who++;
}

/*
 * @routine C3:EB7B EndingSmallFigureBeforeWalk
 * WHAT IT DOES: Fourth state: when the time is over, the figure walks off, until the scene ends.
 */
static void EndingSmallFigureBeforeWalk(MenuTask *task)
{
    if (task->counter == 0) {
        EndingSmallFigureSetWalking(task);
    } else {
        task->counter--;
    }
}

/*
 * @routine C3:EB9C EndingSmallFigureWalkIn
 * WHAT IT DOES: Sixth state, the first in Umaro's scene: the figure begins to walk at once.
 */
static void EndingSmallFigureWalkIn(MenuTask *task)
{
    EndingSmallFigureSetWalking(task);
    menu_task_place_y(task, 112);
    task->with_layer = true;
}

/*
 * @routine C3:EBA9 EndingSmallFigureArrive
 * WHAT IT DOES: Seventh state: walks until the time is over, then stands in its own way until the scene ends.
 */
static void EndingSmallFigureArrive(MenuTask *task)
{
    if (task->counter == 0) {
        task->state = ENDING_SMALL_STANDS;
        task->speed_across = 0;
        show_list(task, task->own.figure.rest_list);
    } else {
        task->counter--;
    }
}

/*
 * @routine C3:EAFC EndingSmallFigureTask
 * @routine C3:EB97 EndingSmallFigureWalk
 * @routine C3:EBD0 EndingSmallFigureStand
 * WHAT IT DOES: Task: a small figure of Mog's or Umaro's scene. The first five states are for Mog's scene, the last
 * three for Umaro's.
 */
bool EndingSmallFigureTask(MenuTask *task)
{
    switch (task->state) {
    case ENDING_SMALL_BEGINS:
        EndingSmallFigureBegin(task);
        EndingSmallFigureBeforeHop(task);
        break;
    case ENDING_SMALL_BEFORE_HOP:
        EndingSmallFigureBeforeHop(task);
        break;
    case ENDING_SMALL_HOPS:
        EndingSmallFigureHop(task);
        break;
    case ENDING_SMALL_BEFORE_WALK:
        EndingSmallFigureBeforeWalk(task);
        break;
    case ENDING_SMALL_WALKS_IN:
        EndingSmallFigureWalkIn(task);
        EndingSmallFigureArrive(task);
        break;
    case ENDING_SMALL_ARRIVES:
        EndingSmallFigureArrive(task);
        break;
    default:                            /* walks or stands until the scene ends */
        break;
    }
    EndingDriftStep(task);
    return true;
}

/*
 * @routine C3:EC3F EndingRowFigureStart
 * @routine C3:EC50 EndingRelmFiguresBegin
 * @routine C3:EC67 EndingRelmFiguresRun
 * @routine C3:ECB6 EndingCyanFiguresBegin
 * @routine C3:ECCD EndingCyanFiguresRun
 * WHAT IT DOES: Puts figures into a scene in a row: the first after 360 frames, each other one 8 frames after the last
 * and 4 dots to its left. False when all are there.
 */
static bool row_of_figures(MenuTask *task, u16 list, u8 first_x, u8 y, u8 figures)
{
    enum { FIRST_AFTER = 360, BETWEEN = 8, APART = 4 };

    if (task->state == BEGINS) {
        task->state = RUNS;
        task->counter = FIRST_AFTER;
        task->who = 0;                  /* how many are there */
    }
    if (task->who == figures) {
        return false;
    }
    if (task->counter == 0) {
        MenuTask *figure = ending_sprite_start(TASKS_FIGURES, EndingPlayOnceTask, list);

        menu_task_place(figure, first_x - task->who * APART, y);
        task->who++;
        task->counter = BETWEEN;
    }
    task->counter--;
    return true;
}

/*
 * @routine C3:EC48 EndingRelmFiguresTask
 * WHAT IT DOES: Task: puts three figures into Relm's scene, one after another.
 */
bool EndingRelmFiguresTask(MenuTask *task)
{
    return row_of_figures(task, LIST_TERRA, 228, 104, 3);
}

/*
 * @routine C3:ECAE EndingCyanFiguresTask
 * WHAT IT DOES: Task: puts four figures into Cyan's scene, one after another.
 */
bool EndingCyanFiguresTask(MenuTask *task)
{
    return row_of_figures(task, LIST_CYAN_FIGURE, 200, 96, 4);
}

/*
 * @routine C3:ED14 EndingPlayOnceTask
 * @routine C3:ED1C EndingPlayOnceBegin
 * @routine C3:ED29 EndingPlayOnceRun
 * WHAT IT DOES: Task: a figure that goes along with the first layer, and is gone when its list has come to the picture
 * that would stay for good.
 */
bool EndingPlayOnceTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->state = RUNS;
        task->with_layer = true;
        MenuPicturesBegin(task);
    }
    if (task->frames_left == FRAMES_HOLD) {
        return false;
    }
    EndingDriftStep(task);
    return true;
}

/*
 * @routine C3:ED39 EndingEdgarFigureTask
 * @routine C3:ED41 EndingEdgarFigureBegin
 * @routine C3:ED6D EndingEdgarFigureRun
 * WHAT IT DOES: Task: the figure that comes into Edgar and Sabin's scene from the left, half a dot a frame, and stops
 * after 200 frames.
 */
bool EndingEdgarFigureTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->state = RUNS;
        task->speed_across = 128;
        task->counter = 200;
        menu_task_place(task, 16, 100);
        MenuPicturesBegin(task);
    }
    if (task->counter == 0) {
        task->speed_across = 0;
    } else {
        task->counter--;
    }
    EndingDriftStep(task);
    return true;
}
