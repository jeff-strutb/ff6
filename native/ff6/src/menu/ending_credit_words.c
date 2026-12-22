/* ending_credit_words.c: lines of the ending's credits, floated up the screen by tasks. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"

/* The colours of the card on the screen have been brought up by the first of its lines, and not yet taken away. */
static bool letters_lit;

/*
 * @routine C3:DC44 EndingWordsTask
 * @routine C3:DC4C EndingWordsLineBegin
 * @routine C3:DC84 EndingWordsLineRun
 * WHAT IT DOES: Task: one line of credit words. It begins 32 dots lower, rises for 64 frames, stands, fades and ends.
 * HOW: All lines of a card have the same colours, so only the first to come here starts the fade in, and later the fade
 * out.
 */
static bool EndingWordsTask(MenuTask *task)
{
    enum { BEGINS, RUNS };
    enum { LOWER = 32, HALF_DOT = 128 };
    enum { STOPS_AT = 356, FADES_AT = 128 };            /* frames left */

    if (task->state == BEGINS) {
        task->state = RUNS;
        menu_task_place_y(task, menu_task_y(task) + LOWER);
        task->speed_across = 0;
        task->speed_down = -HALF_DOT;
        MenuPicturesBegin(task);
        if (!letters_lit) {
            letters_lit = true;
            if (ending_other_letters) {
                EndingLettersFadeInOther();
            } else {
                EndingLettersFadeIn();
            }
        }
    }
    if (task->counter == 0) {
        return false;
    }
    if (task->counter == STOPS_AT) {
        task->speed_down = 0;
    }
    if (task->counter == FADES_AT && letters_lit) {
        letters_lit = false;
        EndingLettersFadeOut();
    }
    EndingDriftStep(task);
    task->counter--;
    return true;
}

/*
 * @routine C3:DC14 EndingWordsStartLine
 * WHAT IT DOES: Starts the task that shows one line of credit words, for 420 frames.
 */
static void EndingWordsStartLine(const EndingCreditLine *line)
{
    enum { LINE_FRAMES = 420 };
    MenuTask *task;

    letters_lit = false;
    task = ending_sprite_start(TASKS_FRONT, EndingWordsTask, line->list);
    task->counter = LINE_FRAMES;
    menu_task_place(task, line->x, line->y);
}

/*
 * @routine C3:DBA5 EndingWordsShowGroup
 * WHAT IT DOES: Starts one task for each line of a card.
 */
void EndingWordsShowGroup(const EndingCreditLine *lines, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        EndingWordsStartLine(&lines[i]);
    }
}
