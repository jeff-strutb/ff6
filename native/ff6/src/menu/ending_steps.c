/* ending_steps.c: the program that runs the ending's scenes, and the steps they all share. */
#include "menu/ending_figures.h"

#include "menu/ending_scenes.h"
#include "menu/menu_core.h"
#include "menu/menu_party.h"
#include "system/state.h"
#include "system/system.h"

enum { FULL_BRIGHTNESS = 15 };

EndingStep ending_step;
u16 ending_scene_frame;
bool ending_other_letters;

static void EndingStepEnd(void);
static void EndingStepGone(void);
static void EndingStepWait(void);

typedef void SceneStep(void);

/* The original's table names a routine for every number up to 138; those left out here are asked for by no scene. */
static SceneStep *const scene_steps[ENDING_STEPS] = {
    [ENDING_STEP_END] = EndingStepEnd,
    [ENDING_STEP_GONE] = EndingStepGone,
    [ENDING_STEP_FLIGHT_FOUR] = EndingFlightFourSeconds,
    [ENDING_STEP_WAIT] = EndingStepWait,
    [ENDING_STEP_FLIGHT_TWO] = EndingFlightTwoSeconds,
    [ENDING_STEP_PRODUCER] = EndingSceneTwoBands,
    [ENDING_STEP_DIRECTOR] = EndingSceneCredits,
    [ENDING_STEP_DIRECTOR_PIECE] = EndingStepCreditsPiece,
    [ENDING_STEP_DIRECTOR_LAST] = EndingStepCreditsLast,
    [ENDING_STEP_PLANNERS] = EndingScenePieces,
    [ENDING_STEP_PLANNERS_LAST] = EndingStepPiecesLast,
    [ENDING_STEP_DESIGNERS] = EndingSceneDesignersOpen,
    [ENDING_STEP_DESIGNERS_END] = EndingSceneDesignersEnd,
    [ENDING_STEP_ENGINEERS] = EndingSceneEngineersOpen,
    [ENDING_STEP_ENGINEERS_END] = EndingSceneEngineersEnd,
    [ENDING_STEP_THANKS] = EndingSceneThanksOpen,
    [ENDING_STEP_LAST_NAMES] = EndingSceneLastNamesOpen,
    [ENDING_STEP_RECEDE] = EndingSceneRecedeOpen,
    [ENDING_STEP_RECEDE_END] = EndingSceneRecedeEnd,

    [ENDING_STEP_SHADOW] = EndingShadowOpen,
    [ENDING_STEP_SHADOW_OWN] = EndingOwnNameStep,
    [ENDING_STEP_SHADOW_FULL] = EndingFullNameStep,
    [ENDING_STEP_SHADOW_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_STILL] = EndingStillSceneOpen,
    [ENDING_STEP_STILL_MOVES] = EndingStillSceneMoves,
    [ENDING_STEP_STILL_PAUSE] = EndingStillScenePause,
    [ENDING_STEP_STILL_OUT] = EndingStillSceneOut,
    [ENDING_STEP_CYAN] = EndingCyanOpen,
    [ENDING_STEP_CYAN_OWN] = EndingOwnNameStep,
    [ENDING_STEP_CYAN_FULL] = EndingFullNameStep,
    [ENDING_STEP_CYAN_OUT] = EndingOutStep,
    [ENDING_STEP_NAME_OUT] = EndingFullNameOut,
    [ENDING_STEP_MOG] = EndingMogOpen,
    [ENDING_STEP_MOG_OWN] = EndingOwnNameStep,
    [ENDING_STEP_MOG_FULL] = EndingFullNameStep,
    [ENDING_STEP_MOG_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_EDGAR] = EndingEdgarOpen,
    [ENDING_STEP_EDGAR_OWN] = EndingOwnNameStep,
    [ENDING_STEP_EDGAR_FULL] = EndingFullNameStepFirst,
    [ENDING_STEP_SABIN_OWN] = EndingSabinOwnName,
    [ENDING_STEP_EDGAR_GONE] = EndingFirstNameGone,
    [ENDING_STEP_SABIN_FULL] = EndingSabinFullName,
    [ENDING_STEP_GOGO] = EndingGogoOpen,
    [ENDING_STEP_GOGO_OWN] = EndingOwnNameStep,
    [ENDING_STEP_GOGO_FULL] = EndingFullNameStep,
    [ENDING_STEP_GOGO_OUT] = EndingOutStep,
    [ENDING_STEP_TITLE] = EndingTitleSceneOpen,
    [ENDING_STEP_TITLE_PAUSE] = EndingTitleScenePause,
    [ENDING_STEP_TITLE_COMES] = EndingTitleSceneTitle,
    [ENDING_STEP_TITLE_OUT] = EndingTitleSceneOut,
    [ENDING_STEP_SABIN_OUT] = EndingOutStep,
    [ENDING_STEP_GAU] = EndingGauOpen,
    [ENDING_STEP_GAU_OWN] = EndingOwnNameStep,
    [ENDING_STEP_GAU_FULL] = EndingGauFullName,
    [ENDING_STEP_GAU_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_TERRA] = EndingTerraOpen,
    [ENDING_STEP_TERRA_OWN] = EndingOwnNameStep,
    [ENDING_STEP_TERRA_FULL] = EndingTerraFullName,
    [ENDING_STEP_TERRA_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_LOCKE] = EndingLockeOpen,
    [ENDING_STEP_LOCKE_OWN] = EndingOwnNameStep,
    [ENDING_STEP_LOCKE_FULL] = EndingFullNameStepFirst,
    [ENDING_STEP_CELES_OWN] = EndingCelesOwnName,
    [ENDING_STEP_LOCKE_GONE] = EndingFirstNameGone,
    [ENDING_STEP_CELES_FULL] = EndingCelesFullName,
    [ENDING_STEP_CELES_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_RELM] = EndingRelmOpen,
    [ENDING_STEP_RELM_OWN] = EndingOwnNameStep,
    [ENDING_STEP_RELM_FULL] = EndingFullNameStep,
    [ENDING_STEP_RELM_OUT] = EndingOutStepDrifting,
    [ENDING_STEP_STRAGO] = EndingStragoOpen,
    [ENDING_STEP_STRAGO_OWN] = EndingOwnNameStep,
    [ENDING_STEP_STRAGO_FULL] = EndingFullNameStep,
    [ENDING_STEP_STRAGO_OUT] = EndingOutStep,
    [ENDING_STEP_SETZER] = EndingSetzerOpen,
    [ENDING_STEP_SETZER_OWN] = EndingOwnNameStep,
    [ENDING_STEP_SETZER_FULL] = EndingFullNameStep,
    [ENDING_STEP_SETZER_OUT] = EndingSetzerOut,
    [ENDING_STEP_SETZER_NAME_OUT] = EndingSetzerNameOut,
    [ENDING_STEP_UMARO] = EndingUmaroOpen,
    [ENDING_STEP_UMARO_OWN] = EndingOwnNameStep,
    [ENDING_STEP_UMARO_FULL] = EndingFullNameStep,
    [ENDING_STEP_UMARO_OUT] = EndingOutStepDrifting
};

