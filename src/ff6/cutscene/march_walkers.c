/* The march's moving things: the three walkers, the snow, the ground and a flickering row of colours. */
#include "ff6.h"

/*
 * @routine F0:5A92 CutsceneWalkerDriftTask
 * WHAT IT DOES: The task that moves one walker up the screen at the scene's start.
 * HOW: Jumps by its state. The walker's number is at $3901 of the task.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWalkerDriftTask(u16 state)
{
    return CutsceneWalkerDriftStateTable(state);
}

/*
 * @routine F0:5A9C CutsceneWalkerDriftStart
 * WHAT IT DOES: First frame of the drift: takes the walker's height on the screen as it is.
 * HOW: The height with a fraction of 0 below it. Goes to the next state and runs on into it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerDriftStart(void)
{
    u16 task = rd16(cutscene_task_now);
    u8 walker;

    inc8(cutscene_task_state + task);
    walker = rd8(cutscene_task_work + 1 + task);
    wr8(cutscene_task_y + 1 + task, rd8(march_walker_y + walker));
    wr8(cutscene_task_y + task, 0);
    return CutsceneWalkerDriftWait();
}

/*
 * @routine F0:5AAF CutsceneWalkerDriftWait
 * WHAT IT DOES: Counts the frames until the walker sets off.
 * HOW: When they are over the count becomes the length of the drift and the next state is due.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerDriftWait(void)
{
    u16 task = rd16(cutscene_task_now);

    if (rd8(cutscene_task_wait + task) != 0) {
        dec8(cutscene_task_wait + task);
        return true;
    }
    inc8(cutscene_task_state + task);
    wr8(cutscene_task_wait + task, rd8(cutscene_task_work + task));
    return true;
}

/*
 * @routine F0:5AC6 CutsceneWalkerDriftStep
 * WHAT IT DOES: Moves the walker by its speed, a frame at a time, until the drift's length is used up.
 * HOW: Height and speed in 256ths of a line; the whole lines go to $3C, where the walker's pieces read them.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true while it goes on, false when it is over.
 */
bool CutsceneWalkerDriftStep(void)
{
    u16 task = rd16(cutscene_task_now);
    u16 height;
    u8 walker;

    if (rd8(cutscene_task_wait + task) == 0) {
        return false;
    }
    height = rd16(cutscene_task_y + task);
    wr16(cutscene_task_y + task, (u16)(height + rd16(cutscene_task_speed_y + task)));
    walker = rd8(cutscene_task_work + 1 + task);
    wr8(march_walker_y + walker, rd8(cutscene_task_y + 1 + task));
    dec8(cutscene_task_wait + task);
    return true;
}

/*
 * @routine F0:5AED CutsceneGroundTask
 * WHAT IT DOES: The task that moves the ground and, much slower, the layer behind it.
 * HOW: The ground's centre and layer 1's scroll go back a line every fourth frame, layer 2's scroll goes on
 * a line every 64th.
 * WAITS: no.
 * Entry: nothing. Exit: true: it never ends by itself.
 */
bool CutsceneGroundTask(void)
{
    if ((rd8(cutscene_frame_count) & 3) == 0) {
        dec16(mode7_centre_y);
        dec16(cutscene_layer1_scroll_y);
    }
    if ((rd8(cutscene_frame_count) & 0x3F) == 0) {
        inc16(cutscene_layer2_scroll_y);
    }
    return true;
}

/*
 * @routine F0:5B08 CutsceneWalkerPieces
 * WHAT IT DOES: Starts the six sprite tasks that make up one walker.
 * HOW: A table gives each piece its list of pictures and its place beside the walker's own, across and down.
 * Each task also gets the walker's number and eight times that, the frames its pictures run ahead.
 * WAITS: no.
 * Entry: the walker's number. Exit: nothing.
 */
void CutsceneWalkerPieces(u8 walker)
{
    enum { PIECE_ENTRY = 4, PIECES = 6 };
    u16 piece;

    wr8(cutscene_unpack_from + 1, walker);
    wr8(cutscene_unpack_from, (u8)(walker << 3));
    for (piece = rd16(zero_word); piece != PIECES * PIECE_ENTRY; piece += PIECE_ENTRY) {
        u16 task = CutsceneTaskStart(2, at_CutsceneWalkerPieceTask).x;

        wr8(cutscene_task_work + task, rd8(cutscene_unpack_from + 1));
        wr8(cutscene_task_work + 1 + task, rd8(cutscene_unpack_from));
        wr16(cutscene_task_list + task, rd16(march_walker_pieces + piece));
        wr8(cutscene_task_speed_x + 1 + task, rd8(march_walker_pieces + piece + 2));
        wr8(cutscene_task_speed_y + 1 + task, rd8(march_walker_pieces + piece + 3));
    }
}

