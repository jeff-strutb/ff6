/*
 * movie.h: the two movies of the PlayStation version, before the title and
 * after the end. The game reads them as they are on that version's disc, sector
 * by sector, and this area has the decoder for them:
 *
 *   movie.c           which movie shows and how far it is: the game's state
 *   movie_stream.c    the file read on, and its frames and sound told apart
 *   movie_frame.c     a frame unpacked
 *   movie_smooth.c    what the packing left in it taken out
 *   movie_motion.c    where each cell of a picture lies in the frames round it,
 *                     and those laid over it
 *   movie_net.c       it drawn anew at four times its size, by a net
 *   movie_gpu.m       the net on Apple's GPUs; compute/ has the others
 *   movie_quality.c   whether they play, and whether the net draws them
 *   movie_grain.c     the grain of film that lies over it
 *   movie_sound.c     the sound unpacked, and played on the audio thread
 *   movie_draw.c      the frame that is due, in the window
 *
 * All but the first keep nothing that is state (system/state.h): they follow
 * what the first says, wherever that goes. So a movie stops with the pause
 * screen, and goes on from a quick save.
 *
 * A frame shows for four updates and lies in ten sectors, two of which may be
 * sound. The disc turns while the picture shows, so the time a sector was read
 * at is when its sound begins to be heard and its frame can be seen.
 */
#ifndef FF6_MOVIE_H
#define FF6_MOVIE_H

#include "system/flow.h"
#include "system/types.h"

typedef enum Movie { MOVIE_NONE, MOVIE_OPENING, MOVIE_ENDING, MOVIES } Movie;

enum { MOVIE_WIDTH = 320, MOVIE_HEIGHT = 240 };
/* Of a frame's rows so many have the picture, from this one on (movie_picture_top); the others are black. */
enum { PICTURE_TOP = 40, PICTURE_HEIGHT = 160 };

/* Shows a whole movie on a screen of its own, with nothing else heard, and gives the caller's frame work back. One that
   can be skipped fades out at the A button. Without its file, or with the movies off, it is over at once. */
Flow movie_play(Movie movie, bool can_be_skipped);
void movie_off(void);                   /* the game starts again */
bool movie_shows(void);

/* ---- for the loop (system/main.c) ---- */

void movie_follow(void);                /* at the end of each real update: the sound goes on */
void movie_draw(void);                  /* in place of the picture, while a movie shows */
void movie_mix(float *lr, u32 frames);  /* on the audio thread: its sound, added into the engine's stream */

/* ---- inside the area ---- */

enum { UPDATES_A_FRAME = 4, SECTORS_A_FRAME = 10, FADE_UPDATES = 30 };

typedef struct MovieShown {
    u8 movie;                           /* a Movie */
    u8 faded;                           /* updates since it was skipped, up to FADE_UPDATES; 0: it was not */
    u32 at;                             /* updates since it began */
} MovieShown;
extern MovieShown movie_shown;

u32 movie_frame_due(void);              /* the number of the frame that shows, from 1; 0: none yet */

bool movie_is_there(Movie movie);
void movie_stream_to(Movie movie, u32 at);      /* reads on, or anew, until all that is needed at that time is there */
const u8 *movie_stream_frame(u32 number, u32 *size);    /* a frame's packed data; NULL: the file has it not */
void movie_stream_close(void);
u32 movie_picture_top(Movie movie, u32 number);         /* the frame's first row with the picture */

/* Unpacks a frame into MOVIE_WIDTH by MOVIE_HEIGHT texels. What is missing of a frame stays as it was. */
void movie_frame_unpack(const u8 *data, u32 size, u32 *texels);
/* How coarse the steps are that a frame's waves were rounded to: this many times a wave's own number, by its place in
   the block, in eighths. */
u32 movie_frame_coarse(const u8 *data, u32 size);
extern const u8 movie_coarseness[64];

