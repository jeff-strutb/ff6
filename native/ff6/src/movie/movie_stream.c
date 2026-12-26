/*
 * movie_stream.c: a movie's file read on, sector by sector, and what is in it told apart.
 *
 * A sector is 2352 bytes. Behind its mark and its place on the disc it says what it is: sound, or a part of a frame,
 * with the frame's number and size, and which part. The file can only be read forward. It is read a little ahead of
 * the time that shows, so that the sound never waits; for a time further back it is opened again.
 */
#include <stdlib.h>
#include <string.h>

#include "movie/movie.h"
#include "nshvc/nshvc.h"

enum { SECTOR_BYTES = 2352, SECTORS_A_SECOND = 150, UPDATES_A_SECOND = 60, SECTORS_AHEAD = 60 };
enum { KIND_AT = 18, KIND_IS_SOUND = 4, DATA_AT = 24, PART_HEAD = 32, PART_BYTES = 2016 };
enum { FRAME_MARK_1 = 0x0160, FRAME_MARK_2 = 0x8001 };
enum { SECTORS_A_SOUND = 8 };           /* the last of every eight has sound */
enum { FRAMES_KEPT = 16, FRAME_PARTS = SECTORS_A_FRAME };
/* Of what lies further back than this from the time that shows, nothing is needed. */
enum { SECTORS_BACK = 40 };

typedef struct PackedFrame { u32 number, size; u8 data[FRAME_PARTS * PART_BYTES]; } PackedFrame;

static nshvc_asset file;
static Movie open_movie;
static u32 sectors_read;
static bool at_end;
static PackedFrame *kept;               /* the last so many frames, each at its number's place */

static const char *name_of(Movie movie)
{
    return movie == MOVIE_OPENING ? "opening.str" : "ending.str";
}

bool movie_is_there(Movie movie)
{
    nshvc_asset asset = nshvc_asset_open(name_of(movie));

    if (asset.id == 0) {
        return false;
    }
    nshvc_asset_close(asset);
    return true;
}

static void open_anew(Movie movie)
{
    if (open_movie != MOVIE_NONE) {
        nshvc_asset_close(file);
    }
    if (kept == NULL) {
        kept = malloc(FRAMES_KEPT * sizeof *kept);
        if (kept == NULL) {
            abort();
        }
    }
    for (unsigned n = 0; n < FRAMES_KEPT; n++) {
        kept[n].number = 0;
    }
    file = nshvc_asset_open(name_of(movie));
    open_movie = movie;
    sectors_read = 0;
    at_end = false;
    movie_sound_begin();
}

static u32 number_16(const u8 *at)
{
    return at[0] | (u32)at[1] << 8;
}

static u32 number_32(const u8 *at)
{
    return number_16(at) | number_16(at + 2) << 16;
}

/* A part of a frame begins with two marks, its number among the frame's parts, how many those are, and the frame's
   number and size. */
static void keep_part(const u8 *head)
{
    u32 part = number_16(head + 4), number = number_32(head + 8), size = number_32(head + 12);
    PackedFrame *frame = &kept[number % FRAMES_KEPT];

    if (number_16(head) != FRAME_MARK_1 || number_16(head + 2) != FRAME_MARK_2 || number == 0 || part >= FRAME_PARTS
        || size > sizeof frame->data) {
        return;
    }
    frame->number = number;
    frame->size = size;
    memcpy(frame->data + part * PART_BYTES, head + PART_HEAD, PART_BYTES);
}

static void read_sector(bool is_needed)
{
    u8 sector[SECTOR_BYTES];

    if (nshvc_asset_read(file, sector, SECTOR_BYTES) != SECTOR_BYTES) {
        at_end = true;
        return;
    }
    if (is_needed) {
        if ((sector[KIND_AT] & KIND_IS_SOUND) != 0) {
            movie_sound_add(sectors_read / SECTORS_A_SOUND, sector + DATA_AT);
        } else {
            keep_part(sector + DATA_AT);
        }
    }
    sectors_read++;
}

/* Whether the frame that shows was read, and others have taken its place since. */
static bool is_gone(u32 number)
{
    return number != 0 && sectors_read >= number * SECTORS_A_FRAME && kept[number % FRAMES_KEPT].number > number;
}

void movie_stream_to(Movie movie, u32 at)
{
    u32 now = at * SECTORS_A_SECOND / UPDATES_A_SECOND, until = now + SECTORS_AHEAD;

    if (movie != open_movie || is_gone(at / UPDATES_A_FRAME)) {
        open_anew(movie);
    }
    while (sectors_read < until && !at_end) {
        read_sector(sectors_read + SECTORS_BACK >= now);
    }
}

const u8 *movie_stream_frame(u32 number, u32 *size)
{
    const PackedFrame *frame = &kept[number % FRAMES_KEPT];

    if (number == 0 || frame->number != number) {
        return NULL;
    }
    *size = frame->size;
    return frame->data;
}
