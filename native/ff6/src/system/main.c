/* main.c: the game's entry on the engine, and the frame (system.h). */
#include "data/data.h"
#include "field/field.h"
#include "input/controls.h"
#include "input/pads.h"
#include "input/touch.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "sound/sound.h"
#include "sound/sound_state.h"
#include "system/flow.h"
#include "system/quick_save.h"
#include "system/settings.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"
#include "video/view.h"

static const FrameWork *frame_work;
STATE_LINK(frame_work);
static bool restart;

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
    state_start();
    settings_start();
    data_load();
    sound_state_start();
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
        picture_reset();
    }
    quick_place = QUICK_NOWHERE;
    if (frame_work != NULL) {
        frame_work->run();
    }
    flow_run(FieldPowerOn);
    picture_send();
}

static void update(const nshvc_input *input)
{
    controls_read(input);
    settings_update();
    if (!pause_update(input)) {
        pads_read();
        view_follow_window();
        run_frame();
        nshvc_ahead_set(STATE_RUNS_AHEAD && frame_work != NULL ? frame_work->frames_late : 0);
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
    picture_draw();
    touch_draw(touch_shows() && !pause_is_up());
    pause_draw();
}

int main(int argc, char **argv)
{
    static const nshvc_game game = {
        .title = VER("Final Fantasy III", "Final Fantasy VI"),
        .id = VER("ff6-us", "ff6-jp"),
        .update_hz = 60,
        .init = init,
        .update = update,
        .draw = draw,
        .run_ahead = STATE_RUNS_AHEAD ? FRAMES_LATE_MOST : 0,
        .ahead = run_ahead,
        .music = { .hz = SOUND_TICK_HZ, .tick = sound_tick, .queue_bytes = SOUND_QUEUE_BYTES,
                   .mix = sound_mix }
    };

    return nshvc_run(&game, argc, argv);
}