/* Everything as a scene finds it: no tasks, nothing drawn, the screen off. */
static void open_program(void)
{
    enum { NAME_WAITS = 300 };

    MenuClearVariables();
    menu_wait_frames = 0;
    menu_show_first = false;
    ending_scene_frame = 0;
    ending_names_end = false;
    ending_full_name_wait = NAME_WAITS;
    ending_other_letters = false;

    picture_reset();
    MenuScreenRegisters();
    picture.wide = true;
    picture.tall = true;
    picture.off = true;
    MenuPadsSetup();
    MenuTasksClear();
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        map_fill(&menu_maps[layer], 0, 0, menu_maps[layer].width, menu_maps[layer].height, (Cell){ 0 });
    }
    tiles_clear(&menu_sprites, 0, menu_sprites.count);
    tiles_clear(&ending_name_letters, 0, ending_name_letters.count);
}

/* Whose work of each frame rests while a scene of the ending plays. */
static const FrameWork *callers_work;
STATE_LINK(callers_work);

/*
 * @routine C3:C51C EndingSceneRun
 * @routine C3:C5A5 EndingLoop
 * WHAT IT DOES: Shows one scene of the ending, from a black screen to a black screen: each frame the step the scene is
 * at, then all tasks, until the step is ENDING_STEP_LEAVE.
 */
