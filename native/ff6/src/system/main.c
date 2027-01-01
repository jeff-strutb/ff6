/* main.c: the game's entry on the engine, and the frame (system.h). */
#include "field/field.h"
#include "input/controls.h"
#include "input/pads.h"
#include "input/touch.h"
#include "movie/movie.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "sound/recording.h"
#include "sound/sound.h"
#include "sound/sound_state.h"
#include "system/flow.h"
#include "system/language.h"
#include "system/quick_save.h"
#include "system/settings.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "video/view.h"
#ifdef FF6_SETUP
#include "setup.h"
#endif

static const FrameWork *frame_work;
STATE_LINK(frame_work);
static bool restart;
static bool turned;                     /* the window has another shape than as the pause screen came up */

const FrameWork *system_frame_work(const FrameWork *work)
{
    const FrameWork *before = frame_work;

    frame_work = work;
    return before;
}

const FrameWork *system_frame_work_now(void)
{
    return frame_work;
}

void system_restart(void)
{
    restart = true;
}

static void init(void)
{
    enum { SHADE_STEPS = 4 };           /* two lines of one shade are no further apart; the original's edges are */

    nshvc_shades_smooth(SHADE_STEPS);   /* the windows' shades and all others that go down the lines */
    state_start();
    settings_start();
    movie_quality_start();
    language_start();
    sound_state_start();
    recording_start();
    quick_save_start();
    picture_reset();
}

/* One frame of the game. */
static void run_frame(void)
{
    if (restart) {
        restart = false;
        frame_work = NULL;
        flow_restart();
        movie_off();
        picture_reset();
    }
    quick_place = QUICK_NOWHERE;
    if (frame_work != NULL) {
        frame_work->run();
    }
    flow_run(FieldPowerOn);
    picture_send();
}

/* How far ahead of the game its picture is, at the least so many frames. */
static void run_ahead_by(u32 least)
{
    u32 late = 0;

    if (frame_work != NULL) {
        late = frame_work->late_now != NULL ? frame_work->late_now() : frame_work->frames_late;
    }
    nshvc_ahead_set(!STATE_RUNS_AHEAD ? 0 : late > least ? late : least);
}

/* The window's shape is looked at first: fingers are read by it. Under the pause screen the picture takes another shape
   too. The game stands still there, so it is the steps ahead that draw it anew, of which there is then at least one. */
static void update(const nshvc_input *input)
{
    bool other_view = view_follow_window();

    controls_read(input);
    settings_update();
    recording_update();
    if (!pause_update(input)) {
        turned = false;
        pads_read();
        language_update();
        run_frame();
        language_update_ends();
        movie_follow();
        run_ahead_by(0);
    } else if (other_view || turned) {
        turned = true;
        run_ahead_by(1);
    }
    state_update_ends();
}

/* An update run ahead for the picture (system.h). Under the pause screen it is the same one each time: what is held
   there is not for the game. */
static void run_ahead(const nshvc_input *input)
{
    if (!pause_is_up()) {
        controls_read(input);
        pads_read();
    }
    run_frame();
}

static void draw(float between)
{
    (void)between;
    if (movie_shows()) {
        movie_draw();
    } else {
        picture_draw();
    }
    touch_draw(touch_shows() && !pause_is_up());
    pause_draw();
}

/* On the audio thread. */
static void mix(float *lr, u32 frames)
{
    sound_mix(lr, frames);
    movie_mix(lr, frames);
}

int main(int argc, char **argv)
{
    static const nshvc_game game = {
        .title = "Final Fantasy VI",
        .id = "ff6-us",                 /* where the saved games are, as before the Japanese text came in */
        .update_hz = 60,
        .init = init,
        .update = update,
        .draw = draw,
        .run_ahead = STATE_RUNS_AHEAD ? FRAMES_LATE_MOST : 0,
        .ahead = run_ahead,
        .music = { .hz = SOUND_TICK_HZ, .tick = sound_tick, .queue_bytes = SOUND_QUEUE_BYTES,
                   .mix = mix, .mix_fine = recording_mix }
    };
#ifdef FF6_SETUP
    int status;

    if (!setup_start(argc, argv, &status)) {
        return status;
    }
#endif

    return nshvc_run(&game, argc, argv);
}