/*
 * @routine F0:5F7E CutsceneWalkerPieceTask
 * WHAT IT DOES: The task of one of the six pieces a walker is made of.
 * HOW: Jumps by its state: start, show.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true: it never ends by itself.
 */
bool CutsceneWalkerPieceTask(u16 state)
{
    return MarchWalkerPieceStateTable(state);
}

/*
 * @routine F0:5F86 CutsceneWalkerPieceStart
 * WHAT IT DOES: First frame of a walker's piece: starts its pictures.
 * HOW: The first picture stays 8 frames longer for the second walker and 16 for the third, so that the three
 * do not walk in step. Runs on into the state that shows it.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerPieceStart(void)
{
    u16 task = rd16(cutscene_task_now);
    u8 longer;

    inc8(cutscene_task_state + task);
    CutscenePicturesBegin(task);
    longer = rd8(cutscene_task_work + 1 + task);
    wr8(task_list_frames + task, (u8)(longer + rd8(task_list_frames + task)));
    return CutsceneWalkerPieceShow();
}

/*
 * @routine F0:5F98 CutsceneWalkerPieceShow
 * WHAT IT DOES: Puts the piece where its walker is now and draws it.
 * HOW: Each way the sum of three numbers: what all walkers share ($37 across, always 0, and $38 down, the
 * bobbing), the piece's place beside the walker, and the walker's own place ($39 and $3C). The first sum's
 * carry goes into the second.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerPieceShow(void)
{
    u16 task = rd16(cutscene_task_now);
    u8 walker = rd8(cutscene_task_work + task);
    u8 place = rd8(walkers_across);
    bool c = false;

    place = add8(place, rd8(cutscene_task_speed_x + 1 + task), &c);
    place = add8(place, rd8(DP(march_walker_x, walker)), &c);
    task = rd16(cutscene_task_now);
    wr8(cutscene_task_x + 1 + task, place);

    place = rd8(walkers_down);
    c = false;
    place = add8(place, rd8(cutscene_task_speed_y + 1 + task), &c);
    place = add8(place, rd8(DP(march_walker_y, walker)), &c);
    task = rd16(cutscene_task_now);
    wr8(cutscene_task_y + 1 + task, place);
    CutsceneTaskDraw();
    return true;
}

/*
 * @routine F0:5FC0 CutsceneWalkerBobTask
 * WHAT IT DOES: The task that makes the walkers bob up and down as they go.
 * HOW: Jumps by its state: start, step.
 * WAITS: no.
 * Entry: twice the task's state. Exit: true: it never ends by itself.
 */
bool CutsceneWalkerBobTask(u16 state)
{
    return MarchWalkerBobStateTable(state);
}

/*
 * @routine F0:5FC8 CutsceneWalkerBobStart
 * WHAT IT DOES: First frame of the bobbing: takes its list from the first entry on.
 * HOW: The list is pairs of a height in lines and the frames it stays, with $FF for frames at its end. The
 * first height stays 8 frames the first time. Runs on into the next state.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerBobStart(void)
{
    enum { BOB_LIST = VER(0x6027, 0x5FD2), FIRST_FRAMES = 8 };
    u16 task = rd16(cutscene_task_now);

    inc8(cutscene_task_state + task);
    wr16(cutscene_task_list + task, BOB_LIST);
    wr8(task_list_frames + task, FIRST_FRAMES);
    wr8(cutscene_task_list_place + task, 0);
    return CutsceneWalkerBobStep();
}

/*
 * @routine F0:5FDF CutsceneWalkerBobStep
 * WHAT IT DOES: Each frame of the bobbing: sets how far down all three walkers are moved.
 * HOW: Moves the list on by a frame and puts the height it is at into $38, which the walkers' pieces add.
 * WAITS: no.
 * Entry: the task in $1D. Exit: true, to go on.
 */
bool CutsceneWalkerBobStep(void)
{
    u16 task = rd16(cutscene_task_now);
    u8 at;

    CutsceneWalkerBobNext(task);
    at = rd8(cutscene_task_list_place + task);
    wr8(walkers_down, rd8(AT(0x7E, rd16(cutscene_target)) + at));
    return true;
}

