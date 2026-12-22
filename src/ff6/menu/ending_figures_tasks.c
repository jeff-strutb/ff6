/* Tasks of the figures in the ending's cast scenes: hopping, walking, and coming one by one. */
#include "ff6.h"

/* The bank of nearly all the figures' pictures. */
enum { FIGURES_BANK = 0xCF };

/* Starts a fade of the figures' palette, the fifth of the sprites', a step every frame. */
static void fade_figures(u32 colours)
{
    enum { PALETTE_FIGURES = 0x31C9 };

    wr8(menu_scratch_bank_2, BANK(colours));
    wr16(menu_scratch_address_1, PALETTE_FIGURES);
    wr16(menu_scratch_address_2, PTR(colours));
    MenuPaletteFadeStart(1, PTR(colours), PALETTE_FIGURES);
}

/*
 * @routine C3:E49F EndingGogoColoursTask
 * WHAT IT DOES: Task: lets the figure of Gogo's scene come out of the black and go back.
 * HOW: Jump table of four states: wait, fade in, wait, fade out.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingGogoColoursTask(u16 a)
{
    return EndingGogoColoursStateTable(a);
}

/*
 * @routine C3:E4AB EndingGogoColoursWait
 * WHAT IT DOES: First and third state: a wait.
 * HOW: Counts the byte at $3349 down; the frame that finds it 0 goes to the next state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingGogoColoursWait(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_counter + task) == 0) {
        (void)inc8(menu_task_state + task);
    }
    (void)dec8(menu_task_counter + task);
    return true;
}

/*
 * @routine C3:E4BA EndingGogoColoursIn
 * WHAT IT DOES: Second state: starts the fade in; 60 frames to the fade out.
 * HOW: One step every frame.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingGogoColoursIn(void)
{
    u16 task;

    fade_figures(VER(0xC2957C, 0xC29574));
    task = rd16(menu_task_slot);
    wr8(menu_task_counter + task, 60);
    (void)inc8(menu_task_state + task);
    return true;
}

/*
 * @routine C3:E4DF EndingGogoColoursOut
 * WHAT IT DOES: Last state: starts the fade to black, and the task ends.
 * HOW: One step every frame.
 * WAITS: no.
 * Entry: nothing. Exit: true: the task goes on.
 */
bool EndingGogoColoursOut(void)
{
    fade_figures(VER(0xC310F4, 0xC3115F));
    return false;
}

/*
 * @routine C3:EAFC EndingSmallFigureTask
 * WHAT IT DOES: Task: a small figure of Mog's or Umaro's scene.
 * HOW: Jump table of eight states: the first five are for Mog's scene, the last three for
 * Umaro's.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingSmallFigureTask(u16 a)
{
    return EndingSmallFigureStateTable(a, a);
}

/*
 * @routine C3:EB10 EndingSmallFigureBegin
 * WHAT IT DOES: First state in Mog's scene: the figure stands for 360 frames, 100 down.
 * HOW: Sets its pictures, lets it move with the first layer, and goes on as the second state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: as the second state.
 */
bool EndingSmallFigureBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_animation + task, VER(0xF458, 0xF408));
    wr16(menu_task_counter + task, 360);
    wr8(menu_task_down + task, 100);
    wr8(menu_task_animation_bank + task, FIGURES_BANK);
    EndingFigureWithLayer(task);
    (void)MenuPicturesBegin(task);
    return EndingSmallFigureBeforeHop();
}

/*
 * @routine C3:EB35 EndingSmallFigureBeforeHop
 * WHAT IT DOES: Second state: when the time is over, takes the picture for the hop.
 * HOW: The hop takes 16 frames. Only the low byte of the count is set; the high one is 0 by then.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSmallFigureBeforeHop(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        (void)inc8(menu_task_state + task);
        wr16(menu_task_animation + task, VER(0xF47C, 0xF42C));
        wr8(menu_task_animation_bank + task, FIGURES_BANK);
        wr8(menu_task_counter + task, 16);
        (void)MenuPicturesBegin(task);
    }
    EndingTaskCountDown();
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:EB5E EndingSmallFigureHop
 * WHAT IT DOES: Third state: the hop, up and down again.
 * HOW: The step of the hop is counted at $35C9. When the time is over the next state begins with
 * 60 frames; this frame still moves by one more step.
 * WAITS: no.
 * Entry: the task at $2D; A's high byte as the caller has it. Exit: true: the task goes on.
 */
bool EndingSmallFigureHop(u16 a)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        (void)inc8(menu_task_state + task);
        wr8(menu_task_counter + task, 60);
    }
    EndingTaskCountDown();
    EndingSmallFigureHopStep(a);
    task = EndingDriftStep();
    (void)inc8(menu_task_own + task);
    return true;
}

