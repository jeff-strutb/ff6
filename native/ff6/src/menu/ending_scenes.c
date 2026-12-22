/*
 * ending_scenes.c: the ending's later scenes: each one sets up its ground,
 * colours, sprites and credits, then waits out its time.
 */
#include "menu/ending_figures.h"
#include "menu/ending_scenes.h"
#include "menu/menu_core.h"

static void set_pictures(MenuTask *task, u16 list)
{
    task->pictures = &ending_scene_pictures;
    task->list = list;
}

/* The credits go by the scene's frames. */
static void start_credits(MenuTaskRoutine *credits)
{
    ending_scene_frame = 0;
    MenuTaskStart(TASKS_FIGURES, credits);
}

static void look(u8 angle, s32 distance, s16 step)
{
    ending_camera.angle = angle;
    ending_camera.distance = distance;
    ending_camera.step = step;
    EndingGroundTables();
}

/*
 * @routine C3:CA71 EndingBackdropOpen
 * WHAT IT DOES: Brings in what the scenes with a backdrop above the ground share: the camera at rest, the backdrop, the
 * split of the screen, the haze and the colours.
 */
static void EndingBackdropOpen(s16 backdrop_down)
{
    EndingCameraReset();
    EndingSendBackdrop();
    EndingSplitTable();
    EndingCreditColoursBlack();
    ending_palette(&picture.colours[0], ENDING_SET_BACKDROP);
    EndingHazeTable();
    EndingHazeLayersTable();
    ending_backdrop_down(backdrop_down);
}

/*
 * @routine C3:C9CD EndingSceneDesignersOpen
 * WHAT IT DOES: Sets up the scene in which the sound programmer and the graphic designers are named: six swaying
 * sprites, a large one that bobs and one that stands. 1200 frames.
 */
void EndingSceneDesignersOpen(void)
{
    MenuTask *task;

    ending_ground_picture();
    EndingAddToLayer1();
    EndingGroundDesigners();
    EndingBackdropOpen(0x28);
    EndingSceneColours();
    look(0x6D, 0xFD00, 0x034C);
    EndingSwayersSecondSet();

    task = MenuTaskStart(TASKS_FIGURES, EndingBobberTask);
    set_pictures(task, SCENE_BOBBING);
    menu_task_place(task, 0x78, 0x58);
    task = EndingFigureStart();
    set_pictures(task, SCENE_STANDING);
    menu_task_place(task, 0x80, 0x80);

    EndingGroundColours();
    start_credits(EndingCreditsDesigners);
    EndingMovesStart(MOVES_DESIGNERS);
    MenuTaskStart(TASKS_BEHIND, EndingBackdropSlideBack);
    EndingCameraStart();
    ending_step = ENDING_STEP_DESIGNERS_END;
    menu_wait_frames = 1200;
    EndingLightenStart();
}

/*
 * @routine C3:CA8C EndingSceneDesignersEnd
 * WHAT IT DOES: Once the designers' scene has had its time, lets a sprite fly a great arc over it. 1800 frames more.
 */
void EndingSceneDesignersEnd(void)
{
    if (menu_wait_frames != 0) {
        return;
    }
    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 1800;
    MenuTaskStart(TASKS_HANDS, EndingArcTask);
}

/*
 * @routine C3:CD17 EndingSceneEngineersOpen
 * WHAT IT DOES: Sets up the scene in which the sound and system engineers are named: as the designers' scene, with
 * another way to look, the third set of six swaying sprites, one large sprite that sways up and down, and the backdrop
 * sliding the other way. 1200 frames.
 */
void EndingSceneEngineersOpen(void)
{
    MenuTask *task;

    ending_ground_picture();
    EndingAddToLayer1();
    EndingGroundSea();
    EndingBackdropOpen(0x28);
    EndingSceneColours();
    look(0xCD, 0xF000, 0x030B);
    EndingGroundColours();
    EndingSwayersThirdSet();

    task = EndingFloaterStart();
    set_pictures(task, SCENE_SWAYING);
    menu_task_place_x(task, 0x78);
    task->own.sway.middle_down = 0x58;
    EndingMovesStart(MOVES_ENGINEERS);

    start_credits(EndingCreditsEngineers);
    MenuTaskStart(TASKS_BEHIND, EndingBackdropSlideOn);
    EndingCameraStart();
    ending_step = ENDING_STEP_ENGINEERS_END;
    menu_wait_frames = 1200;
    EndingLightenStart();
}

/*
 * @routine C3:CDA0 EndingSceneEngineersEnd
 * WHAT IT DOES: Once the engineers' scene has had its time, sends four flying sprites through it. 1800 frames more.
 */
