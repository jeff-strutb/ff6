/* ending_figures_start.c: the moving figures of the ending's cast scenes: which, where, and which task moves it. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"

/*
 * @routine C3:E9D2 EndingFigureStart
 * WHAT IT DOES: Starts a drifting figure behind the smaller ones.
 */
MenuTask *EndingFigureStart(void)
{
    return ending_sprite_start(TASKS_BEHIND, EndingDriftTask, LIST_UMARO);
}

/*
 * @routine C3:EA68 EndingFigureSetDown
 * @routine C3:EA6C EndingFigureWithLayer
 * WHAT IT DOES: Starts a figure that stays where it is in the scene: it goes along with the first layer.
 */
static void start_standing(u16 list, u8 x, u8 y)
{
    MenuTask *task = EndingFigureStart();

    task->list = list;
    menu_task_place(task, x, y);
    task->with_layer = true;
}

/*
 * @routine C3:E8C4 EndingUmaroFigure
 * WHAT IT DOES: Starts the standing figure of Umaro's scene.
 */
void EndingUmaroFigure(void)
{
    start_standing(LIST_UMARO, 196, 79);
}

/*
 * @routine C3:E8E3 EndingSetzerFigures
 * @routine C3:E97A EndingSetzerFigureStart
 * WHAT IT DOES: Starts the four figures that drift down across Setzer's scene, one of them to the left.
 * HOW: The last three show their first picture for a time of their own, so that the four are not in step. They are
 * begun here, since a task that begins by itself sets that time anew.
 */
void EndingSetzerFigures(void)
{
    static const struct {
        u8 x, y;
        s16 speed_across, speed_down;
        u8 first_frames;                /* 0: as the list has it */
    } figures[] = {
        { 80, 120, 32, 128, 0 }, { 72, 192, 64, 96, 4 }, { 152, 16, -32, 128, 12 }, { 208, 128, 160, 128, 18 }
    };

    for (unsigned i = 0; i < COUNT(figures); i++) {
        MenuTask *task = ending_sprite_start(TASKS_FRONT, EndingDriftTask, LIST_SETZER_FIGURES);

        menu_task_place(task, figures[i].x, figures[i].y);
        task->speed_across = figures[i].speed_across;
        task->speed_down = figures[i].speed_down;
        MenuPicturesBegin(task);
        if (figures[i].first_frames != 0) {
            task->frames_left = figures[i].first_frames;
        }
        task->state = ENDING_DRIFT_RUNS;
    }
}

/*
 * @routine C3:E994 EndingGauFigure
 * WHAT IT DOES: Starts the figure of Gau's scene; it is not to be seen for the first 180 frames.
 */
void EndingGauFigure(void)
{
    start_standing(LIST_GAU, 203, 95);
}

/*
 * @routine C3:E9B3 EndingShadowFigure
 * WHAT IT DOES: Starts the figure of Shadow's scene.
 */
void EndingShadowFigure(void)
{
    start_standing(LIST_SHADOW, 192, 87);
}

/*
 * @routine C3:E9E4 EndingGogoFigure
 * WHAT IT DOES: Starts the figure of Gogo's scene, a single small sprite.
 */
void EndingGogoFigure(void)
{
    start_standing(LIST_GOGO, 200, 97);
}

/*
 * @routine C3:EA03 EndingTerraFigure
 * WHAT IT DOES: Starts the figure of Terra's scene; it does not go along with the first layer.
 */
void EndingTerraFigure(void)
{
    MenuTask *task = EndingFigureStart();

    task->list = LIST_TERRA;
    menu_task_place(task, 128, 96);
}

/*
 * @routine C3:EA73 EndingSmallFigureStart
 * WHAT IT DOES: Starts one of the small figures of Mog's and Umaro's scenes.
 */
static MenuTask *EndingSmallFigureStart(u8 x)
{
    MenuTask *task = ending_sprite_start(TASKS_FIGURES, EndingSmallFigureTask, LIST_SMALL_STANDS);

    menu_task_place_x(task, x);
    return task;
}

/*
 * @routine C3:EA24 EndingMogFigures
 * WHAT IT DOES: Starts the figure of Mog's scene and the four small ones that hop and walk.
 */
void EndingMogFigures(void)
{
    static const u8 across[SMALL_FIGURES] = { 186, 198, 209, 220 };

    start_standing(LIST_MOG, 224, 111);
    for (unsigned i = 0; i < SMALL_FIGURES; i++) {
        (void)EndingSmallFigureStart(across[i]);
    }
}

/*
 * @routine C3:EA7C EndingUmaroSmallFigures
 * @routine C3:EAF5 EndingSmallFigureWalksAtOnce
 * WHAT IT DOES: Starts the four small figures that walk into Umaro's scene in a row, each for 20 frames longer than the
 * one before it. Each stands in its own way in the end.
 */
void EndingUmaroSmallFigures(void)
{
    enum { FIRST_WALKS = 420, LONGER = 20 };
    static const u8 across[SMALL_FIGURES] = { 58, 46, 33, 20 };

    for (unsigned i = 0; i < SMALL_FIGURES; i++) {
        MenuTask *task = EndingSmallFigureStart(across[i]);

        task->state = ENDING_SMALL_WALKS_IN;
        task->counter = (u16)(FIRST_WALKS + i * LONGER);
        task->own.figure.rest_list = (u16)(LIST_SMALL_RESTS + i);
    }
}

/*
 * @routine C3:EC24 EndingEdgarFigureStart
 * WHAT IT DOES: Starts the figure that comes into Edgar and Sabin's scene.
 */
void EndingEdgarFigureStart(void)
{
    (void)ending_sprite_start(TASKS_FIGURES, EndingEdgarFigureTask, LIST_EDGAR_FIGURE);
}

/*
 * @routine C3:EC2D EndingRelmFiguresStart
 * WHAT IT DOES: Starts the task that puts the figures into Relm's scene.
 */
void EndingRelmFiguresStart(void)
{
    (void)MenuTaskStart(TASKS_FRONT, EndingRelmFiguresTask);
}

/*
 * @routine C3:EC36 EndingCyanFiguresStart
 * WHAT IT DOES: Starts the task that puts the figures into Cyan's scene.
 */
void EndingCyanFiguresStart(void)
{
    (void)MenuTaskStart(TASKS_FRONT, EndingCyanFiguresTask);
}