/*
 * @routine C3:EB7B EndingSmallFigureBeforeWalk
 * WHAT IT DOES: Fourth state: when the time is over, the figure walks off.
 * HOW: The walk's start goes to the next state; its count of 300 frames is not looked at there.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSmallFigureBeforeWalk(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        EndingSmallFigureSetWalking(task);
        wr16(menu_task_counter + task, 300);
    }
    EndingTaskCountDown();
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:EB97 EndingSmallFigureWalk
 * WHAT IT DOES: Fifth state: the figure walks until the scene ends.
 * HOW: Nothing but the common step.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSmallFigureWalk(void)
{
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:EB9C EndingSmallFigureWalkIn
 * WHAT IT DOES: Sixth state, the first in Umaro's scene: the figure begins to walk at once, 112
 * down.
 * HOW: Lets it move with the first layer and goes on as the next state.
 * WAITS: no.
 * Entry: the task at $2D, with the frames to walk at $3349. Exit: as the next state.
 */
bool EndingSmallFigureWalkIn(void)
{
    u16 task = rd16(menu_task_slot);

    EndingSmallFigureSetWalking(task);
    wr8(menu_task_down + task, 0x70);
    EndingFigureWithLayer(task);
    return EndingSmallFigureArrive();
}

/*
 * @routine C3:EBA9 EndingSmallFigureArrive
 * WHAT IT DOES: Seventh state: walks until the time is over, then stands.
 * HOW: The speed becomes 0 and the pictures those kept at $37C9.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSmallFigureArrive(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd16(menu_task_counter + task) == 0) {
        (void)inc8(menu_task_state + task);
        wr16(menu_task_speed_across + task, 0);
        wr16(menu_task_animation + task, rd16(menu_task_rest_animation + task));
        wr8(menu_task_animation_bank + task, FIGURES_BANK);
        (void)MenuPicturesBegin(task);
    }
    EndingTaskCountDown();
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:EBD0 EndingSmallFigureStand
 * WHAT IT DOES: Last state: the figure stands until the scene ends.
 * HOW: Nothing but the common step.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingSmallFigureStand(void)
{
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:EBD5 EndingSmallFigureSetWalking
 * WHAT IT DOES: Makes a small figure walk to the right, a quarter of a dot a frame.
 * HOW: Next state, the walking pictures, and speed $40.
 * WAITS: no.
 * Entry: X is the task's slot. Exit: nothing.
 */
void EndingSmallFigureSetWalking(u16 x)
{
    (void)inc8(menu_task_state + x);
    wr16(menu_task_animation + x, VER(0xF473, 0xF423));
    wr16(menu_task_speed_across + x, 0x0040);
    wr8(menu_task_animation_bank + x, FIGURES_BANK);
    (void)MenuPicturesBegin(x);
}

/*
 * @routine C3:EBF0 EndingSmallFigureHopStep
 * WHAT IT DOES: Moves a hopping figure up or down by this frame's dots.
 * HOW: A table of 16 signed steps, by the count at $35C9. The step passes through $E0, and one
 * that goes up is taken off as a positive number. A's high byte is part of the table's index; it
 * is 0 here.
 * WAITS: no.
 * Entry: the task at $2D; A's high byte as the caller has it. Exit: nothing.
 */
void EndingSmallFigureHopStep(u16 a)
{
    u16 task = rd16(menu_task_slot);
    u16 step_number = W(HI(a), rd8(menu_task_own + task) & 0x0F);
    u8 step = rd8(ending_hop_steps + step_number);
    u8 down;

    wr8(menu_scratch_byte_1, step);
    task = rd16(menu_task_slot);
    if (!(step & 0x80)) {
        down = rd8(menu_task_down + task);
        wr8(menu_task_down + task, (u8)(down + rd8(menu_scratch_byte_1)));
        return;
    }
    step = rd8(menu_scratch_byte_1);
    if (step & 0x80) {
        step = (u8)-step;
    }
    wr8(menu_scratch_byte_1, step);
    down = rd8(menu_task_down + task);
    wr8(menu_task_down + task, (u8)(down - rd8(menu_scratch_byte_1)));
}

/* The next figure of a row: 8 frames after the last, and 4 dots to its left. False when all are there. */
static bool row_of_figures(u8 down, u16 pictures)
{
    enum { BETWEEN = 8, APART = 4 };
    u16 task;

    if (rd8(ending_ground_sine) == 0) {
        return false;
    }
    task = rd16(menu_task_slot);
    if (rd16(menu_task_counter + task) == 0) {
        int dot;

        wr8(menu_task_counter + task, BETWEEN);
        task = EndingRowFigureStart();
        wr8(menu_task_down + task, down);
        wr16(menu_task_animation + task, pictures);
        wr8(menu_task_animation_bank + task, FIGURES_BANK);
        wr8(menu_task_across + task, rd8(ending_ground_step));
        for (dot = 0; dot < APART; dot++) {
            (void)dec8(ending_ground_step);
        }
        (void)dec8(ending_ground_sine);
    }
    EndingTaskCountDown();
    return true;
}

