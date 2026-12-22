/* ending_sprites.c: the ending's flying and swaying sprites: tasks that move by a sine or along a path. */
#include "menu/ending_figures.h"

#include "data/ending_figures_tables.h"
#include "menu/ending_scenes.h"

enum { BEGINS, RUNS };                  /* a task's states */
enum { SPRITE_SIDE = 24 };              /* the largest of those that fly away */

static bool out_at_left(const MenuTask *task)
{
    return menu_task_x(task) <= picture_first_column() - SPRITE_SIDE;
}

/*
 * @routine C3:CC31 EndingWaveSixteenth
 * WHAT IT DOES: How far a sprite is from the middle of its sway, in 1/256 dots: at most eight dots.
 */
static s32 EndingWaveSixteenth(s16 wave)
{
    return wave / 16;
}

/*
 * @routine C3:CB94 EndingSwayAcross
 * WHAT IT DOES: Sets a sprite's place across by a cosine about its middle.
 */
static void EndingSwayAcross(MenuTask *task)
{
    task->across = task->own.sway.middle_across * 256 + EndingWaveSixteenth(EndingCosine(task->own.sway.angle));
}

/*
 * @routine C3:CBFF EndingSwayDown
 * WHAT IT DOES: Sets a sprite's place down by a sine about its middle.
 */
static void EndingSwayDown(MenuTask *task)
{
    task->down = task->own.sway.middle_down * 256 + EndingWaveSixteenth(EndingSine(task->own.sway.angle));
}

/*
 * @routine C3:CB68 EndingSwayerTask
 * @routine C3:CB70 EndingSwayerBegin
 * @routine C3:CB87 EndingSwayerMove
 * WHAT IT DOES: The task of a small sprite that sways from side to side, a turn in 256 frames.
 */
static bool EndingSwayerTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->state = RUNS;
        MenuPicturesBegin(task);
    }
    EndingSwayAcross(task);
    task->own.sway.angle++;
    EndingDriftStep(task);
    return true;
}

/*
 * @routine C3:CB5F EndingSwayerStart
 * WHAT IT DOES: Starts the six small swaying sprites of a set. Each begins at an angle of its own, so that they do not
 * sway in step.
 */
static void start_swayers(unsigned set, bool with_layer)
{
    for (unsigned i = 0; i < SWAYERS; i++) {
        const EndingSwayer *swayer = &ending_swayers[set][i];
        MenuTask *task = ending_sprite_start(TASKS_FIGURES, EndingSwayerTask, (u16)(LIST_SWAYERS + set * SWAYERS + i));

        task->own.sway.middle_across = swayer->middle;
        if (with_layer) {               /* where it is on the screen as the scene opens */
            s16 scroll = picture.layer[LAYER_1].scroll_x;

            task->own.sway.middle_across = (s16)((u8)(swayer->middle - scroll) + scroll);
        }
        task->own.sway.angle = ending_swayer_angles[i];
        menu_task_place_y(task, swayer->y);
        task->with_layer = with_layer;
    }
}

/*
 * @routine C3:CAC7 EndingSwayersFirstSet
 * WHAT IT DOES: Starts six small swaying sprites that go along with the picture's first layer: the planners' scene.
 */
void EndingSwayersFirstSet(void)
{
    start_swayers(0, true);
}

/*
 * @routine C3:CAFD EndingSwayersSecondSet
 * WHAT IT DOES: Starts the six small swaying sprites of the designers' scene.
 */
void EndingSwayersSecondSet(void)
{
    start_swayers(1, false);
}

/*
 * @routine C3:CB2E EndingSwayersThirdSet
 * WHAT IT DOES: Starts the six small swaying sprites of the engineers' scene.
 */
void EndingSwayersThirdSet(void)
{
    start_swayers(2, false);
}

/*
 * @routine C3:CC38 EndingPuffStart
 * WHAT IT DOES: Every fourth frame starts a small sprite that drifts away from the bobbing one, for 24 frames.
 */
static void EndingPuffStart(void)
{
    enum { FRAMES = 24, ONE_DOT = 256, HALF_DOT = 128 };
    MenuTask *puff;

    if (menu_blank_count % 4 != 0) {
        return;
    }
    puff = EndingMoverStart();
    puff->pictures = &ending_figures_pictures;
    puff->list = LIST_PUFF;
    puff->speed_across = ONE_DOT;
    puff->speed_down = -HALF_DOT;
    puff->counter = FRAMES;
    puff->across = 126 * 256;
    puff->down = 124 * 256;
}

/*
 * @routine C3:CBC6 EndingBobberTask
 * @routine C3:CBCE EndingBobberBegin
 * @routine C3:CBE6 EndingBobberMove
 * WHAT IT DOES: The task of the designers' scene's large sprite, which bobs up and down about line 64. For part of each
 * turn it gives off puffs.
 */