/* A picture's brightness, 0 to 255, and its colour, which is there for two by two dots: how far from grey. */
enum { COLOUR_WIDTH = MOVIE_WIDTH / 2, COLOUR_HEIGHT = PICTURE_HEIGHT / 2 };
typedef struct MovieParts {
    float rough[PICTURE_HEIGHT][MOVIE_WIDTH];       /* the brightness as it was unpacked */
    float bright[PICTURE_HEIGHT][MOVIE_WIDTH];
    float red[COLOUR_HEIGHT][COLOUR_WIDTH], blue[COLOUR_HEIGHT][COLOUR_WIDTH];
} MovieParts;

/* Takes the picture's rows apart, and what the packing's rounding left in them out. */
void movie_smooth(const u32 *texels, u32 coarse, MovieParts *parts);
/* Rows between: where a row of a plane lies that is made so many times as large. It is `first`, and of the way to
   `second` the part that comes back. Beyond the outermost rows there are no others: it is those there. */
float movie_between(unsigned row, unsigned times, unsigned height, unsigned *first, unsigned *second);
/* Such a row, `width` times `times` values, evenly between those of the two. */
void movie_enlarge_row(const float *first, const float *second, float part, unsigned width, unsigned times, float *to);
/* A row of texels from its brightness and its colour. */
void movie_join_row(const float *bright, const float *red, const float *blue, unsigned width, u32 *texels);
/* The picture as it is, without the net. */
void movie_join(const MovieParts *parts, u32 *texels);

/* What the pause screen lets one choose: the picture as the disc has it, no movies at all, or the picture drawn anew by
   the net, on the GPU. These are the numbers in the file. */
typedef enum MovieQuality { MOVIE_ORIGINAL, MOVIE_OFF, MOVIE_RESTORED, MOVIE_QUALITIES } MovieQuality;
bool movie_quality_offered(void);       /* there are movies to choose for */
void movie_quality_start(void);         /* at the start of the program: what was chosen */
void movie_quality_find(void);          /* before the first picture: where nothing was, what this device can do */
void movie_quality_shown(void);         /* with each restored picture that is given to the window */
MovieQuality movie_quality(void);
void movie_quality_next(void);

/* What the net is given of a dot: its brightness as unpacked and as smoothed, and its colour, in parts of white. */
enum { MOVIE_DOT_PARTS = 4, MOVIE_CELL = 4, MOVIE_NOWHERE = 32767, MOVIE_DESKS = 4 };
typedef struct MovieDot { float part[MOVIE_DOT_PARTS]; } MovieDot;
typedef struct MovieWay { s16 x, y; } MovieWay;         /* in quarters of a dot */
/* For each cell of MOVIE_CELL by MOVIE_CELL dots of a picture's brightness where in the other picture it lies from here,
   or MOVIE_NOWHERE. Searches that go on at the same time need a desk each, below MOVIE_DESKS. And the other picture laid
   over this one by that, this one's own dots where it is nowhere; a dot's parts go to every `stride`th float. */
void movie_motion(unsigned desk, const float *now, const float *other, int width, int height, MovieWay *ways);
void movie_lay_over(const MovieDot *now, const MovieDot *other, const MovieWay *ways, int width, int height, float *to,
                    unsigned stride);

/* A picture at four times its size. The engine's other threads and the GPU make it, while the game goes on; the end waits
   for them. */
enum { NET_TIMES = 4, MOVIE_NET_WIDTH = NET_TIMES * MOVIE_WIDTH, MOVIE_NET_HEIGHT = NET_TIMES * PICTURE_HEIGHT };
bool movie_net_open(void);              /* false: this GPU cannot */
void movie_net_close(void);
const MovieParts *movie_window_frame(Movie movie, u32 number);  /* a frame of the open movie, or NULL */
void movie_net_begin(Movie movie, u32 number);
const u32 *movie_net_end(void);         /* NULL: it failed */

/* The grain of a square of film, which can be laid side by side: the three layers of its colours. */
enum { GRAIN_TILE = 512 };
void movie_grain(u32 *texels);

void movie_sound_begin(void);                   /* another movie, or another place: nothing is there of the sound */
void movie_sound_add(u32 number, const u8 *groups);     /* a sector of sound, the movie's so many */
void movie_sound_at(u32 update, bool fades);    /* what is heard from now on, and whether it fades out */
void movie_sound_off(void);

#endif
