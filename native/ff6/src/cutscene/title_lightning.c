/* title_lightning.c: the lightning in the title's clouds: rows of colours that flash at odd times, and the bolts. */
#include "cutscene/scenes.h"
#include "data/world_rides_tables.h"

u8 cutscene_random_count;

/*
 * @routine F0:5630 CutsceneRandom
 * WHAT IT DOES: A random byte.
 */
u8 CutsceneRandom(void)
{
    cutscene_random_count++;
    return random_table[(cutscene_frame_count + cutscene_random_count) % RANDOM_NUMBERS];
}

/*
 * @routine F0:56F9 CutsceneBoltTask
 * @routine F0:5701 CutsceneBoltStart
 * @routine F0:5736 CutsceneBoltShow
 * @routine F0:5744 CutsceneBoltEnd
 * WHAT IT DOES: The task of one bolt of lightning, drawn with sprites in front of the clouds. One time in four there
 * is none; else it has one of three shapes, of which two are the same, anywhere across the picture, however wide, and
 * 16 to 143 lines down. It is over when its last picture is due.
 */
static bool CutsceneBoltTask(SceneTask *task)
{
    if (task->state == 0) {
        u8 shape = CutsceneRandom() % (BOLT_SHAPES + 1);
        u8 across, down;

        task->state = 1;
        if (shape == 0) {
            return false;
        }
        across = CutsceneRandom();
        down = CutsceneRandom() % 128;
        task_place(task, 0, (u8)(down + 16));
        task->in_whole_picture = true;
        task->across = (s16)(picture_first_column() + across * (SCREEN_WIDTH + 2 * view.margin) / 256);
        CutscenePicturesBegin(task, (CutsceneList)(LIST_BOLT + shape - 1));
    }
    if (task->play.frames == FRAMES_HOLD) {
        return false;
    }
    CutsceneTaskDraw(task);
    return true;
}

/*
 * @routine F0:55C8 CutsceneLightningTask
 * @routine F0:55D2 CutsceneLightningStart
 * @routine F0:55DC CutsceneLightningReady
 * @routine F0:55EB CutsceneLightningStep
 * @routine F0:5620 CutsceneLightningAgain
 * @routine F0:7575 CutscenePaletteFromList
 * WHAT IT DOES: The task that lets one row of the clouds' colours flash now and then: first after 128 frames, then
 * each time after up to 255. A bolt comes out the frame before the flash.
 */
bool CutsceneLightningTask(SceneTask *task)
{
    enum { START, WAITS_AND_FLASHES, FLASH_IS_OVER };

    if (task->state == START || task->state == FLASH_IS_OVER) {
        task->wait = task->state == START ? 128 : CutsceneRandom();
        task->state = WAITS_AND_FLASHES;
        CutscenePicturesBegin(task, LIST_FLASH);
        return true;
    }
    if (task->wait == 0) {
        if (task->play.frames == FRAMES_HOLD) {
            task->state = FLASH_IS_OVER;
        }
        CutscenePaletteCopy(task->own.lightning.row, (CutscenePalette)CutscenePicturesStep(task));
        return true;
    }
    if (task->wait == 1) {
        CutsceneTaskStart(GROUP_BEHIND, CutsceneBoltTask);
    }
    task->wait--;
    return true;
}
