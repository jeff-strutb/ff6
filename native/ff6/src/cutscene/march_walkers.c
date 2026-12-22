/* march_walkers.c: the march's moving things: walkers, snow, ground and a flickering row of colours. */
#include "cutscene/scenes.h"

u8 march_walker_x[WALKERS], march_walker_y[WALKERS];

static u8 walkers_down;                 /* $38: lines that the bobbing moves all walkers down by */

/*
 * @routine F0:5A92 CutsceneWalkerDriftTask
 * @routine F0:5A9C CutsceneWalkerDriftStart
 * @routine F0:5AAF CutsceneWalkerDriftWait
 * @routine F0:5AC6 CutsceneWalkerDriftStep
 * WHAT IT DOES: The task that moves one walker up the screen at the scene's start: some frames of waiting, then a
 * drift of so many frames.
 */
static bool CutsceneWalkerDriftTask(SceneTask *task)
{
    enum { START, WAITS, DRIFTS };
    u8 walker = task->own.drift.walker;

    switch (task->state) {
    case START:
        task->state = WAITS;
        task->y = (u16)(march_walker_y[walker] << 8);
        // fall through
    case WAITS:
        if (task->wait != 0) {
            task->wait--;
        } else {
            task->state = DRIFTS;
            task->wait = task->own.drift.length;
        }
        return true;
    default:
        if (task->wait == 0) {
            return false;
        }
        task->y = (u16)(task->y + task->speed_y);
        march_walker_y[walker] = (u8)(task->y >> 8);
        task->wait--;
        return true;
    }
}

/* Starts the drift of a walker: the frames until it begins, those it takes, and the speed in 256ths of a line. */
void CutsceneWalkerDriftStart(u8 walker, u8 wait, u8 length, s16 speed)
{
    SceneTask *task = CutsceneTaskStart(GROUP_FRONT, CutsceneWalkerDriftTask);

    task->own.drift.walker = walker;
    task->own.drift.length = length;
    task->wait = wait;
    task->speed_y = speed;
}

/*
 * @routine F0:5AED CutsceneGroundTask
 * @routine F0:5A79 CutsceneMarchCentre
 * WHAT IT DOES: The task that moves the ground, a line every fourth frame, and, much slower, the sky behind it.
 * HOW: The point the ground is seen from moves with the scroll.
 */
bool CutsceneGroundTask(SceneTask *task)
{
    (void)task;
    if (cutscene_frame_count % 4 == 0) {
        picture.mode7.scroll_y--;
        picture.mode7.centre_y--;
    }
    if (cutscene_frame_count % 64 == 0) {
        picture.layer[LAYER_2].scroll_y++;
    }
    return true;
}

/*
 * @routine F0:5F7E CutsceneWalkerPieceTask
 * @routine F0:5F86 CutsceneWalkerPieceStart
 * @routine F0:5F98 CutsceneWalkerPieceShow
 * WHAT IT DOES: The task of one of the six pieces a walker is made of: it goes where its walker is, up and down with
 * the bobbing, and plays its pictures.
 * HOW: The first picture stays 8 frames longer for the second walker and 16 for the third, so that the three do not
 * walk in step.
 */
static bool CutsceneWalkerPieceTask(SceneTask *task)
{
    enum { FRAMES_APART = 8 };
    u8 walker = task->own.piece.walker;

    if (task->state == 0) {
        task->state = 1;
        task->play.frames = (u8)(task->play.frames + walker * FRAMES_APART);
    }
    task_place(task, (u8)(march_walker_x[walker] + task->own.piece.place.x),
               (u8)(march_walker_y[walker] + task->own.piece.place.y + walkers_down));
    CutsceneTaskDraw(task);
    return true;
}

/*
 * @routine F0:5B08 CutsceneWalkerPieces
 * WHAT IT DOES: Starts the six tasks that make up one walker.
 */
void CutsceneWalkerPieces(u8 walker)
{
    for (unsigned i = 0; i < WALKER_PIECES; i++) {
        SceneTask *task = CutsceneTaskStart(GROUP_BEHIND, CutsceneWalkerPieceTask);

        task->own.piece.walker = walker;
        task->own.piece.place = walker_pieces[i];
        CutscenePicturesBegin(task, (CutsceneList)(LIST_WALKER + i));
    }
}

/*
 * @routine F0:5FC0 CutsceneWalkerBobTask
 * @routine F0:5FC8 CutsceneWalkerBobStart
 * @routine F0:5FDF CutsceneWalkerBobStep
 * WHAT IT DOES: The task that makes the walkers bob up and down as they go. The first height stays longer the first
 * time.
 */
bool CutsceneWalkerBobTask(SceneTask *task)
{
    enum { FIRST_FRAMES = 8 };

    if (task->state == 0) {
        task->state = 1;
        CutscenePicturesBegin(task, LIST_WALKER_BOB);
        task->play.frames = FIRST_FRAMES;
    }
    walkers_down = (u8)CutscenePicturesStep(task);
    return true;
}

/*
 * @routine F0:5F27 CutsceneSnowTask
 * WHAT IT DOES: The task that makes it snow over the march: a new flake every frame, blown down and to the right for
 * as long as the scene lasts, until there are nearly as many tasks as can be.
 * HOW: The frame count chooses among eight lists of pictures. Two random bytes give the place, and from the same
 * bytes come the speeds: 1 to 4 dots across and 1 to 17 down a frame.
 */
bool CutsceneSnowTask(SceneTask *task)
{
    enum { MOST_TASKS = 119 };
    SceneTask *flake;
    u8 first, second, across;

    (void)task;
    if (cutscene_task_count >= MOST_TASKS) {
        return true;
    }
    cutscene_pictures_over = false;
    flake = CutscenePictureStart((CutsceneList)(LIST_SNOWFLAKE + cutscene_frame_count % SNOWFLAKE_KINDS));
    flake->everywhere = true;
    first = CutsceneRandom();
    second = CutsceneRandom();
    task_place(flake, first, second);
    flake->speed_y = (s16)((first % 16 + 1) * 256 + second);
    across = second % 4 + 1;
    flake->speed_x = (s16)(across * 256 + across);
    return true;
}

/*
 * @routine F0:5CC6 CutsceneFlickerTask
 * WHAT IT DOES: The task that shows two sets of colours in turn in one row, one each frame.
 */
static bool CutsceneFlickerTask(SceneTask *task)
{
    (void)task;
    CutscenePaletteCopy(FLICKER_ROW, cutscene_frame_count % 2 == 0 ? COLOURS_FLICKER_1 : COLOURS_FLICKER_2);
    return true;
}

/*
 * @routine F0:5CBD CutsceneFlickerStart
 * WHAT IT DOES: Starts the flicker: of the ground in the march, and of the clouds late in the title.
 */
void CutsceneFlickerStart(void)
{
    CutsceneTaskStart(GROUP_FRONT, CutsceneFlickerTask);
}
