/* cutscene_tasks.c: the cutscenes' tasks: small routines that each run once a frame, up to 128 at a time. */
#include "cutscene/scenes.h"
#include "system/state.h"

u8 cutscene_task_count;
bool cutscene_waves_over;
bool cutscene_pictures_over;

static SceneTask tasks[SCENE_TASKS];
static SceneTask spare;                 /* never runs: for who starts a task when all places are taken */
STATE_LINKS(tasks, run);
STATE_LINKS(tasks, play.list);
STATE_LINKS(tasks, fade_colours);
STATE_LINKS(tasks, fade_goal);
STATE_LINK(spare.run);
STATE_LINK(spare.play.list);
STATE_LINK(spare.fade_colours);
STATE_LINK(spare.fade_goal);

/*
 * @routine F0:7485 CutsceneTasksClear
 * WHAT IT DOES: Ends all tasks and hides all sprites.
 */
void CutsceneTasksClear(void)
{
    cutscene_task_count = 0;
    CutsceneSpritesClear();
    for (unsigned i = 0; i < SCENE_TASKS; i++) {
        tasks[i] = (SceneTask){ 0 };
    }
}

/*
 * @routine F0:74DC CutsceneTaskStart
 * @routine F0:74E9 CutsceneTaskFindSlot
 * WHAT IT DOES: Starts a task in the first free place from its group's on.
 * HOW: Tasks run in the order of their places. One that is started further on than the task at work still runs in
 * this frame, one that is started before it from the next frame on. When all places are taken,
 * which no scene comes near to, the task does not begin.
 */
SceneTask *CutsceneTaskStart(u8 group, SceneTaskRoutine run)
{
    for (unsigned i = group * GROUP_PLACES; i < SCENE_TASKS; i++) {
        if (tasks[i].run == NULL) {
            tasks[i] = (SceneTask){ .run = run };
            cutscene_task_count++;
            return &tasks[i];
        }
    }
    spare = (SceneTask){ 0 };
    return &spare;
}

/*
 * @routine F0:750F CutsceneTasksRun
 * @routine F0:755C CutsceneTaskCall
 * WHAT IT DOES: Runs all tasks once; what they draw becomes the frame's sprites.
 */
void CutsceneTasksRun(void)
{
    cutscene_sprites_used = 0;
    picture.side_sprite_count = 0;
    for (unsigned i = 0; i < SCENE_TASKS; i++) {
        if (tasks[i].run != NULL && !tasks[i].run(&tasks[i])) {
            tasks[i].run = NULL;
            cutscene_task_count--;
        }
    }
    CutsceneSpritesHideRest();
}
