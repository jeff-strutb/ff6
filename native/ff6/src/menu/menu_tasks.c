/* menu_tasks.c: the menu's tasks: up to 64 small routines that each run once a frame and draw their sprites. */
#include <stdio.h>

#include "data/data.h"
#include "menu/menu_core.h"
#include "system/state.h"

enum { TASKS = 64, GROUP_PLACES = 8 };
static MenuTask tasks[TASKS];
static MenuTask *running;               /* NULL while a step runs */
STATE_LINKS(tasks, run);
STATE_LINKS(tasks, pictures);
STATE_LINKS(tasks, started_by);
STATE_LINKS(tasks, fade_colours);
STATE_LINKS(tasks, fade_goal);
STATE_LINK(running);

void menu_pictures_bind(MenuPictures *pictures, const char *name, u32 lists)
{
    char section[64];

    snprintf(section, sizeof section, "%s_lists", name);
    pictures->lists = data_section(section, sizeof *pictures->lists, lists, NULL);
    snprintf(section, sizeof section, "%s_frames", name);
    pictures->frames = data_section(section, sizeof *pictures->frames, 0, NULL);
    snprintf(section, sizeof section, "%s_pictures", name);
    pictures->pictures = data_section(section, sizeof *pictures->pictures, 0, NULL);
    snprintf(section, sizeof section, "%s_pieces", name);
    pictures->pieces = data_section(section, sizeof *pictures->pieces, 0, NULL);
}

/*
 * @routine C3:114E MenuSpritesHide
 * WHAT IT DOES: Takes all sprites off the picture.
 */
static void MenuSpritesHide(void)
{
    for (unsigned i = 0; i < SPRITES; i++) {
        picture.sprites[i].shown = false;
    }
}

/*
 * @routine C3:1114 MenuTasksClear
 * WHAT IT DOES: Forgets all tasks and hides all sprites.
 */
void MenuTasksClear(void)
{
    MenuSpritesHide();
    for (unsigned i = 0; i < TASKS; i++) {
        tasks[i] = (MenuTask){ .run = NULL };
    }
}

/*
 * @routine C3:1173 MenuTaskStart
 * @routine C3:118B MenuTaskFindSlot
 * WHAT IT DOES: Starts a task in the first free place from its group's on.
 * HOW: Tasks run in the order of their places, so one started further on than the task at work still runs in this
 * frame. No menu comes near to filling all places; if one did, the last place would go to the new task.
 */
MenuTask *MenuTaskStart(u8 group, MenuTaskRoutine *run)
{
    for (unsigned i = group * GROUP_PLACES; i < TASKS; i++) {
        if (tasks[i].run == NULL) {
            tasks[i].run = run;
            tasks[i].started_by = running;
            return &tasks[i];
        }
    }
    tasks[TASKS - 1] = (MenuTask){ .run = run, .started_by = running };
    return &tasks[TASKS - 1];
}

/*
 * @routine C3:11B0 MenuTasksRun
 * @routine C3:1203 MenuTaskCall
 * WHAT IT DOES: Runs all tasks once and builds the frame's sprites from what they draw.
 */
void MenuTasksRun(void)
{
    menu_sprites_begin();
    for (unsigned i = 0; i < TASKS; i++) {
        MenuTask *task = &tasks[i];

        if (task->run != NULL) {
            running = task;
            if (!task->run(task)) {
                task->run = NULL;
                task->state = 0;
                task->with_layer = false;
                task->turned = false;
                task->ends = false;
                task->who = 0;
                task->own_palette = false;
                task->palette = 0;
                task->started_by = NULL;
            }
        }
    }
    running = NULL;
    MenuSpritesHideRest();
}

/*
 * @routine C3:1206 MenuPicturesBegin
 * WHAT IT DOES: Starts a task's list of pictures from its first one.
 */
void MenuPicturesBegin(MenuTask *task)
{
    task->frame = 0;
    MenuSpriteStepFrames(task);
}

/*
 * @routine C3:1227 MenuPicturesStep
 * WHAT IT DOES: Moves a task's list of pictures on by a frame.
 */
void MenuPicturesStep(MenuTask *task)
{
    while (task->frames_left != FRAMES_HOLD) {
        if (task->frames_left == FRAMES_AGAIN) {
            task->frame = 0;
        } else if (task->frames_left != 0) {
            task->frames_left--;
            return;
        } else {
            task->frame++;
        }
        MenuSpriteStepFrames(task);
    }
}

/*
 * @routine C3:1221 MenuTaskDraw
 * WHAT IT DOES: Moves a task's list of pictures on by a frame and draws the picture.
 */
void MenuTaskDraw(MenuTask *task)
{
    MenuPicturesStep(task);
    MenuSpriteDraw(task);
}
