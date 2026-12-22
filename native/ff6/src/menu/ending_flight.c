/* ending_flight.c: the ending's scenes that fly over a landscape laid flat. */
#include "menu/ending_figures.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"

enum { QUARTER_DOT_LEFT = -64, FRAMES_A_DOT = 4, EIGHTH_DOT_UP = -32, RIGHT_EDGE = 0xF8 };

/* What comes in from the right begins past the picture's right edge, and so many frames before it is to be at the
   screen's. */
static int dots_before(void)
{
    return picture_last_column() + 1 - RIGHT_EDGE;
}

static u16 frames_before(void)
{
    return (u16)(dots_before() * FRAMES_A_DOT);
}

/* The producer's scene: what stands still above the horizon, its size in 256ths, and the ground below. */
static GroundBand upper_band;
static s16 upper_band_size;             /* $8E */
static GroundLines lower_band;

static void show_bands(void)
{
    const GroundBand below = {
        .scroll_x = picture.mode7.scroll_x, .scroll_y = picture.mode7.scroll_y,
        .centre_x = picture.mode7.centre_x, .centre_y = picture.mode7.centre_y
    };

    EndingGroundHorizonChannels(&upper_band, upper_band_size, 0, &below, &lower_band);
}

/*
 * @routine C3:C681 EndingBandsTask
 * @routine C3:C68B EndingBandsBegin
 * @routine C3:C69A EndingBandsGrow
 * @routine C3:C6BF EndingBandMoveOn
 * WHAT IT DOES: Task: the upper band is shown smaller and smaller, a step every other frame, and the ground below moves
 * a dot sideways each frame, with the middle of its turning.
 */
static bool EndingBandsTask(MenuTask *task)
{
    (void)task;
    if (menu_blank_count % 2 == 0) {
        upper_band_size++;
    }
    ending_scroll_set(picture.mode7.scroll_x - 1, picture.mode7.scroll_y);
    ending_centre_set(picture.mode7.centre_x - 1, picture.mode7.centre_y);
    show_bands();
    return true;
}

/* The credits go by the scene's frames. */
static void start_credits(MenuTaskRoutine *credits)
{
    ending_scene_frame = 0;
    MenuTaskStart(TASKS_FIGURES, credits);
}

/*
 * @routine C3:C5E1 EndingSceneTwoBands
 * WHAT IT DOES: Step 5: sets up the producer's scene, whose picture has two bands that move by themselves, with a
 * flicker and the credits. 540 frames.
 */
void EndingSceneTwoBands(void)
{
    EndingOtherLetterColours();
    ending_ground_picture();
    EndingGroundProducer();
    EndingCameraReset();
    upper_band = (GroundBand){ .scroll_x = -15, .scroll_y = 0x2E, .centre_x = 0x71, .centre_y = 0x8D };
    upper_band_size = 0x10;
    ending_camera.step = 0x5E;
    ending_camera.distance = 0x2F00;
    ending_centre_set(0x100, 0x311);
    ending_scroll_set(0x80, 0x291);
    ending_ground_lines(&lower_band);
    show_bands();
    start_credits(EndingCreditsProducer);
    MenuTaskStart(TASKS_FIGURES, EndingBandsTask);
    MenuTaskStart(TASKS_FRONT, EndingFlickerTask);
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingColoursAlike();
    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 540;
    EndingLightenStart();
}

/*
 * @routine C3:C794 EndingSceneCredits
 * WHAT IT DOES: Step 9: sets up the director's scene, a long flight with credits, steered by recorded moves. 960
 * frames.
 */
void EndingSceneCredits(void)
{
    EndingOtherLetterColours();
    ending_ground_picture();
    EndingGroundDirector();
    EndingCameraReset();
    EndingGroundTables();
    EndingSceneColours();
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingMovesStart(MOVES_CREDITS);
    start_credits(EndingCreditsDirector);
    EndingCameraStart();
    ending_step = ENDING_STEP_DIRECTOR_PIECE;
    menu_wait_frames = 960;
    EndingLightenStart();
}

/*
 * @routine C3:C84F EndingCrossingSet
 * WHAT IT DOES: Sets the pictures, the place at the right edge, the speed and the time of a piece that crosses the
 * picture, two dots across for each one up.
 */
static void EndingCrossingSet(MenuTask *task, u16 list, s32 down)
{
    task->pictures = &ending_scene_pictures;
    task->list = list;
    task->speed_across = QUARTER_DOT_LEFT;
    task->speed_down = EIGHTH_DOT_UP;
    task->counter = 1024 + 2 * frames_before();
    menu_task_place(task, RIGHT_EDGE + dots_before(), down + dots_before() / 2);
}

/* A sprite that moves for a number of frames: the caller sets all but this. */
static MenuTask *start_mover(u8 group)
{
    MenuTask *task = MenuTaskStart(group, EndingDriftTimedTask);

    task->across = 0;
    task->down = 0;
    task->with_layer = false;
    task->turned = false;
    return task;
}

/*
 * @routine C3:C846 EndingMoverStart
 * WHAT IT DOES: Starts a task that moves a sprite for a number of frames.
 */
MenuTask *EndingMoverStart(void)
{
    return start_mover(TASKS_HANDS);
}

/*
 * @routine C3:C802 EndingCrossingStart
 * WHAT IT DOES: Starts the two pieces that cross the picture together from its right edge, one below the other.
 */
static void EndingCrossingStart(void)
{
    EndingCrossingSet(EndingMoverStart(), SCENE_CROSSING_UPPER, 0xA0);
    EndingCrossingSet(start_mover(TASKS_BEHIND), SCENE_CROSSING_LOWER, 0xB0);
}

