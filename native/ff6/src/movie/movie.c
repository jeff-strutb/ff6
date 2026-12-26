/* movie.c: which movie shows, how far it is, and what ends it. */
#include "input/pads.h"
#include "movie/movie.h"
#include "sound/sound.h"
#include "system/state.h"
#include "system/system.h"
#include "video/picture.h"

/* How many frames of each the PlayStation version's program shows. */
static const u16 frames_of[MOVIES] = { [MOVIE_OPENING] = 2946, [MOVIE_ENDING] = 3179 };

MovieShown movie_shown;

/* Whose work of each frame rests while a movie shows. */
static const FrameWork *callers_work;
STATE_LINK(callers_work);

bool movie_shows(void)
{
    return movie_shown.movie != MOVIE_NONE;
}

void movie_off(void)
{
    movie_shown = (MovieShown){ .movie = MOVIE_NONE };
}

u32 movie_frame_due(void)
{
    u32 due = movie_shown.at / UPDATES_A_FRAME, last = frames_of[movie_shown.movie];

    return due < last ? due : last;
}

/*
 * WHAT IT DOES: A movie from its first frame to the end of its last. When it is skipped it goes on while the picture
 * and the sound fade out. A button that is held from before does not skip it.
 */
Flow movie_play(Movie movie, bool can_be_skipped)
{
    enum { START, SHOWING };
    struct { Buttons held; } *k;        /* the buttons of the frame before */
    FlowStep *step = FLOW_ENTER(k);
    Buttons held = pad_held(0), pressed = held & (Buttons)~k->held;

    k->held = held;
    if (step->at == START) {
        if (!movie_is_there(movie)) {
            return flow_done();
        }
        callers_work = system_frame_work(NULL);
        SoundRequest(SOUND_STOP_ALL, 0, 0, 0);
        picture_reset();
        movie_shown = (MovieShown){ .movie = (u8)movie };
        step->at = SHOWING;
        return flow_wait();
    }
    movie_shown.at++;
    if (movie_shown.faded != 0 || (can_be_skipped && (pressed & BUTTON_A) != 0)) {
        movie_shown.faded++;
    }
    if (movie_shown.at < (frames_of[movie] + 1u) * UPDATES_A_FRAME && movie_shown.faded <= FADE_UPDATES) {
        return flow_wait();
    }
    movie_off();
    system_frame_work(callers_work);
    return flow_done();
}
