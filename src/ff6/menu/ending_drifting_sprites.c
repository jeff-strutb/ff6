/* Tasks of the ending whose sprites drift at a steady speed, and the full cast names that rise. */
#include "ff6.h"

/*
 * @routine C3:DE84 EndingDriftTimedTask
 * WHAT IT DOES: Task: a picture that drifts and ends after a set time.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingDriftTimedTask(u16 a)
{
    return EndingDriftTimedStateTable(a);
}

/*
 * @routine C3:DE8C EndingDriftTimedBegin
 * WHAT IT DOES: First state: starts the task's list of pictures.
 * HOW: Next state, and on into it at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool EndingDriftTimedBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    (void)MenuPicturesBegin(task);
    return EndingDriftTimedRun();
}

/*
 * @routine C3:DE94 EndingDriftTimedRun
 * WHAT IT DOES: Second state: moves and draws until the frames at $3349 are used up.
 * HOW: The count goes down by one a frame.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingDriftTimedRun(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        return false;
    }
    (void)EndingDriftStep();
    task = rd16(menu_task_slot);
    (void)dec16(menu_task_counter + task);
    return true;
}

/*
 * @routine C3:DEAB EndingDriftTask
 * WHAT IT DOES: Task: a picture that drifts for as long as the scene lasts.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingDriftTask(u16 a)
{
    return EndingDriftStateTable(a);
}

/*
 * @routine C3:DEB3 EndingDriftBegin
 * WHAT IT DOES: First state: starts the task's list of pictures.
 * HOW: Next state, and on into it at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool EndingDriftBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    (void)MenuPicturesBegin(task);
    return EndingDriftRun();
}

/*
 * @routine C3:DEBB EndingDriftRun
 * WHAT IT DOES: Second state: moves and draws the picture.
 * HOW: Nothing but the common step.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingDriftRun(void)
{
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:DEC0 EndingDriftStep
 * WHAT IT DOES: Moves a task's picture by its speed and draws it.
 * HOW: Places at $33C9 (across) and $3449 (down) and speeds at $34C9 and $3549 are in 256ths of a
 * dot.
 * WAITS: no.
 * Entry: the task at $2D. Exit: X as the drawing leaves it.
 */
u16 EndingDriftStep(void)
{
    u16 task = rd16(menu_task_slot);
    u16 place;

    place = rd16(menu_task_across_fine + task);
    place = (u16)(place + rd16(menu_task_speed_across + task));
    wr16(menu_task_across_fine + task, place);
    place = rd16(menu_task_down_fine + task);
    place = (u16)(place + rd16(menu_task_speed_down + task));
    wr16(menu_task_down_fine + task, place);
    return MenuTaskDraw();
}

/*
 * @routine C3:DEDD EndingFullNameTask
 * WHAT IT DOES: Task: one word of a cast member's full name.
 * HOW: Jump table of nine states, by turns moving and standing. A value at $47 ends the task
 * whatever its state.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingFullNameTask(u16 a)
{
    wr8(menu_scratch_byte_1, LO(a));
    if (rd8(ending_names_end) != 0) {
        return false;
    }
    return EndingFullNameStateTable(W(HI(a), rd8(menu_scratch_byte_1)));
}

/*
 * @routine C3:DEFD EndingFullNameEnd
 * WHAT IT DOES: Last state of a name: the task ends.
 * HOW: Nothing but the answer that it is over.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingFullNameEnd(void)
{
    return false;
}

/*
 * @routine C3:DEFF EndingFullNameBegin
 * WHAT IT DOES: First state of a name: it waits below for the time at $85.
 * HOW: Speed down 0, the frames to wait at $3349; starts the picture and goes on as the next
 * state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the next state.
 */
bool EndingFullNameBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_speed_down + task, 0);
    wr16(menu_task_counter + task, rd16(menu_all_hands_places));
    (void)MenuPicturesBegin(task);
    return EndingFullNameRun();
}

/*
 * @routine C3:DF13 EndingFullNameRun
 * WHAT IT DOES: The states between: counts the frames of this part and draws the name.
 * HOW: The count, then the common step.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingFullNameRun(void)
{
    EndingFullNameCount();
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:DF1B EndingFullNameRise
 * WHAT IT DOES: The name begins to rise, a quarter of a dot a frame for 150 frames.
 * HOW: Speed down -$40.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state between.
 */
bool EndingFullNameRise(void)
{
    return EndingFullNameSetPart(150, 0xFFC0);
}

/*
 * @routine C3:DF23 EndingFullNameStand
 * WHAT IT DOES: The name stands still for 240 frames.
 * HOW: Speed 0, from the word that is always zero.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state between.
 */
bool EndingFullNameStand(void)
{
    return EndingFullNameSetPart(240, rd16(zero_word));
}

/*
 * @routine C3:DF2A EndingFullNameLeave
 * WHAT IT DOES: The name rises again, a quarter of a dot a frame for 300 frames.
 * HOW: Speed down -$40.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the state between.
 */
bool EndingFullNameLeave(void)
{
    return EndingFullNameSetPart(300, 0xFFC0);
}

/*
 * @routine C3:DF32 EndingFullNameSetPart
 * WHAT IT DOES: Sets the speed and the length of a name's next part and goes to the next state.
 * HOW: Both pass through $E7 and $E9.
 * WAITS: no.
 * Entry: X is the number of frames, Y the speed down; the task at $2D. Exit: as the state between.
 */
bool EndingFullNameSetPart(u16 x, u16 y)
{
    u16 task;

    wr16(menu_scratch_address_1, y);
    wr16(menu_scratch_bank_1, x);
    task = rd16(menu_task_slot);
    wr16(menu_task_speed_down + task, rd16(menu_scratch_address_1));
    wr16(menu_task_counter + task, rd16(menu_scratch_bank_1));
    (void)inc8(menu_task_state + task);
    return EndingFullNameRun();
}

/*
 * @routine C3:DF4B EndingFullNameCount
 * WHAT IT DOES: Counts a frame of a name's part; when none are left the next state follows.
 * HOW: The state is counted up as a word here.
 * WAITS: no.
 * Entry: the task at $2D. Exit: nothing.
 */
void EndingFullNameCount(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        (void)inc16(menu_task_state + task);
    } else {
        (void)dec16(menu_task_counter + task);
    }
}