void EndingSceneEngineersEnd(void)
{
    static const u8 starts[4][2] = { { 0x00, 0x50 }, { 0x18, 0x40 }, { 0x40, 0x68 }, { 0x10, 0x48 } };

    if (menu_wait_frames != 0) {
        return;
    }
    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 1800;
    for (unsigned n = 0; n < 4; n++) {
        menu_task_place(EndingFlyerStart(), starts[n][0], starts[n][1]);
    }
}

/*
 * @routine C3:CEA6 EndingSceneThanksOpen
 * WHAT IT DOES: Sets up the scene with the test coordinators and the special thanks: the ground alone. 3600 frames.
 */
void EndingSceneThanksOpen(void)
{
    ending_ground_picture();
    EndingAddToLayer1();
    EndingGroundSea();
    EndingCameraReset();
    look(0, 0x1800, 0);
    EndingCreditColoursBlack();
    EndingGroundColours();
    EndingMovesStart(MOVES_THANKS);
    start_credits(EndingCreditsThanks);
    EndingCameraStart();
    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 3600;
    EndingLightenStart();
}

/*
 * @routine C3:CEEC EndingSceneLastNamesOpen
 * WHAT IT DOES: Sets up the scene with the last names of the credits: a low camera that creeps forward, two pairs of
 * swaying sprites, the nearer ones further apart, and one more at the left. 2220 frames.
 */
void EndingSceneLastNamesOpen(void)
{
    static const struct { u8 left, right; s8 middle_down; } pairs[2] = { { 0x44, 0xAC, 20 }, { 0x60, 0x90, -24 } };
    MenuTask *task;

    ending_ground_picture();
    EndingGroundSea();
    EndingSendExtraSprites();
    EndingBackdropOpen(0x10);
    look(0, 0x10100, 0x02DC);           /* the lines further up go on from there */
    EndingSceneColours();
    EndingGroundColours();
    start_credits(EndingCreditsLastNames);
    MenuTaskStart(TASKS_FRONT, EndingCreepForward);

    for (unsigned n = 0; n < 2; n++) {
        task = EndingPairLeftStart();
        menu_task_place_x(task, pairs[n].left);
        task->own.sway.middle_down = pairs[n].middle_down;
        task = EndingPairRightStart();
        menu_task_place_x(task, pairs[n].right);
        task->own.sway.middle_down = pairs[n].middle_down;
    }
    task = EndingFloaterStart();
    set_pictures(task, SCENE_AT_LEFT);
    menu_task_place_x(task, 0x48);
    task->own.sway.middle_down = -8;
    picture.at_head = true;             /* they hang in from above */

    ending_step = ENDING_STEP_WAIT;
    menu_wait_frames = 2220;
    EndingLightenStart();
}

/*
 * @routine C3:D02F EndingSceneRecedeOpen
 * WHAT IT DOES: Sets up the scene in which the ground, at first seen from quite near, draws away, with nothing round
 * it. Two of its tiles flicker. 150 frames.
 */
void EndingSceneRecedeOpen(void)
{
    enum { OUTSIDE_EMPTY = 1 };

    ending_ground_picture();
    EndingAddToLayer1();
    picture.mode7.outside = OUTSIDE_EMPTY;
    EndingGroundRecede();
    EndingCameraReset();
    EndingGroundAndSpritesOnly();
    ending_palette(&picture.colours[ENDING_COLOURS_NAMES], ENDING_SET_LETTERS);
    ending_palette(&picture.colours[ENDING_COLOURS_HEADINGS], ENDING_SET_LETTERS_SECOND);
    EndingGroundColours();
    EndingColoursAlike();
    picture.mode7.a = 1;
    picture.mode7.b = 0;
    picture.mode7.c = 0;
    picture.mode7.d = 1;
    ending_centre_set(8, 0x18);
    ending_scroll_set(-40, -48);
    MenuTaskStart(TASKS_FRONT, EndingDrawAwayTask);
    ending_step = ENDING_STEP_RECEDE_END;
    menu_wait_frames = 150;
    MenuTaskStart(TASKS_FRONT, EndingFlickerPairTask);
    EndingLightenStart();
}

/*
 * @routine C3:D096 EndingSceneRecedeEnd
 * WHAT IT DOES: Once the receding scene has had its time, starts its colours fading. 120 frames more, and then the
 * whole picture goes dark.
 */
void EndingSceneRecedeEnd(void)
{
    if (menu_wait_frames != 0) {
        return;
    }
    ending_step = ENDING_STEP_END;
    menu_wait_frames = 120;
    EndingSceneToBlackHalf();
    EndingOwnNameFadeOut();
}