bool EndingBobberTask(MenuTask *task)
{
    enum { PUFFS_END = 56 };

    if (task->state == BEGINS) {
        task->state = RUNS;
        task->own.sway.angle = 0;
        task->own.sway.middle_down = 64;
        task->across = 120 * 256;
        MenuPicturesBegin(task);
    }
    EndingSwayDown(task);
    task->own.sway.angle++;
    if (task->own.sway.angle < PUFFS_END) {
        EndingPuffStart();
    }
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:CC79 EndingArcTask
 * @routine C3:CC81 EndingArcBegin
 * @routine C3:CCA8 EndingArcMove
 * WHAT IT DOES: The task of a sprite that flies a great arc across the picture, about its upper left corner, until it
 * is out of it.
 */
bool EndingArcTask(MenuTask *task)
{
    enum { FIRST_ANGLE = 16 };

    if (task->state == BEGINS) {
        task->state = RUNS;
        task->pictures = &ending_figures_pictures;
        task->list = LIST_ARC;
        task->with_layer = false;
        task->turned = false;
        task->counter = FIRST_ANGLE;
        MenuPicturesBegin(task);
    } else if (out_at_left(task) || menu_task_y(task) < picture_first_line() - SPRITE_SIDE) {
        return false;
    }
    task->across = 2 * EndingCosine((u8)task->counter);
    task->down = EndingSine((u8)task->counter);
    task->counter++;
    MenuTaskDraw(task);
    return true;
}

enum { FLYER_BEGINS, FLYER_FLIES, FLYER_LEAVES };

/*
 * @routine C3:CE43 EndingFlyerNextLeg
 * WHAT IT DOES: Gives a flying sprite its next leg: speeds, and the frames it lasts. The last one lasts until the
 * sprite is out of the picture.
 */
static void EndingFlyerNextLeg(MenuTask *task)
{
    const EndingFlyerLeg *leg = &ending_flyer_legs[task->who];

    task->who++;
    task->state = task->who == FLYER_LEGS ? FLYER_LEAVES : FLYER_FLIES;
    task->speed_across = leg->across;
    task->speed_down = leg->down;
    task->counter = leg->frames;
}

/*
 * @routine C3:CDEA EndingFlyerTask
 * @routine C3:CE00 EndingFlyerBegin
 * @routine C3:CE1F EndingFlyerMove
 * @routine C3:CE33 EndingFlyerLeave
 * WHAT IT DOES: The task of a sprite that flies a path of seven legs and then on to the left edge, where it ends.
 */
bool EndingFlyerTask(MenuTask *task)
{
    switch (task->state) {
    case FLYER_BEGINS:
        task->who = 0;
        EndingFlyerNextLeg(task);
        MenuPicturesBegin(task);
        break;
    case FLYER_LEAVES:
        EndingDriftStep(task);
        return !out_at_left(task);
    default:
        if (task->counter == 0) {
            EndingFlyerNextLeg(task);
        }
        break;
    }
    task->counter--;
    EndingDriftStep(task);
    return true;
}

/*
 * @routine C3:CD97 EndingFlyerStart
 * WHAT IT DOES: Starts one of the four flying sprites of the engineers' scene.
 */
MenuTask *EndingFlyerStart(void)
{
    return ending_sprite_start(TASKS_FIGURES, EndingFlyerTask, LIST_FLYER);
}

/*
 * @routine C3:CFF8 EndingFloaterTask
 * @routine C3:D000 EndingFloaterBegin
 * @routine C3:D00B EndingFloaterMove
 * WHAT IT DOES: The task of a sprite that sways up and down, a turn in 256 frames.
 */
bool EndingFloaterTask(MenuTask *task)
{
    if (task->state == BEGINS) {
        task->state = RUNS;
        task->own.sway.angle = 0;
        MenuPicturesBegin(task);
    }
    EndingSwayDown(task);
    task->own.sway.angle++;
    MenuTaskDraw(task);
    return true;
}

/*
 * @routine C3:CFDC EndingFloaterStart
 * WHAT IT DOES: Starts a sprite that sways up and down; the caller sets the pictures, the place across and the middle.
 */
MenuTask *EndingFloaterStart(void)
{
    return ending_sprite_start(TASKS_FIGURES, EndingFloaterTask, LIST_PAIR_LEFT);
}

/*
 * @routine C3:CFB2 EndingPairLeftStart
 * WHAT IT DOES: Starts the left sprite of a pair in the last names' scene.
 */
MenuTask *EndingPairLeftStart(void)
{
    return EndingFloaterStart();
}

/*
 * @routine C3:CFC7 EndingPairRightStart
 * WHAT IT DOES: Starts the right sprite of a pair in the last names' scene.
 */
MenuTask *EndingPairRightStart(void)
{
    MenuTask *task = EndingFloaterStart();

    task->list = LIST_PAIR_RIGHT;
    return task;
}