/*
 * @routine F0:5FEF CutsceneWalkerBobNext
 * WHAT IT DOES: Moves the list of heights on by a frame.
 * HOW: The frames left are at $3B01, the place in the list at $3B00. $FF frames start the list over, 0 takes
 * the next pair, and either is looked at again at once; anything else counts down.
 * WAITS: no.
 * Entry: the task, the list's address at $3500. Exit: nothing; the list's address at $EB.
 */
void CutsceneWalkerBobNext(u16 task)
{
    enum { LIST_AGAIN = 0xFF };

    wr16(cutscene_target, rd16(cutscene_task_list + task));
    for (;;) {
        if (rd8(task_list_frames + task) == LIST_AGAIN) {
            wr8(cutscene_task_list_place + task, 0);
        } else if (rd8(task_list_frames + task) == 0) {
            inc8(cutscene_task_list_place + task);
            inc8(cutscene_task_list_place + task);
        } else {
            break;
        }
        CutsceneWalkerBobFrames(task);
    }
    dec8(task_list_frames + task);
}

/*
 * @routine F0:601B CutsceneWalkerBobFrames
 * WHAT IT DOES: Loads the frames the present height stays.
 * HOW: The second byte of the pair the list is at goes to $3B01.
 * WAITS: no.
 * Entry: the task, the list's address at $EB. Exit: nothing.
 */
void CutsceneWalkerBobFrames(u16 task)
{
    u16 at = (u16)(rd8(cutscene_task_list_place + task) + 1);

    wr8(task_list_frames + task, rd8(AT(0x7E, rd16(cutscene_target)) + at));
}

/*
 * @routine F0:5F27 CutsceneSnowTask
 * WHAT IT DOES: The task that makes it snow over the march: a new flake every frame, blown down and to the
 * right.
 * HOW: Each flake is a task that moves and draws itself. The frame count chooses among eight lists of
 * pictures; two random bytes give the place, and from the same bytes come the speeds, 1 to 4 dots across
 * and 1 to 17 down a frame. No flake is added while 119 tasks or more are running.
 * WAITS: no.
 * Entry: nothing. Exit: true: it never ends by itself.
 */
bool CutsceneSnowTask(void)
{
    enum { MOST_TASKS = 0x77, FLAKES_OVER = 0x40 };
    u16 flake;
    u8 kind;
    u8 random;

    if (rd8(cutscene_task_count) >= MOST_TASKS) {
        return true;
    }
    clear8(cutscene_task_signals, FLAKES_OVER);
    flake = CutsceneTaskStart(0, at_CutscenePictureTask).x;
    kind = rd8(cutscene_frame_count) & 7;
    wr16(cutscene_task_list + flake, rd16(snowflake_shapes + kind * 2));
    random = LO(CutsceneRandom().a);
    wr8(cutscene_task_x + 1 + flake, random);
    wr8(cutscene_task_speed_y + 1 + flake, (u8)((random & 0x0F) + 1));
    random = LO(CutsceneRandom().a);
    wr8(cutscene_task_y + 1 + flake, random);
    wr8(cutscene_task_speed_y + flake, random);
    random = (u8)((random & 0x03) + 1);
    wr8(cutscene_task_speed_x + 1 + flake, random);
    wr8(cutscene_task_speed_x + flake, random);
    return true;
}

/*
 * @routine F0:5CBD CutsceneFlickerStart
 * WHAT IT DOES: Starts the task that makes the row of colours at $30E0 flicker.
 * HOW: Hands the task list its address. The title scene uses it too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneFlickerStart(void)
{
    CutsceneTaskStart(0, at_CutsceneFlickerTask);
}

/*
 * @routine F0:5CC6 CutsceneFlickerTask
 * WHAT IT DOES: Shows two sets of colours in turn in the row at $30E0, one each frame.
 * HOW: The frame count's lowest bit chooses.
 * WAITS: no.
 * Entry: nothing. Exit: true: it never ends by itself.
 */
bool CutsceneFlickerTask(void)
{
    enum { ROW = 0x30E0 };

    if ((rd8(cutscene_frame_count) & 1) == 0) {
        CutscenePaletteCopy(ROW, VER(0x7C43, 0x7C05));
    } else {
        CutscenePaletteCopy(ROW, VER(0x6498, 0x6443));
    }
    return true;
}
