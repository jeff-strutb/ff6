/* The lightning in the title's clouds: rows of colours that flash at odd times, and the bolts. */
#include "ff6.h"

/*
 * @routine F0:55C8 CutsceneLightningTask
 * WHAT IT DOES: The task that lets one row of the clouds' colours flash now and then.
 * HOW: Jumps by its state: start, flash, choose the next time. The row's address is at $3701 of the task.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true: it never ends by itself.
 */
bool CutsceneLightningTask(u16 state)
{
    return CutsceneLightningStateTable(state);
}

/*
 * @routine F0:55D2 CutsceneLightningStart
 * WHAT IT DOES: First frame of the lightning: 128 frames until the first flash.
 * HOW: Goes to the flash state and runs on into the preparation of the flash.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneLightningStart(void)
{
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr8(cutscene_task_wait + task, 0x80);
    return CutsceneLightningReady(task);
}

/*
 * @routine F0:55DC CutsceneLightningReady
 * WHAT IT DOES: Sets the flash's list of colours back to its first entry.
 * HOW: The list has an address and a number of frames for each entry, $FE at its end.
 * WAITS: no.
 * Entry: the task. Exit: true, to go on.
 */
bool CutsceneLightningReady(u16 task)
{
    enum { FLASH_LIST = VER(0x563E, 0x55F2) };

    wr16(cutscene_task_list + task, FLASH_LIST);
    CutscenePicturesBegin(task);
    return true;
}

/*
 * @routine F0:55EB CutsceneLightningStep
 * WHAT IT DOES: Waits for the flash's time, then plays it on the task's row of colours.
 * HOW: The frame before the flash the task of a bolt is started, and the flashes are counted in $36. Once
 * the list is at its end the next state is due, while the last entry is still put in.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneLightningStep(void)
{
    enum { LIST_END = 0xFE };
    u16 task = rd16(cutscene_task_now);
    u8 frames_left = rd8(cutscene_task_wait + task);

    if (frames_left == 0) {
        if (rd8(task_list_frames + task) == LIST_END) {
            inc8(cutscene_task_state + task);
        }
        CutscenePaletteFromList(rd16(cutscene_task_speed_x + 1 + task));
        return true;
    }
    if (frames_left == 1) {
        CutsceneTaskStart(2, at_CutsceneBoltTask);
        inc8(title_flash_count);
    }
    task = rd16(cutscene_task_now);
    dec8(cutscene_task_wait + task);
    return true;
}

/*
 * @routine F0:5620 CutsceneLightningAgain
 * WHAT IT DOES: Picks the time until the next flash, up to 255 frames, and goes back to waiting.
 * HOW: A byte of the random table as the count, and state 1.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneLightningAgain(void)
{
    u8 frames = LO(CutsceneRandom().a);
    u16 task = rd16(cutscene_task_now);

    wr8(cutscene_task_wait + task, frames);
    wr8(cutscene_task_state + task, 1);
    return CutsceneLightningReady(task);
}

/*
 * @routine F0:5630 CutsceneRandom
 * WHAT IT DOES: A random byte.
 * HOW: The random table in bank C0, at the frame count plus a number that goes up with each call.
 * WAITS: no.
 * Entry: nothing. Exit: the byte; the carry of that sum.
 */
struct r_a16_c CutsceneRandom(void)
{
    u8 place;
    bool c = false;

    inc8(cutscene_random_count);
    place = rd8(cutscene_frame_count);
    place = add8(place, rd8(cutscene_random_count), &c);
    return (struct r_a16_c){ rd8(random_table + place), c };
}

/*
 * @routine F0:56F9 CutsceneBoltTask
 * WHAT IT DOES: The task of one bolt of lightning, drawn with sprites in front of the clouds.
 * HOW: Jumps by its state: start, show.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneBoltTask(u16 state)
{
    return TitleLightningStateTable(state);
}

/*
 * @routine F0:5701 CutsceneBoltStart
 * WHAT IT DOES: First frame of a bolt: picks its shape and its place. One time in four there is none.
 * HOW: Three random bytes. The first chooses among three lists of pictures, of which two are the same; the
 * second is the place across, the third gives 16 to 143 lines down, and one more with the carry of the
 * random routine's sum. Runs on into the state that shows it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneBoltStart(void)
{
    enum { SHAPES = 0x03, HIGHEST = 0x10, SPREAD = 0x7F };
    u16 task = rd16(cutscene_task_now);
    u16 shape;
    struct r_a16_c random;

    inc8(cutscene_task_state + task);
    shape = CutsceneRandom().a & SHAPES;
    if (shape == 0) {
        return CutsceneBoltEnd();
    }
    shape = rd16(lightning_shapes + shape * 2);
    task = rd16(cutscene_task_now);
    wr16(cutscene_task_list + task, shape);
    wr8(cutscene_task_x + 1 + task, LO(CutsceneRandom().a));
    random = CutsceneRandom();
    wr8(cutscene_task_y + 1 + task, (u8)((random.a & SPREAD) + HIGHEST + random.c));
    CutscenePicturesBegin(rd16(cutscene_task_now));
    return CutsceneBoltShow();
}

/*
 * @routine F0:5736 CutsceneBoltShow
 * WHAT IT DOES: Draws the bolt for this frame; at the end of its pictures it is over.
 * HOW: The frame counter $FE is the mark at the end of the list.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneBoltShow(void)
{
    enum { LIST_END = 0xFE };
    u16 task = rd16(cutscene_task_now);

    if (rd8(task_list_frames + task) == LIST_END) {
        return CutsceneBoltEnd();
    }
    CutsceneTaskDraw();
    return true;
}

/*
 * @routine F0:5744 CutsceneBoltEnd
 * WHAT IT DOES: The end of a bolt: its task is over.
 * HOW: Hands false to the task list, which frees the slot.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool CutsceneBoltEnd(void)
{
    return false;
}
