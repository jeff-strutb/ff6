/* scene_control.c: how a scene runs: set up, its steps frame by frame, and the fade out that ends it. */
#include "cutscene/cutscene.h"
#include "cutscene/scenes.h"
#include "input/pads.h"
#include "sound/sound.h"
#include "system/game.h"
#include "system/state.h"

enum { FADE_FRAMES = 15 };

bool cutscene_title_shows;

typedef void (*SceneStep)(void);

/*
 * @routine F0:55A0 CutsceneFadeOutTask
 * @routine F0:55A8 CutsceneFadeOutStart
 * @routine F0:55B2 CutsceneFadeOutStep
 * WHAT IT DOES: The task that darkens the screen at a scene's end: from full brightness, a level less each frame, and
 * black when the time is up.
 */
static bool CutsceneFadeOutTask(SceneTask *task)
{
    if (task->state == 0) {
        task->state = 1;
        task->own.darken.level = 15;
    }
    if (cutscene_countdown == 0) {
        picture.off = true;
        return false;
    }
    picture.brightness = task->own.darken.level;
    task->own.darken.level--;
    return true;
}

/*
 * Runs a scene's steps, one a frame with all tasks after it, until the last has ended the scene or the A button cuts
 * it short; then darkens the screen while the tasks go on.
 */
static Flow play_steps(const SceneStep *steps, bool may_be_cut_short)
{
    enum { FIRST_FRAME, ACTING, DARKENING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == FIRST_FRAME) {
        step->at = ACTING;
    } else {
        CutsceneFrameTurn();
    }
    if (step->at == ACTING) {
        if (cutscene_step != SCENE_OVER) {
            steps[cutscene_step]();
            if (!may_be_cut_short || !CutsceneCutShort()) {
                CutsceneTasksRun();
                return flow_wait();
            }
        }
        cutscene_countdown = FADE_FRAMES;
        CutsceneTaskStart(GROUP_FRONT, CutsceneFadeOutTask);
        step->at = DARKENING;
    }
    if (cutscene_countdown != 0) {
        CutsceneTasksRun();
        return flow_wait();
    }
    return flow_done();
}

/*
 * @routine F0:5043 CutsceneStopSound
 * WHAT IT DOES: Stops the music and the effects.
 */
static void CutsceneStopSound(void)
{
    SoundRequest(SOUND_STOP_ALL, 0, 0, 0);
}

/* Whose work of each frame rests while a scene plays. */
static const FrameWork *callers_work;
STATE_LINK(callers_work);

/*
 * @routine F0:502F CutsceneSetUpMachine
 * WHAT IT DOES: A whole scene: puts the caller's work of each frame aside, prepares the scene, plays it, and leaves
 * an empty, black screen and the caller's frame work as it was.
 */
