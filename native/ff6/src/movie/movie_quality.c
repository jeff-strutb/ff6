/*
 * movie_quality.c: whether the movies play, and whether they are drawn anew. The net asks much of a GPU, so before the
 * first movie shows it is tried whether this device keeps up with it. That is done at each start of the game, until
 * something is chosen in the pause screen: only a choice is kept, in a file of its own beside the settings.
 *
 * A GPU's driver can end the whole program there, and would again at every start, before the pause screen can be
 * reached. So a mark lies beside the saves from before the net is made until the window has shown what it drew. One that
 * a start finds is from a run that ended in between: the movies are then as on the disc, and the net rests until it is
 * chosen in the pause screen.
 */
#include "movie/movie.h"
#include "nshvc/nshvc.h"

/* The frames of the opening that are tried. The first only warms up. The net sees two frames on either side. */
enum { FIRST = 260, LAST = FIRST + 6, SEEN_BEYOND = 2 };
/* The time read for. The reader keeps ten frames around it: from FIRST - 1 to what the last one sees. */
enum { READ_FOR = FIRST + 2 };
/* Of the 67 ms that a frame shows. The rest is for the game and whatever else goes on. */
static const double most_ms = 50.0;
static const char preference[] = "cinematic.sav", mark[] = "cinematic_try.sav";

static MovieQuality quality = MOVIE_ORIGINAL;
static bool is_found;                   /* chosen, or tried */
/* The mark goes with so many pictures. The renderer makes what it needs for the first only once that is handed over, and
   has a few in work. A movie that is skipped at once still shows more while it fades. */
enum { PICTURES_MARKED = 8 };
static unsigned marked_for;             /* pictures still to show; 0: this run has no mark */

MovieQuality movie_quality(void)
{
    return quality;
}

bool movie_quality_offered(void)
{
    static bool is_looked_for, any;

    if (!is_looked_for) {
        is_looked_for = true;
        any = movie_is_there(MOVIE_OPENING) || movie_is_there(MOVIE_ENDING);
    }
    return any;
}

/* The mark is there before this returns: a read waits until all that was written before it is. */
static void mark_set(void)
{
    u8 set = 1;

    marked_for = PICTURES_MARKED;
    nshvc_save_write(mark, &set, sizeof set);
    nshvc_save_read(mark, &set, sizeof set);
}

static void mark_clear(void)
{
    if (marked_for != 0) {
        marked_for = 0;
        nshvc_save_delete(mark);
    }
}

void movie_quality_shown(void)
{
    if (marked_for == 1) {
        mark_clear();
    } else if (marked_for != 0) {
        marked_for--;
    }
}

void movie_quality_start(void)
{
    u8 saved;

    if (nshvc_save_read(preference, &saved, sizeof saved) == sizeof saved && saved < MOVIE_QUALITIES) {
        quality = (MovieQuality)saved;
        is_found = quality != MOVIE_RESTORED;
    }
    if (!is_found && nshvc_save_read(mark, &saved, sizeof saved) >= 0) {
        quality = MOVIE_ORIGINAL;
        is_found = true;
    }
}

/* Two frames may take longer: something else at work in that moment must not decide it. */
static bool keeps_up(void)
{
    unsigned late = 0;

    for (u32 number = FIRST; number <= LAST; number++) {
        double start = nshvc_seconds();

        if (movie_window_frame(MOVIE_OPENING, number) == NULL) {
            return false;
        }
        movie_net_begin(MOVIE_OPENING, number);
        if (movie_net_end() == NULL) {
            return false;
        }
        late += number > FIRST && (nshvc_seconds() - start) * 1000.0 > most_ms;
        if (late > 2) {                 /* a slow device is not kept waiting for the rest */
            return false;
        }
    }
    return true;
}

static bool sample_is_whole(void)
{
    movie_stream_to(MOVIE_OPENING, READ_FOR * UPDATES_A_FRAME);
    for (u32 number = FIRST; number <= LAST + SEEN_BEYOND; number++) {
        u32 size;

        if (movie_stream_frame(number, &size) == NULL) {
            return false;
        }
    }
    return true;
}

void movie_quality_find(void)
{
    if (is_found) {
        return;
    }
    is_found = true;
    if (quality == MOVIE_RESTORED) {    /* the player's choice holds, however long a frame takes */
        mark_set();
        if (!movie_net_open()) {
            quality = MOVIE_ORIGINAL;
            mark_clear();
        }
        return;
    }
    /* Without a window nobody looks, and a file that is not whole says nothing about the device. */
    if (nshvc_display_info().width <= 0 || !movie_is_there(MOVIE_OPENING)) {
        return;
    }
    if (sample_is_whole()) {
        mark_set();
        if (movie_net_open()) {
            if (keeps_up()) {
                quality = MOVIE_RESTORED;
            } else {
                movie_net_close();
            }
        }
        if (quality != MOVIE_RESTORED) {
            mark_clear();
        }
    }
    movie_stream_close();
}

void movie_quality_next(void)
{
    u8 saved;

    movie_quality_find();
    if (quality == MOVIE_ORIGINAL) {
        mark_set();
    }
    if (quality == MOVIE_ORIGINAL && movie_net_open()) {
        quality = MOVIE_RESTORED;
    } else if (quality == MOVIE_OFF) {
        quality = MOVIE_ORIGINAL;
    } else {                            /* a GPU that has not the net has no picture restored */
        movie_net_close();
        quality = MOVIE_OFF;
    }
    if (quality != MOVIE_RESTORED || !movie_shows()) {      /* else it is about to be shown */
        mark_clear();
    }
    saved = (u8)quality;
    nshvc_save_write(preference, &saved, sizeof saved);
}
