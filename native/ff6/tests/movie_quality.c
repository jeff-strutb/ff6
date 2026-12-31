/* movie_quality.c is included, so that each case begins as the program does. Slow and missing devices are made up. */
#include <assert.h>
#include <stdio.h>
#include "movie/movie_quality.c"

static int saved = -1, marked = -1, slow_from = 1000, frames, hiccup, opened;
static bool available = true, present = true, is_open, shows;
static int window = 1280;
static double now;

static int *file_of(const char *name) { return name == mark ? &marked : &saved; }

int nshvc_save_read(const char *name, void *data, u32 size)
{
    (void)size;
    if (*file_of(name) < 0) return -1;
    *(u8 *)data = (u8)*file_of(name);
    return 1;
}

int nshvc_save_write(const char *name, const void *data, u32 size)
{
    (void)size;
    *file_of(name) = *(const u8 *)data;
    return 1;
}
void nshvc_save_delete(const char *name) { *file_of(name) = -1; }

bool movie_shows(void) { return shows; }

bool movie_is_there(Movie movie) { return present && movie != MOVIE_NONE; }
nshvc_display nshvc_display_info(void) { return (nshvc_display){ .width = window }; }
/* As movie_stream.c: ten sectors a frame, of which it keeps those from 40 before the time asked for to 60 after. */
static u32 read_for;
void movie_stream_to(Movie movie, u32 at) { (void)movie; read_for = at * 150 / 60; }
void movie_stream_close(void) {}
const u8 *movie_stream_frame(u32 n, u32 *size)
{
    static u8 sample[8];

    if ((n - 1) * 10 + 40 < read_for || n * 10 > read_for + 60) return NULL;
    *size = sizeof sample;
    return sample;
}
const MovieParts *movie_window_frame(Movie movie, u32 n)
{
    static MovieParts parts;

    (void)movie;
    (void)n;
    return &parts;
}
double nshvc_seconds(void) { return now; }

bool movie_net_open(void)
{
    assert(marked >= 0);                /* a driver may end the program from here on */
    opened++;
    is_open = available;
    return is_open;
}
void movie_net_close(void) { is_open = false; }
void movie_net_begin(Movie movie, u32 n)
{
    (void)movie;
    assert(is_open && marked >= 0);
    frames++;
    now += n == 260 || (int)n == hiccup || (int)n >= slow_from ? 0.060 : 0.020;
}
const u32 *movie_net_end(void)
{
    static u32 pixel;
    return &pixel;
}

/* The movie goes on until the mark may go. */
static void shown(void)
{
    for (unsigned n = 1; n < PICTURES_MARKED; n++) {
        movie_quality_shown();
        assert(marked >= 0);
    }
    movie_quality_shown();
    assert(marked == -1);
}

/* The program starts, and the first movie shows. */
static MovieQuality begins(void)
{
    quality = MOVIE_ORIGINAL;
    is_found = is_open = false;
    marked_for = 0;
    frames = opened = 0;
    movie_quality_start();
    if (movie_quality() != MOVIE_OFF) {
        movie_quality_find();
    }
    return movie_quality();
}

int main(void)
{
    /* Without the movies, or a window, nothing is tried. */
    present = false;
    assert(begins() == MOVIE_ORIGINAL && frames == 0);
    present = true;
    window = 0;
    assert(begins() == MOVIE_ORIGINAL && frames == 0);
    window = 1280;
    /* A device that keeps up has them restored. That is not the player's choice: it is not kept, and tried each time. */
    assert(begins() == MOVIE_RESTORED && frames == 7 && is_open && saved == -1);
    shown();
    frames = 0;
    movie_quality_find();
    assert(frames == 0);
    assert(begins() == MOVIE_RESTORED && frames == 7 && saved == -1);
    shown();
    /* A slow frame does not cost it. */
    hiccup = 262;
    assert(begins() == MOVIE_RESTORED);
    shown();
    hiccup = 0;
    /* A slow device, which is not kept waiting, and one that cannot at all. */
    slow_from = 0;
    assert(begins() == MOVIE_ORIGINAL && frames == 4 && !is_open && saved == -1 && marked == -1);
    slow_from = 1000;
    available = false;
    assert(begins() == MOVIE_ORIGINAL && frames == 0 && saved == -1 && marked == -1);
    available = true;
    /* What was chosen holds, without a trial, on a slow device too. */
    slow_from = 0;
    saved = MOVIE_RESTORED;
    assert(begins() == MOVIE_RESTORED && frames == 0 && is_open && marked >= 0);
    shown();
    slow_from = 1000;
    saved = MOVIE_ORIGINAL;
    assert(begins() == MOVIE_ORIGINAL && frames == 0 && opened == 0);
    saved = MOVIE_OFF;
    assert(begins() == MOVIE_OFF && frames == 0 && opened == 0);
    /* Off, Original, Restored, and round again; each is kept. */
    for (unsigned i = 0; i < 3; i++) {
        static const MovieQuality next[] = { MOVIE_ORIGINAL, MOVIE_RESTORED, MOVIE_OFF };

        movie_quality_next();
        assert(movie_quality() == next[i] && saved == (int)next[i] && is_open == (next[i] == MOVIE_RESTORED));
    }
    /* A GPU that has gone: the disc's picture, what was chosen is kept, and Restored is passed over. */
    available = false;
    saved = MOVIE_RESTORED;
    assert(begins() == MOVIE_ORIGINAL && saved == MOVIE_RESTORED);
    movie_quality_next();
    assert(movie_quality() == MOVIE_OFF);
    movie_quality_next();
    assert(movie_quality() == MOVIE_ORIGINAL);
    /* The file of an earlier build, with the width of one of its nets. */
    available = true;
    saved = 160;
    assert(begins() == MOVIE_RESTORED && frames == 7);
    /* The driver ended the program: nothing is tried again, whatever was chosen, until Restored is chosen anew. */
    for (saved = -1; saved < MOVIE_QUALITIES; saved++) {
        marked = 1;
        assert(begins() == (saved == MOVIE_OFF ? MOVIE_OFF : MOVIE_ORIGINAL) && opened == 0 && marked == 1);
    }
    saved = -1;
    assert(begins() == MOVIE_ORIGINAL);
    movie_quality_next();
    assert(movie_quality() == MOVIE_RESTORED && marked == -1);
    assert(begins() == MOVIE_RESTORED && opened == 1);
    shown();
    /* While a movie shows, the mark stays until enough was shown. */
    shows = true;
    saved = MOVIE_ORIGINAL;
    assert(begins() == MOVIE_ORIGINAL);
    movie_quality_next();
    assert(movie_quality() == MOVIE_RESTORED && marked == 1);
    shown();
    puts("movie quality: good");
    return 0;
}