Flow EndingSceneRun(void)
{
    enum { START, STEP, SHOWN };
    static const FrameWork work = { .run = MenuVblankInterrupt, .frames_late = 0 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        callers_work = system_frame_work(&work);
        open_program();
        ending_step = (EndingStep)menu_request.operand;
        step->at = STEP;
        // fall through
    case STEP:
        if (ending_step >= ENDING_STEPS || scene_steps[ending_step] == NULL) {
            break;
        }
        scene_steps[ending_step]();
        if (menu_show_first) {
            menu_show_first = false;
            step->at = SHOWN;
            return flow_wait();
        }
        MenuTasksRun();
        return flow_wait();
    case SHOWN:
        picture.brightness = FULL_BRIGHTNESS;
        step->at = STEP;
        MenuTasksRun();
        return flow_wait();
    }
    picture_reset();
    system_frame_work(callers_work);
    return flow_done();
}

/*
 * @routine C3:C5DC EndingOtherLetterColours
 * WHAT IT DOES: Chooses the second pair of palettes that the credits' letters can come up in.
 */
void EndingOtherLetterColours(void)
{
    ending_other_letters = true;
}

/*
 * @routine C3:C59F EndingAddToLayer1
 * WHAT IT DOES: Colour is added to the first layer alone.
 */
void EndingAddToLayer1(void)
{
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1;
}

/*
 * @routine C3:C5BE EndingStepEnd
 * WHAT IT DOES: Waits for the scene's time to pass and lets the picture go dark, in 15 frames.
 */
static void EndingStepEnd(void)
{
    enum { DARK_AFTER = 15 };

    if (menu_wait_frames != 0) {
        return;
    }
    ending_step = ENDING_STEP_GONE;
    menu_wait_frames = DARK_AFTER;
    (void)MenuTaskStart(TASKS_FRONT, EndingDarkenTask);
}

/*
 * @routine C3:C5D4 EndingStepGone
 * @routine C3:E269 EndingStop
 * WHAT IT DOES: Leaves the scene when the picture is dark.
 */
static void EndingStepGone(void)
{
    if (menu_wait_frames == 0) {
        ending_step = ENDING_STEP_LEAVE;
    }
}

/*
 * @routine C3:C8A6 EndingStepWait
 * WHAT IT DOES: Waits for the scene's time to pass; the frame after, ENDING_STEP_END finds it over as well and lets the
 * picture go dark.
 */
static void EndingStepWait(void)
{
    if (menu_wait_frames == 0) {
        ending_step = ENDING_STEP_END;
    }
}

/*
 * @routine C3:C66C EndingLightenStart
 * WHAT IT DOES: Lets the picture come up from the dark, a step of brightness each frame.
 */
void EndingLightenStart(void)
{
    picture.off = false;
    (void)MenuTaskStart(TASKS_FRONT, EndingBrightenTask);
}

/*
 * @routine C3:C675 EndingShowNow
 * WHAT IT DOES: Shows a picture at once in place of letting it come up slowly: one frame at the lowest brightness, then
 * all of it.
 * HOW: The program waits that frame before it runs the tasks.
 */
void EndingShowNow(void)
{
    picture.brightness = 1;
    picture.off = false;
    menu_show_first = true;
}