/*
 * @routine C3:C7D2 EndingStepCreditsPiece
 * WHAT IT DOES: Step 10: after the first part of the flight, lets a thing of two pieces cross the picture. 2160 frames
 * more.
 */
void EndingStepCreditsPiece(void)
{
    static bool started;

    if (!started && menu_wait_frames <= frames_before()) {
        started = true;
        EndingCrossingStart();
    }
    if (menu_wait_frames != 0) {
        return;
    }
    started = false;
    ending_step = ENDING_STEP_DIRECTOR_LAST;
    menu_wait_frames = 2160;
}

/*
 * @routine C3:C7E1 EndingStepCreditsLast
 * WHAT IT DOES: Step 11: at the end of the flight one of the ground's palettes goes to white in the last 120 frames.
 */
void EndingStepCreditsLast(void)
{
    enum { PALETTE = 48 };

    if (menu_wait_frames != 0) {
        return;
    }
    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 120;
    MenuPaletteFadeStart(&picture.colours[PALETTE], ending_colours[ENDING_SET_WHITE], 2);
}

/*
 * @routine C3:C87E EndingShortSetup
 * WHAT IT DOES: What the two short flights set up alike.
 */
static void EndingShortSetup(s32 distance, s16 step)
{
    ending_ground_picture();
    EndingGroundDirector();
    EndingCameraReset();
    EndingSceneColours();
    EndingCreditColoursBlack();
    ending_camera.distance = distance;
    ending_camera.step = step;
    EndingGroundTables();
    EndingGroundColours();
    EndingCameraStart();
}

/*
 * @routine C3:C869 EndingFlightFourSeconds
 * WHAT IT DOES: Step 2: sets up a flight of 240 frames.
 */
void EndingFlightFourSeconds(void)
{
    EndingShortSetup(0xF000, 0x0200);
    menu_wait_frames = 240;
    EndingMovesStart(MOVES_FOUR_SECONDS);
    ending_step = ENDING_STEP_WAIT;
    EndingLightenStart();
}

/*
 * @routine C3:C8AD EndingFlightTwoSeconds
 * WHAT IT DOES: Step 4: sets up a flight of 120 frames that rises and turns.
 * HOW: The step fits the distance as in the flight of four seconds: the ground's far edge is as near in both. The
 * original has 0x8000 for the step too, which gave every second pair of lines another distance.
 */
void EndingFlightTwoSeconds(void)
{
    EndingShortSetup(0x8000, 0x0100);
    menu_wait_frames = 120;
    EndingMovesStart(MOVES_TWO_SECONDS);
    ending_step = ENDING_STEP_WAIT;
    EndingLightenStart();
}

/*
 * @routine C3:C8D1 EndingScenePieces
 * WHAT IT DOES: Step 12: sets up the planners' scene, the flight in which pieces drift across the picture. 1080 frames.
 */
void EndingScenePieces(void)
{
    ending_ground_picture();
    EndingAddToLayer1();
    EndingGroundField();
    EndingCameraReset();
    ending_camera.distance = 0x1000;
    EndingGroundTables();
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingSceneColours();
    EndingMovesStart(MOVES_PIECES);
    EndingSwayersFirstSet();
    start_credits(EndingCreditsPlanners);
    EndingCameraStart();
    menu_wait_frames = 1080;
    ending_step = ENDING_STEP_PLANNERS_LAST;
    EndingLightenStart();
}

/* Gives a task one of the two sprites that come in slowly from the right. */
static void set_slow_sprite(MenuTask *task, u16 list)
{
    task->pictures = &ending_scene_pictures;
    task->list = list;
    task->speed_across = QUARTER_DOT_LEFT;
    menu_task_place(task, RIGHT_EDGE + dots_before(), 0x50);
}

/*
 * @routine C3:C9A2 EndingLateSpriteTask
 * @routine C3:C9AA EndingLateSpriteBegin
 * @routine C3:C9BC EndingLateSpriteMove
 * WHAT IT DOES: Task: a sprite that waits 64 frames, not drawn, before it moves.
 */
static bool EndingLateSpriteTask(MenuTask *task)
{
    if (task->state == 0) {
        task->state++;
        task->counter = 64;
        MenuPicturesBegin(task);
    }
    if (task->counter == 0) {
        EndingDriftStep(task);
    } else {
        task->counter--;
    }
    return true;
}

/*
 * @routine C3:C94E EndingLastSpritesStart
 * WHAT IT DOES: Starts two sprites that come in from the right edge at the same height, the second 64 frames after the
 * first.
 */
static void EndingLastSpritesStart(void)
{
    MenuTask *second;

    set_slow_sprite(EndingFigureStart(), SCENE_COMER_FIRST);
    second = MenuTaskStart(TASKS_HANDS, EndingLateSpriteTask);
    second->across = 0;
    second->down = 0;
    second->speed_down = 0;
    second->with_layer = false;
    second->turned = false;
    set_slow_sprite(second, SCENE_COMER_SECOND);
}

/*
 * @routine C3:C917 EndingStepPiecesLast
 * WHAT IT DOES: Step 13: after the first part of that flight, starts two more sprites. 720 frames more.
 */
void EndingStepPiecesLast(void)
{
    static bool started;

    if (!started && menu_wait_frames <= frames_before()) {
        started = true;
        EndingLastSpritesStart();
    }
    if (menu_wait_frames != 0) {
        return;
    }
    started = false;
    ending_step = ENDING_STEP_END;
    menu_wait_frames = 720;
}
