/* What moves a whole scene of the ending: the slow drift of the first layer, and the mosaic. */
#include "ff6.h"

/*
 * @routine C3:DFED EndingSceneDriftStart
 * WHAT IT DOES: Starts the task that lets the first layer drift for a time.
 * HOW: A task in group 0; the time goes to its slot by way of $F3.
 * WAITS: no.
 * Entry: Y is the number of frames. Exit: nothing.
 */
void EndingSceneDriftStart(u16 y)
{
    u16 task;

    wr16(menu_scratch_word_2, y);
    task = MenuTaskStart(0, at_EndingSceneDriftTask).x;
    wr16(menu_task_counter + task, rd16(menu_scratch_word_2));
}

/*
 * @routine C3:E002 EndingSceneDriftTask
 * WHAT IT DOES: Task: moves the first layer by one dot every fourth frame.
 * HOW: Counts the place across at $35 up when the low two bits of the blank count are 0.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingSceneDriftTask(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        return false;
    }
    (void)dec16(menu_task_counter + task);
    if ((rd8(menu_blank_count) & 3) == 0) {
        (void)inc16(menu_layer1_across);
    }
    return true;
}

/*
 * @routine C3:E839 EndingSceneDriftWhole
 * WHAT IT DOES: Lets the first layer drift for 1,200 frames: through the whole scene.
 * HOW: 300 dots in all.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDriftWhole(void)
{
    EndingSceneDriftStart(1200);
}

/*
 * @routine C3:E83F EndingSceneDriftIn
 * WHAT IT DOES: Lets the first layer drift for 312 frames, at the opening of a scene.
 * HOW: 78 dots in all.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDriftIn(void)
{
    EndingSceneDriftStart(312);
}

/*
 * @routine C3:E845 EndingSceneDriftOut
 * WHAT IT DOES: Lets the first layer drift for 180 frames, while a scene fades out.
 * HOW: 45 dots in all.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDriftOut(void)
{
    EndingSceneDriftStart(180);
}

/*
 * @routine C3:E84B EndingMosaicStart
 * WHAT IT DOES: Starts the task that turns the picture into ever larger blocks.
 * HOW: A task in group 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMosaicStart(void)
{
    (void)MenuTaskStart(0, at_EndingMosaicTask);
}

/*
 * @routine C3:E852 EndingMosaicTask
 * WHAT IT DOES: Task: the growing mosaic.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool EndingMosaicTask(u16 a)
{
    return EndingMosaicStateTable(a);
}

/*
 * @routine C3:E85A EndingMosaicBegin
 * WHAT IT DOES: First state: blocks of one dot, and the first step at once.
 * HOW: The size, in the upper half of a byte, is kept at $33CA, the pause at $3349.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMosaicBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_across + task, 0);
    wr8(menu_task_counter + task, 0);
    return EndingMosaicRun();
}

/*
 * @routine C3:E865 EndingMosaicRun
 * WHAT IT DOES: Second state: makes the blocks one dot larger every 17 frames.
 * HOW: $B5 is what the vertical blank gives the mosaic register: the size with all four layers.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingMosaicRun(void)
{
    enum { ALL_LAYERS = 0x0F, ONE_SIZE = 0x10, PAUSE = 16 };
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_counter + task) != 0) {
        (void)dec8(menu_task_counter + task);
        return true;
    }
    wr8(menu_mosaic, rd8(menu_task_across + task) | ALL_LAYERS);
    task = rd16(menu_task_slot);
    wr8(menu_task_across + task, (u8)(rd8(menu_task_across + task) + ONE_SIZE));
    wr8(menu_task_counter + task, PAUSE);
    return true;
}

/*
 * @routine C3:E88A EndingSceneDriftStep
 * WHAT IT DOES: Moves the first layer by one dot every fourth frame; nothing calls it.
 * HOW: The same step as in the drifting task.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSceneDriftStep(void)
{
    if ((rd8(menu_blank_count) & 3) == 0) {
        (void)inc16(menu_layer1_across);
    }
}
