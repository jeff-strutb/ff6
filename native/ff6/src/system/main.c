/* main.c: the game's entry on the engine, and the frame (system.h). */
#include "data/data.h"
#include "field/field.h"
#include "input/controls.h"
#include "input/pads.h"
#include "nshvc/nshvc.h"
#include "pause/pause.h"
#include "sound/sound.h"
#include "system/flow.h"
#include "system/settings.h"
#include "system/system.h"
#include "video/picture.h"
#include "video/view.h"

static FrameWork frame_work;
static bool restart;

FrameWork system_frame_work(FrameWork work)
{
    FrameWork before = frame_work;

    frame_work = work;
    return before;
}

void system_restart(void)
{
    restart = true;
}

static void init(void)
{
    settings_start();
    data_load();
    picture_reset();
}

static void update(const nshvc_input *input)
{
    controls_read(input);
    settings_update();
    if (pause_update(input)) {
        return;
    }
    pads_read();
    view_follow_window();
    if (restart) {
        restart = false;
        frame_work = NULL;
        flow_restart();
        picture_reset();
    }
    if (frame_work != NULL) {
        frame_work();
    }
    flow_run(FieldPowerOn);
}

static void draw(float between)
{
    (void)between;
    picture_draw();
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
        .music = { .hz = SOUND_TICK_HZ, .tick = sound_tick, .queue_bytes = SOUND_QUEUE_BYTES,
                   .mix = sound_mix }
    };

    return nshvc_run(&game, argc, argv);
}
