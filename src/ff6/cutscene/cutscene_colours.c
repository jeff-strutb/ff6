/* Palettes of the cutscenes: copying one, and fading one into another as a task. */
#include "ff6.h"

enum { PALETTE_BYTES = 0x20, PALETTE_COLOURS = 0x10 };

/*
 * @routine F0:7324 CutscenePaletteCopy
 * WHAT IT DOES: Copies a palette of 16 colours inside bank $7E.
 * HOW: Through the pointers at $EB (from) and $E7 (to).
 * WAITS: no.
 * Entry: X is where it goes, Y where it is. Exit: nothing.
 */
void CutscenePaletteCopy(u16 x, u16 y)
{
    u16 i;

    wr16(cutscene_source, x);
    wr16(cutscene_target, y);
    i = rd16(zero_word);
    do {
        u16 colour = rd16(AT(0x7E, rd16(cutscene_target)) + i);

        wr16(AT(0x7E, rd16(cutscene_source)) + i, colour);
        i = (u16)(i + 2);
    } while (i != PALETTE_BYTES);
}

/*
 * @routine F0:733A CutsceneFadeStart
 * WHAT IT DOES: Starts a task that fades a palette into another.
 * HOW: The task keeps the palette's address at $3300, that of the colours to reach at $3400 and the
 * rate at $3901.
 * WAITS: no, unless every task slot is taken: see CutsceneTaskFindSlot.
 * Entry: A is the frames for each step, X the palette, Y the colours to reach. Exit: carry as the start
 * of the task leaves it.
 */
bool CutsceneFadeStart(u8 a, u16 x, u16 y)
{
    struct r_x16_c task;

    wr16(cutscene_source, x);
    wr16(cutscene_target, y);
    task = CutsceneTaskStart(0, at_CutsceneFadeTask);
    wr8(cutscene_task_work + 1 + task.x, a);
    wr16(cutscene_task_x + task.x, rd16(cutscene_source));
    wr16(cutscene_task_y + task.x, rd16(cutscene_target));
    return task.c;
}

/*
 * @routine F0:735A CutsceneFadeTask
 * WHAT IT DOES: The task that fades a palette.
 * HOW: Goes to the part for the task's state.
 * WAITS: no.
 * Entry: A is twice the task's state. Exit: true to go on, false when it is over.
 */
bool CutsceneFadeTask(u16 a)
{
    return CutsceneFadeStateTable(a);
}

/*
 * @routine F0:7362 CutsceneFadeBegin
 * WHAT IT DOES: The fade's first call: 31 steps are to be done.
 * HOW: Sets the count at $3600 as a word and counts the state up.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true, to go on.
 */
bool CutsceneFadeBegin(void)
{
    enum { FADE_STEPS = 0x1F };
    u16 task = rd16(cutscene_task_now);

    wr8(cutscene_task_wait + task, FADE_STEPS);
    wr8(cutscene_task_wait + 1 + task, 0);
    (void)inc8(cutscene_task_state + task);
    return true;
}

/*
 * @routine F0:7371 CutsceneFadeRun
 * WHAT IT DOES: Takes the palette one step nearer each time the rate's frames are over; after the last
 * step the task is over.
 * HOW: $3900 counts the frames. The addresses go to $E0 and $E3, the steps left to $F1. A rate
 * of 0 would mean 256 frames.
 * WAITS: no.
 * Entry: the task at $1D. Exit: true to go on, false when the task is over.
 */
bool CutsceneFadeRun(void)
{
    u16 task = rd16(cutscene_task_now);

    if (rd8(cutscene_task_work + task) == 0) {
        wr8(cutscene_task_work + task, rd8(cutscene_task_work + 1 + task));
        wr16(cutscene_scratch_1, rd16(cutscene_task_x + task));
        wr16(cutscene_scratch_3, rd16(cutscene_task_y + task));
        wr16(cutscene_scratch_6, rd16(cutscene_task_wait + task));
        CutsceneFadePalette();
        task = rd16(cutscene_task_now);
        if (rd8(cutscene_task_wait + task) == 0 || dec8(cutscene_task_wait + task) == 0) {
            return false;
        }
    }
    (void)dec8(cutscene_task_work + task);
    return true;
}

/*
 * @routine F0:73A8 CutsceneFadePalette
 * WHAT IT DOES: Takes 16 colours one step nearer to their goal.
 * HOW: Each colour and its goal go through $E7 and $E9.
 * WAITS: no.
 * Entry: $E0 points to the palette, $E3 to the colours to reach, $F1 is the steps left. Exit: nothing.
 */
void CutsceneFadePalette(void)
{
    u16 i = rd16(zero_word);
    u16 left;
    u16 colour;

    for (left = PALETTE_COLOURS; left != 0; left--) {
        wr16(cutscene_source, rd16(AT(0x7E, rd16(cutscene_scratch_1)) + i));
        wr16(cutscene_source + 2, rd16(AT(0x7E, rd16(cutscene_scratch_3)) + i));
        CutsceneFadeColour();
        colour = rd16(cutscene_source);
        wr16(AT(0x7E, rd16(cutscene_scratch_1)) + i, colour);
        i = (u16)(i + 2);
    }
}

/* One part of the colour (red, green or blue; `one` is its lowest bit): the new part goes to `place`. */
static void fade_part(u32 place, u16 mask, u16 one)
{
    u16 now;
    u16 goal;

    wr16(place, rd16(cutscene_source) & mask);
    goal = rd16(cutscene_source + 2) & mask;
    now = rd16(place);
    if (goal == now) {
        return;
    }
    if (goal < now) {
        wr16(place, (u16)(rd16(place) - one));
    } else if ((u16)((goal - now) / one) >= rd16(cutscene_scratch_6)) {
        wr16(place, (u16)(rd16(place) + one));
    }
}

/*
 * @routine F0:73C2 CutsceneFadeColour
 * WHAT IT DOES: Takes one colour a step nearer to its goal.
 * HOW: Red, green and blue go into $EB, $ED and $EF by themselves. A part that must fall falls by one
 * at once; one that must rise waits until the way left is as long as the steps left, so that it
 * arrives with the last step.
 * WAITS: no.
 * Entry: the colour at $E7, its goal at $E9, the steps left at $F1. Exit: the new colour at $E7.
 */
void CutsceneFadeColour(void)
{
    u16 colour;

    fade_part(cutscene_target, 0x001F, 0x0001);
    fade_part(cutscene_scratch_4, 0x03E0, 0x0020);
    fade_part(cutscene_scratch_5, 0x7C00, 0x0400);
    colour = rd16(cutscene_target);
    colour |= rd16(cutscene_scratch_4);
    colour |= rd16(cutscene_scratch_5);
    wr16(cutscene_source, colour);
}

/*
 * @routine F0:7575 CutscenePaletteFromList
 * WHAT IT DOES: Copies the palette that a task's list names for this frame.
 * HOW: A list as for pictures, each entry a palette's address and the frames it stays; moves it
 * on by a frame first.
 * WAITS: no.
 * Entry: X is where the palette goes; the task at $1D. Exit: nothing.
 */
void CutscenePaletteFromList(u16 x)
{
    u8 task = CutscenePicturesStep();
    u8 entry = rd8(cutscene_task_list_place + task);
    u16 palette = rd16(AT(0x7E, rd16(cutscene_target)) + entry);

    CutscenePaletteCopy(x, palette);
}