/*
 * @routine C3:EC48 EndingRelmFiguresTask
 * WHAT IT DOES: Task: puts three figures into Relm's scene, one after another.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingRelmFiguresTask(u16 a)
{
    return EndingRelmFiguresStateTable(a);
}

/*
 * @routine C3:EC50 EndingRelmFiguresBegin
 * WHAT IT DOES: First state: 360 frames until the first figure, at 228 across; three to come.
 * HOW: The place goes to $C7, the number to $C9.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingRelmFiguresBegin(void)
{
    enum { FRAMES = 360, FIGURES = 3 };
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_counter + task, FRAMES);
    wr8(ending_ground_step, 0xE4);
    wr8(ending_ground_sine, FIGURES);
    return EndingRelmFiguresRun();
}

/*
 * @routine C3:EC67 EndingRelmFiguresRun
 * WHAT IT DOES: Second state: a new figure every 8 frames, 104 down, each 4 dots further left.
 * HOW: Ends when $C9 has come to 0.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingRelmFiguresRun(void)
{
    return row_of_figures(0x68, VER(0xF5B4, 0xF564));
}

/*
 * @routine C3:ECAE EndingCyanFiguresTask
 * WHAT IT DOES: Task: puts four figures into Cyan's scene, one after another.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingCyanFiguresTask(u16 a)
{
    return EndingCyanFiguresStateTable(a);
}

/*
 * @routine C3:ECB6 EndingCyanFiguresBegin
 * WHAT IT DOES: First state: 360 frames until the first figure, at 200 across; four to come.
 * HOW: The place goes to $C7, the number to $C9.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingCyanFiguresBegin(void)
{
    enum { FRAMES = 360, FIGURES = 4 };
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_counter + task, FRAMES);
    wr8(ending_ground_step, 0xC8);
    wr8(ending_ground_sine, FIGURES);
    return EndingCyanFiguresRun();
}

/*
 * @routine C3:ECCD EndingCyanFiguresRun
 * WHAT IT DOES: Second state: a new figure every 8 frames, 96 down, each 4 dots further left.
 * HOW: Ends when $C9 has come to 0.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingCyanFiguresRun(void)
{
    return row_of_figures(0x60, VER(0xF5FA, 0xF5AA));
}

/*
 * @routine C3:ED14 EndingPlayOnceTask
 * WHAT IT DOES: Task: a figure that goes when its list of pictures is at its end.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true while the task goes on, false when it is over.
 */
bool EndingPlayOnceTask(u16 a)
{
    return EndingPlayOnceStateTable(a);
}

/*
 * @routine C3:ED1C EndingPlayOnceBegin
 * WHAT IT DOES: First state: starts the pictures and lets the figure move with the first layer.
 * HOW: Next state, and on into it at once.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingPlayOnceBegin(void)
{
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr8(menu_task_look + task, 1);
    (void)MenuPicturesBegin(task);
    return EndingPlayOnceRun();
}

/*
 * @routine C3:ED29 EndingPlayOnceRun
 * WHAT IT DOES: Second state: draws until the picture that would stay for good is reached.
 * HOW: That picture has $FE for its frames.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true while the task goes on, false when it is over.
 */
bool EndingPlayOnceRun(void)
{
    enum { HOLD = 0xFE };
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_step_frames + task) == HOLD) {
        return false;
    }
    (void)EndingDriftStep();
    return true;
}

/*
 * @routine C3:ED39 EndingEdgarFigureTask
 * WHAT IT DOES: Task: the figure that comes into Edgar and Sabin's scene from the left.
 * HOW: Jump table of two states.
 * WAITS: no.
 * Entry: A is twice the state. Exit: true: the task goes on.
 */
bool EndingEdgarFigureTask(u16 a)
{
    return EndingEdgarFigureStateTable(a);
}

/*
 * @routine C3:ED41 EndingEdgarFigureBegin
 * WHAT IT DOES: First state: at 16 across and 100 down, half a dot to the right each frame, for
 * 200 frames.
 * HOW: Its pictures are in bank $D8. Goes on as the second state.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingEdgarFigureBegin(void)
{
    enum { PICTURES = VER(0xD8EC93, 0xD8ED1D) };
    u16 task = rd16(menu_task_slot);

    (void)inc8(menu_task_state + task);
    wr16(menu_task_animation + task, PTR(PICTURES));
    wr16(menu_task_speed_across + task, 0x0080);
    wr8(menu_task_counter + task, 200);
    wr8(menu_task_animation_bank + task, BANK(PICTURES));
    wr8(menu_task_across + task, 16);
    wr8(menu_task_down + task, 100);
    (void)MenuPicturesBegin(task);
    return EndingEdgarFigureRun();
}

/*
 * @routine C3:ED6D EndingEdgarFigureRun
 * WHAT IT DOES: Second state: moves and draws; when the time is over the figure stops.
 * HOW: The low byte of the speed becomes 0. The count goes on round from 0 to 255, which does no
 * harm.
 * WAITS: no.
 * Entry: the task at $2D. Exit: true: the task goes on.
 */
bool EndingEdgarFigureRun(void)
{
    u16 task = rd16(menu_task_slot);

    if (rd8(menu_task_counter + task) == 0) {
        wr8(menu_task_speed_across + task, 0);
    }
    (void)dec8(menu_task_counter + task);
    (void)EndingDriftStep();
    return true;
}
