/* ending_scene_drift.c: what moves a whole scene of the ending: the slow drift of the first layer, and the mosaic. */
#include "menu/ending_figures.h"

/*
 * @routine C3:E002 EndingSceneDriftTask
 * WHAT IT DOES: Task: moves the first layer by one dot every fourth frame, for a number of frames.
 */
static bool EndingSceneDriftTask(MenuTask *task)
{
    if (task->counter == 0) {
        return false;
    }
    task->counter--;
    if (menu_blank_count % 4 == 0) {
        picture.layer[LAYER_1].scroll_x++;
    }
    return true;
}

/*
 * @routine C3:DFED EndingSceneDriftStart
 * WHAT IT DOES: Lets the first layer drift for so many frames.
 */
static void EndingSceneDriftStart(u16 frames)
{
    MenuTaskStart(TASKS_FRONT, EndingSceneDriftTask)->counter = frames;
}

/*
 * @routine C3:E839 EndingSceneDriftWhole
 * WHAT IT DOES: Lets the first layer drift through the whole scene: 300 dots.
 */
void EndingSceneDriftWhole(void)
{
    EndingSceneDriftStart(1200);
}

/*
 * @routine C3:E83F EndingSceneDriftIn
 * WHAT IT DOES: Lets the first layer drift at the opening of a scene: 78 dots.
 */
void EndingSceneDriftIn(void)
{
    EndingSceneDriftStart(312);
}

/*
 * @routine C3:E845 EndingSceneDriftOut
 * WHAT IT DOES: Lets the first layer drift while a scene fades out: 45 dots.
 */
void EndingSceneDriftOut(void)
{
    EndingSceneDriftStart(180);
}

/*
 * @routine C3:E852 EndingMosaicTask
 * @routine C3:E85A EndingMosaicBegin
 * @routine C3:E865 EndingMosaicRun
 * WHAT IT DOES: Task: turns the picture into ever larger blocks, from one dot on and one dot larger every 17 frames.
 */
static bool EndingMosaicTask(MenuTask *task)
{
    enum { BEGINS, RUNS };
    enum { MOSAIC_DOTS };               /* in own.values: the size less one */
    enum { PAUSE = 16, SIZES = 16 };

    if (task->state == BEGINS) {
        task->state = RUNS;
        task->own.values[MOSAIC_DOTS] = 0;
        task->counter = 0;
    }
    if (task->counter != 0) {
        task->counter--;
        return true;
    }
    for (unsigned layer = LAYER_1; layer < LAYERS; layer++) {
        picture.layer[layer].mosaic = (u8)(task->own.values[MOSAIC_DOTS] + 1);
    }
    task->own.values[MOSAIC_DOTS] = (task->own.values[MOSAIC_DOTS] + 1) % SIZES;
    task->counter = PAUSE;
    return true;
}

/*
 * @routine C3:E84B EndingMosaicStart
 * WHAT IT DOES: Starts the growing mosaic.
 */
void EndingMosaicStart(void)
{
    (void)MenuTaskStart(TASKS_FRONT, EndingMosaicTask);
}
