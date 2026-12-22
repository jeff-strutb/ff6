/* split_scene_bursts.c: the flashes and the running crack of the scene in which a body breaks in two. */
#include "cutscene/scenes.h"
#include "data/world_rides_tables.h"

/*
 * @routine F0:6E8A CutsceneCrackTask
 * @routine F0:6E92 CutsceneCrackBegin
 * @routine F0:6E97 CutsceneCrackRun
 * WHAT IT DOES: The task that lets a crack run across the body: a new flash each 16 frames, one after the other along
 * the crack, that stay. With the tenth the halves take on their glowing colours and the task is over.
 */
bool CutsceneCrackTask(SceneTask *task)
{
    enum { FRAMES_BETWEEN = 16, ROW_HALVES = SPRITE_ROW + 4 };

    if (task->wait == 0) {
        const ScreenPlace *place = &crack_places[task->own.crack.place];
        SceneTask *flash = CutscenePictureStart(LIST_CRACK_FLASH);

        task_place(flash, place->x, place->y);
        task->own.crack.place++;
        if (task->own.crack.place == CRACK_PLACES) {
            CutscenePaletteCopy(ROW_HALVES, COLOURS_HALVES_GLOWING);
            return false;
        }
        task->wait = FRAMES_BETWEEN;
    }
    task->wait--;
    return true;
}

/*
 * @routine F0:705A CutsceneFlashTask
 * @routine F0:7062 CutsceneFlashBegin
 * @routine F0:706A CutsceneFlashShow
 * WHAT IT DOES: The task of a flash that goes through its pictures once.
 */
static bool CutsceneFlashTask(SceneTask *task)
{
    if (task->play.frames == FRAMES_HOLD) {
        return false;
    }
    CutsceneTaskDraw(task);
    return true;
}

/*
 * @routine F0:6F83 CutsceneSplitRandom
 * WHAT IT DOES: A random byte.
 * HOW: The bytes of the table are taken in order, and each is the place of a second one, which is added.
 */
static u8 CutsceneSplitRandom(void)
{
    u8 first;

    cutscene_random_count++;
    first = random_table[cutscene_random_count];
    return (u8)(random_table[first] + first);
}

/* A random place on a line: 0 to 63 after `least`. */
static u8 random_place(u8 least)
{
    enum { SPREAD = 64 };

    return (u8)(least + CutsceneSplitRandom() % SPREAD);
}

/*
 * @routine F0:6F97 CutsceneBurstAnywhere
 * WHAT IT DOES: One time in 8 puts a small flash somewhere on the body.
 */
static void CutsceneBurstAnywhere(void)
{
    enum { LEFT = 104, TOP = 152 };
    SceneTask *flash;
    u8 x, y;

    if (CutsceneSplitRandom() % 8 != 0) {
        return;
    }
    flash = CutsceneTaskStart(GROUP_FRONT, CutsceneFlashTask);
    CutscenePicturesBegin(flash, LIST_SMALL_BURST);
    x = random_place(LEFT);
    y = random_place(TOP);
    task_place(flash, x, y);
}

/*
 * @routine F0:6F4C CutsceneBurstOnCrack
 * WHAT IT DOES: One time in 32 puts a large flash at one of four places on the line of the crack.
 */
static void CutsceneBurstOnCrack(void)
{
    if (CutsceneSplitRandom() % 32 == 0) {
        SceneTask *flash = CutsceneTaskStart(GROUP_FRONT, CutsceneFlashTask);
        const ScreenPlace *place = &burst_places[CutsceneSplitRandom() % BURST_PLACES];

        CutscenePicturesBegin(flash, LIST_LARGE_BURST);
        task_place(flash, place->x, place->y);
    }
}

/* The two chances for a flash that each frame has. */
void CutsceneBursts(void)
{
    CutsceneBurstAnywhere();
    CutsceneBurstOnCrack();
}