static Flow run_scene(void (*set_up)(void), Flow (*play)(void), bool stops_sound)
{
    enum { SET_UP, PLAYING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case SET_UP:
        callers_work = system_frame_work(NULL);
        set_up();
        step->at = PLAYING;
        // fall through
    case PLAYING:
        if (play() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    if (stops_sound) {
        CutsceneStopSound();
    }
    picture_reset();
    system_frame_work(callers_work);
    return flow_done();
}

/*
 * @routine F0:50A8 CutsceneTitleLoop
 * WHAT IT DOES: Plays the title scene's steps. The A button leaves it at once.
 */
static Flow CutsceneTitleLoop(void)
{
    static const SceneStep steps[] = {
        CutsceneTitleClouds, CutsceneTitleMusic, CutsceneTitleWavesOn, CutsceneTitleLogo, CutsceneTitleRest,
#if JP
        CutsceneTitleTextJp,
#else
        CutsceneTitleTexts,
#endif
        CutsceneTitleFadeLogo, CutsceneTitleTextsOff, CutsceneTitleWavesOff, CutsceneTitleScrollOn,
        CutsceneTitleLastWait, CutsceneTitleEnd
    };

    return play_steps(steps, true);
}

#if !JP
/*
 * @routine F0:504E CutsceneScreenOff
 * WHAT IT DOES: Turns the screen black.
 */
static void CutsceneScreenOff(void)
{
    picture.off = true;
}

/*
 * @routine F0:50F7 CutsceneNoticeLoop
 * WHAT IT DOES: Shows the page the US version has before its title, which no button can leave, and puts step, scroll
 * and tasks back to their start for the title.
 */
static Flow CutsceneNoticeLoop(void)
{
    static const SceneStep steps[] = { CutsceneNoticeStart, CutsceneNoticeWait };

    if (play_steps(steps, false) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    cutscene_step = 0;
    picture.layer[LAYER_1].scroll_x = 0;
    picture.layer[LAYER_1].scroll_y = 0;
    CutsceneTasksClear();
    CutsceneScreenOff();
    return FLOW_DONE;
}

/* The page before the title, then the title. */
static Flow notice_and_title(void)
{
    enum { NOTICE, TITLE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case NOTICE:
        if (CutsceneNoticeLoop() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = TITLE;
        // fall through
    case TITLE:
        if (CutsceneTitleLoop() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
#endif

/*
 * @routine F0:5000 CutsceneEntryFirst
 * @routine F0:500C CutsceneTitleRun
 * WHAT IT DOES: The whole title scene, from the empty screen to the sound's stop.
 */
Flow CutsceneTitleRun(void)
{
    Flow flow = run_scene(CutsceneTitleSetUp, VER(notice_and_title, CutsceneTitleLoop), true);

    cutscene_title_shows = flow == FLOW_WAITS;
    return flow;
}

/*
 * @routine F0:5872 CutsceneMarchLoop
 * WHAT IT DOES: Plays the march's steps after one frame of darkness. The A button leaves it at once.
 * HOW: The dark frame counts: the snow and the ground go by the number of steps. A step lasts two frames of the screen.
 * The original has so many flakes to move that none of its steps is done in one, and song and credits are made for that
 * pace.
 */
static Flow CutsceneMarchLoop(void)
{
    static const SceneStep steps[] = { CutsceneMarchStart, CutsceneMarchCredits, CutsceneMarchWait, CutsceneMarchEnd };
    enum { DARK_FRAME, FIRST_STEP, STEPS, SHOWN_AGAIN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DARK_FRAME:
        step->at = FIRST_STEP;
        return flow_wait();
    case FIRST_STEP:
        CutsceneFrameTurn();
        step->at = STEPS;
        // fall through
    case STEPS:
        if (play_steps(steps, true) == FLOW_WAITS) {
            step->at = SHOWN_AGAIN;
            return FLOW_WAITS;
        }
        break;
    case SHOWN_AGAIN:
        step->at = STEPS;
        return flow_wait();
    }
    return flow_done();
}

/*
 * @routine F0:5003 CutsceneEntrySecond
 * @routine F0:57F3 CutsceneMarchRun
 * WHAT IT DOES: The whole march with the credits, from the empty screen to the sound's stop.
 */
Flow CutsceneMarchRun(void)
{
    return run_scene(CutsceneMarchSetUp, CutsceneMarchLoop, true);
}

/*
 * @routine F0:6A10 CutsceneShrinkLoop
 * WHAT IT DOES: Plays the steps of the scene with the shrinking picture. No button leaves it.
 */
static Flow CutsceneShrinkLoop(void)
{
    static const SceneStep steps[] = {
        CutsceneShrinkStart, CutsceneShrinkGlow, CutsceneShrinkFaster, CutsceneShrinkFastest, CutsceneShrinkLastWait,
        CutsceneShrinkEnd
    };

    return play_steps(steps, false);
}

/*
 * @routine F0:5006 CutsceneEntryThird
 * @routine F0:69C4 CutsceneShrinkRun
 * WHAT IT DOES: The whole scene with the shrinking picture. The sound goes on as it was.
 */
Flow CutsceneShrinkRun(void)
{
    return run_scene(CutsceneShrinkSetUp, CutsceneShrinkLoop, false);
}

/*
 * @routine F0:6D47 CutsceneSplitLoop
 * WHAT IT DOES: Plays the steps of the scene with the body that breaks in two. No button leaves it.
 */
static Flow CutsceneSplitLoop(void)
{
    static const SceneStep steps[] = {
        CutsceneSplitOpen, CutsceneSplitBurstsBegin, CutsceneSplitDarken, CutsceneSplitLastBursts, CutsceneSplitEnd
    };

    return play_steps(steps, false);
}

/*
 * @routine F0:5009 CutsceneEntryFourth
 * @routine F0:6CF2 CutsceneSplitScene
 * WHAT IT DOES: The whole scene in which a large body breaks slowly in two while flashes burst out of it. The sound
 * goes on as it was.
 */
Flow CutsceneSplitScene(void)
{
    return run_scene(CutsceneSplitLoad, CutsceneSplitLoop, false);
}
