/*
 * movie.h: the two movies of the PlayStation version, before the title and
 * after the end. The game reads them as they are on that version's disc, sector
 * by sector, and this area has the decoder for them:
 *
 *   movie.c           which movie shows and how far it is: the game's state
 *   movie_stream.c    the file read on, and its frames and sound told apart
 *   movie_frame.c     a frame unpacked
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

/* Shows a whole movie on a screen of its own, with nothing else heard, and gives the caller's frame work back. One that
   can be skipped fades out at the A button. Without its file it is over at once. */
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

/* Unpacks a frame into MOVIE_WIDTH by MOVIE_HEIGHT texels. What is missing of a frame stays as it was. */
void movie_frame_unpack(const u8 *data, u32 size, u32 *texels);

void movie_sound_begin(void);                   /* another movie, or another place: nothing is there of the sound */
void movie_sound_add(u32 number, const u8 *groups);     /* a sector of sound, the movie's so many */
void movie_sound_at(u32 update, bool fades);    /* what is heard from now on, and whether it fades out */
void movie_sound_off(void);

#endif
