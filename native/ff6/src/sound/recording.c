/* recording.c: recorded music (recording.h). Nothing here is part of the game's state (CMakeLists.txt). What a quick
   save keeps of it is in the song: its Recording. */
#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/own_files.h"
#include "nshvc/nshvc.h"
#include "sound/driver/driver.h"
#include "sound/recording.h"

enum { FILES = 256 };                   /* the numbers that a file can have, 0 being none */
enum { SIDES = 2, FRAME_BYTES = SIDES * sizeof(s16), FILE_HZ = 44100 };
enum { RING_FRAMES = 1 << 16 };         /* a second and a half */
/* A value between two frames is worked out from the frames around it: so many before, and so many from there on. */
enum { BEFORE = 16, BEYOND = NSHVC_SOUND_CURVE - NSHVC_SOUND_CURVE_BEFORE };
_Static_assert(BEFORE >= NSHVC_SOUND_CURVE_BEFORE, "a stream begins with enough silence");

#define RECORDING_VOLUME 1.2f           /* makes a recording as loud as the songs are */
/* These are for each frame that is heard, NSHVC_SOUND_FINE_HZ of them a second. */
#define VOLUME_STEP (1.0f / 256)        /* the part of a change of volume that is caught up */
#define SWELL_STEP (1.0f / 256)         /* a beginning's gain, up to 1: 256 frames are 3 ms */
#define TAIL_KEPT 0.99f                 /* what stays of a sound that was cut off */
#define SILENT 1e-6f                    /* below this it is over */

/* Songs for which the packs do not simply have the file of the same number. */
enum {
    SONG_TRAIN = 32,                    /* begins with the train alone, which stays the song's own */
    SONG_LAST_BATTLE = 59,              /* has a file for each of its three stages */
    FILE_LAST_BATTLE = 101, FILE_LAST_BATTLE_ENDS = 103,
    SONG_LAST_STAGE_OPENS = 82, SONG_LAST_STAGE = 80,       /* one file for both, if the second has none of its own */
    SONG_ENDING = 83, SONG_ENDING_GOES_ON = 84              /* the same */
};

/* ---- between the threads ----

   The audio thread asks for a stream: a file, read from some place on. The game's thread opens the file and fills the
   ring. A stream's frames are counted from its beginning, which is BEFORE frames of silence, and frame n lies in the
   ring at n % RING_FRAMES. */

/* Written by the audio thread. */
static _Atomic u64 asked;               /* the stream's number, the file's and the frame to begin at, in one value */
enum { ASKED_FILE = 32, ASKED_STREAM = 40 };                /* the bits where the first two begin */
enum { STREAMS = 1 << 24 };             /* the numbers there are for streams, 0 being none */
static _Atomic u64 played_until;        /* the stream's frames before this one may be written over */

/* Written by the game's thread. The audio thread looks at the rest only while open_stream is the one it asked for. */
static _Atomic u32 open_stream;
static s16 ring[RING_FRAMES][SIDES];
static _Atomic u64 read_until;          /* the stream's frames before this one are in the ring */
static _Atomic bool all_read;           /* and no more will follow */
static u32 file_frames;                 /* the open file's length */
static u32 file_loop;                   /* the frame that its end goes back to */

static _Atomic bool has_file[FILES];
static _Atomic bool is_chosen = true;   /* the player wants the recordings */
static bool goes_round[FILES];          /* at its end the file goes back; written before anything plays */

/* ---- the game's side: the files ---- */

static const char preference[] = "music.sav";               /* one byte: is_chosen */
static char *paths[FILES];              /* NULL where there is no file */
static OwnFile *file;                   /* the open one, or NULL */
static u32 file_place;                  /* the frame of it that is read next */

/* The number at the end of a name, as in "ff3-36.pcm"; 0 if it is no such name. */
static unsigned number_in(const char *path)
{
    enum { ENDING = 4, DIGITS_MOST = 3 };
    static const char ending[ENDING + 1] = ".pcm";
    size_t end = strlen(path), first;
    unsigned number;

    if (end < ENDING) {
        return 0;
    }
    end -= ENDING;
    for (unsigned n = 0; n < ENDING; n++) {
        if (tolower((unsigned char)path[end + n]) != ending[n]) {
            return 0;
        }
    }
    first = end;
    while (first > 0 && path[first - 1] >= '0' && path[first - 1] <= '9') {
        first--;
    }
    if (end - first > DIGITS_MOST) {
        return 0;
    }
    number = (unsigned)atoi(path + first);                  /* 0 where there is no digit */
    return number < FILES ? number : 0;
}

/* Of two files for one song the first by name counts, in whatever order the system lists them. */
static void add_file(const char *path)
{
    unsigned number = number_in(path);
    char *kept;

    if (number == 0 || (paths[number] != NULL && strcmp(paths[number], path) <= 0)) {
        return;
    }
    kept = malloc(strlen(path) + 1);
    if (kept == NULL) {
        fprintf(stderr, "music: no memory\n");
        return;
    }
    strcpy(kept, path);
    free(paths[number]);
    paths[number] = kept;
    atomic_store(&has_file[number], true);
}

/* Whether a track, left to itself, is played for ever. Jumps that wait for the game, or for a certain pass of a loop,
   do not count. */
static bool track_goes_round(u32 at)
{
    for (;;) {
        const SoundEvent *event = &sound_events[at];

        switch ((SoundEventKind)event->kind) {
        case EVENT_END:
            return false;
        case EVENT_LOOP_START:
            if (event->value == 0) {
                return true;
            }
            at++;
            break;
        case EVENT_JUMP:
        case EVENT_EFFECT_TRACK:
            if (event->target <= at) {
                return true;
            }
            at = event->target;
            break;
        default:
            at++;
            break;
        }
    }
}

/* A song is played for ever if any of its tracks is. */
static bool song_goes_round(unsigned number)
{
    for (unsigned v = 0; v < SONG_TRACKS; v++) {
        u32 first = sound_songs[number].tracks[0][v];

        if (first != NO_TRACK && track_goes_round(first)) {
            return true;
        }
    }
    return false;
}

bool recording_any(void)
{
    for (unsigned number = 0; number < FILES; number++) {
        if (paths[number] != NULL) {
            return true;
        }
    }
    return false;
}

bool recording_chosen(void)
{
    return atomic_load(&is_chosen);
}

void recording_start(void)
{
    u8 saved;

    for (unsigned number = 0; number < FILES; number++) {
        goes_round[number] = number >= sound_song_count || song_goes_round(number);
    }
    goes_round[SONG_LAST_STAGE_OPENS] = true;       /* the last stage's song goes on in it */
    if (nshvc_save_read(preference, &saved, sizeof saved) == sizeof saved) {
        atomic_store(&is_chosen, saved != 0);
    }
    own_music_each(add_file);
}

void recording_switch(void)
{
    u8 saved;

    if (!recording_any()) {
        own_music_each(add_file);
        atomic_store(&is_chosen, true);
    } else {
        atomic_store(&is_chosen, !recording_chosen());
    }
    saved = recording_chosen();
    nshvc_save_write(preference, &saved, sizeof saved);
}

/* ---- the game's side: reading ---- */

enum { HEAD_BYTES = 8 };                /* "MSU1", and the frame that the end goes back to */

/* The file's frame after so many have been played: past the end it is in the loop, or the end if there is no loop. */
static u32 frame_after(u32 frames, bool round)
{
    if (frames < file_frames) {
        return frames;
    }
    return round ? file_loop + (frames - file_frames) % (file_frames - file_loop) : file_frames;
}

/* Opens a file, to be read on as after `from` frames of it. False if it cannot be read, or is no recording. */
static bool open_file(unsigned number, u32 from)
{
    struct { char magic[4]; u32 loop; } head;
    u64 bytes;

    file = own_music_open(paths[number], &bytes);
    if (own_file_read(file, &head, HEAD_BYTES) != HEAD_BYTES || memcmp(head.magic, "MSU1", 4) != 0
        || bytes < HEAD_BYTES + FRAME_BYTES || bytes / FRAME_BYTES > UINT32_MAX) {
        return false;
    }
    file_frames = (u32)((bytes - HEAD_BYTES) / FRAME_BYTES);
    file_loop = head.loop < file_frames ? head.loop : 0;
    file_place = frame_after(from, goes_round[number]);
    return own_music_seek(file, HEAD_BYTES + (u64)file_place * FRAME_BYTES);
}

/* Reads on until the ring is full. At its end the file goes back to its loop, if it goes round. */
static void fill_ring(bool round)
{
    enum { PART = 4096 };               /* the frames that are read at once, at most */
    u64 until = atomic_load_explicit(&read_until, memory_order_relaxed);
    u64 room_until = atomic_load_explicit(&played_until, memory_order_acquire) + RING_FRAMES;

    while (!atomic_load_explicit(&all_read, memory_order_relaxed) && until + PART <= room_until) {
        u32 at = (u32)(until % RING_FRAMES), frames = RING_FRAMES - at, got;

        frames = frames < PART ? frames : PART;
        frames = frames < file_frames - file_place ? frames : file_frames - file_place;
        got = (u32)(own_file_read(file, ring[at], (size_t)frames * FRAME_BYTES) / FRAME_BYTES);
        until += got;
        file_place += got;
        atomic_store_explicit(&read_until, until, memory_order_release);
        if (got < frames) {
            atomic_store_explicit(&all_read, true, memory_order_release);       /* it cannot be read any more */
        } else if (file_place == file_frames) {
            file_place = file_loop;
            if (!round || !own_music_seek(file, HEAD_BYTES + (u64)file_loop * FRAME_BYTES)) {
                atomic_store_explicit(&all_read, true, memory_order_release);
            }
        }
    }
}

/* Opens what the audio thread asked for, and reads on. A file that is no recording is left out from then on, and its
   song is heard. */
void recording_update(void)
{
    u64 request = atomic_load_explicit(&asked, memory_order_acquire);
    u32 stream = (u32)(request >> ASKED_STREAM), from = (u32)request;
    unsigned number = request >> ASKED_FILE & (FILES - 1);

    if (stream == 0 || !atomic_load(&has_file[number])) {
        return;
    }
    if (stream == atomic_load_explicit(&open_stream, memory_order_relaxed)) {
        fill_ring(goes_round[number]);
        return;
    }
    own_file_close(file);
    if (!open_file(number, from)) {
        fprintf(stderr, "music: %s is no recording that can be played\n", paths[number]);
        own_file_close(file);
        file = NULL;
        atomic_store(&has_file[number], false);
        return;
    }
    memset(ring[0], 0, BEFORE * sizeof ring[0]);
    atomic_store_explicit(&all_read, false, memory_order_relaxed);
    atomic_store_explicit(&read_until, BEFORE, memory_order_relaxed);
    fill_ring(goes_round[number]);
    atomic_store_explicit(&open_stream, stream, memory_order_release);
}

/* ---- the audio thread's side ---- */

static u32 last_stream = 1;             /* the number of the stream asked for last */
static u32 stream_start;                /* the frames played before it began */
static double stream_next;              /* the stream's frame that is heard next */
static u32 part_frame;                  /* of keep_time: a frame not yet full, in parts of NSHVC_SOUND_FINE_HZ */
static bool is_heard;                   /* the recording is heard, and the song is not */
static float volume;                    /* follows the song's, 0 to 1 */
static float swell;                     /* 0 to 1: a beginning is soft, so that nothing clicks */
static float sample[SIDES];             /* the sound of this frame, or of the last one */
static float tail[SIDES];               /* dies away where a recording was cut off, for the same reason */

/* The file that a song begins with; 0 for none. */
static u8 first_file(u8 of_song)
{
    switch (of_song) {
    case SONG_TRAIN:
        return 0;
    case SONG_LAST_BATTLE:
        return FILE_LAST_BATTLE;
    default:
        return of_song;
    }
}

/* The song before this one, if its file goes on through both; 0 for none. */
static u8 song_before(u8 of_song)
{
    switch (of_song) {
    case SONG_LAST_STAGE:
        return SONG_LAST_STAGE_OPENS;
    case SONG_ENDING_GOES_ON:
        return SONG_ENDING;
    default:
        return 0;
    }
}

void RecordingBegin(u8 of_song)
{
    const Recording *playing = &song.recording;
    u8 before = song_before(of_song);

    if (before != 0 && playing->number == before && !playing->over && !atomic_load(&has_file[of_song])) {
        return;
    }
    song.recording = (Recording){ .number = first_file(of_song) };
}

void RecordingNextPart(void)
{
    u8 number = song.recording.number;

    if (song_number == SONG_TRAIN && number == 0) {
        song.recording = (Recording){ .number = SONG_TRAIN };
    } else if (song_number == SONG_LAST_BATTLE && number < FILE_LAST_BATTLE_ENDS) {
        song.recording = (Recording){ .number = (u8)(number + 1) };
    }
}

/* The recording stops here, and its last sound dies away. */
static void cut_off(void)
{
    for (unsigned side = 0; side < SIDES; side++) {
        tail[side] += sample[side];
        sample[side] = 0.0f;
    }
    swell = 0.0f;
}

/* The song's volume, 0 to 1. */
static float volume_now(void)
{
    return (float)fade_value(&mix.song_volume) / SOUND_FULL;
}

/* Has the song's file read, from where the song is in it. */
static void ask_for_stream(void)
{
    cut_off();
    last_stream = last_stream + 1 < STREAMS ? last_stream + 1 : 1;
    song.recording.stream = last_stream;
    stream_start = song.recording.place;
    stream_next = BEFORE;
    volume = volume_now();
    atomic_store_explicit(&played_until, 0, memory_order_relaxed);
    atomic_store_explicit(&asked,
                          (u64)last_stream << ASKED_STREAM | (u64)song.recording.number << ASKED_FILE | stream_start,
                          memory_order_release);
}

/* The number of its stream may be another one's by now, above all in a quick save from an earlier run. */
void RecordingTakeUp(void)
{
    song.recording.stream = 0;
}

void RecordingStep(void)
{
    bool now = song_number != SOUND_NO_SONG && atomic_load(&is_chosen) && atomic_load(&has_file[song.recording.number]);

    if (now != is_heard) {
        is_heard = now;
        if (now) {
            song.recording.stream = 0;              /* its place has gone on since it was heard (keep_time) */
        }
        change_all_volumes();
    }
    if (is_heard && song.recording.stream != last_stream) {
        ask_for_stream();
    }
}

bool RecordingSounds(void)
{
    return is_heard;
}

/* Not in the ending: its scenes go by its two songs, and one file is for both. */
bool RecordingEndsSong(void)
{
    u8 number = song.recording.number;

    return is_heard && song_number != SOUND_NO_SONG && !goes_round[number] && number != SONG_ENDING;
}

bool RecordingIsOver(void)
{
    return song.recording.over;
}

/* The recording's values at stream_place, between two frames of the file: -1 to 1. */
static void values_now(float values[SIDES])
{
    u64 frame = (u64)stream_next;
    const float *weights = nshvc_sound_curve_flat((float)(stream_next - (double)frame));

    values[0] = values[1] = 0.0f;
    for (unsigned n = 0; n < NSHVC_SOUND_CURVE; n++) {
        const s16 *at = ring[(frame + n - NSHVC_SOUND_CURVE_BEFORE) % RING_FRAMES];

        for (unsigned side = 0; side < SIDES; side++) {
            values[side] += weights[n] * at[side];
        }
    }
    for (unsigned side = 0; side < SIDES; side++) {
        values[side] /= 32768.0f;
    }
}

/* Works out the next frame: sample. */
static void play_frame(void)
{
    float values[SIDES];

    values_now(values);
    if (mix.mono) {
        values[0] = values[1] = (values[0] + values[1]) / 2;
    }
    volume += (volume_now() - volume) * VOLUME_STEP;
    swell = swell + SWELL_STEP < 1.0f ? swell + SWELL_STEP : 1.0f;
    for (unsigned side = 0; side < SIDES; side++) {
        sample[side] = values[side] * volume * swell * RECORDING_VOLUME;
    }
    stream_next += (double)FILE_HZ / NSHVC_SOUND_FINE_HZ;
}

/* The file's frame that is next, for when the song is put aside or the original is heard. */
static u32 place_in_file(void)
{
    u64 at = stream_start + (u64)stream_next - BEFORE;

    return at < file_frames ? (u32)at : file_loop + (u32)((at - file_frames) % (file_frames - file_loop));
}

/* While the original is heard, the recording's place goes on as if it were played, so that a change keeps the time.
   The place may pass the file's end: open_file sees to that. */
static void keep_time(u32 frames)
{
    if (song_number == SOUND_NO_SONG || mix.held || !atomic_load(&has_file[song.recording.number])) {
        return;
    }
    part_frame += frames * FILE_HZ;
    song.recording.place += part_frame / NSHVC_SOUND_FINE_HZ;
    part_frame %= NSHVC_SOUND_FINE_HZ;
}

/* Adds the recording to the sound. Where it is off, held by a pause, over, or not read in time, only its tail is
   added. */
void recording_mix(float *lr, u32 frames)
{
    bool plays = is_heard && !mix.held && !song.recording.over && song.recording.stream == last_stream
                 && atomic_load_explicit(&open_stream, memory_order_acquire) == last_stream;
    /* In this order: once all is read, read_until does not change any more. */
    bool file_ended = plays && atomic_load_explicit(&all_read, memory_order_acquire);
    u64 until = plays ? atomic_load_explicit(&read_until, memory_order_acquire) : 0;

    for (u32 frame = 0; frame < frames; frame++) {
        if (plays && (u64)stream_next + BEYOND <= until) {
            play_frame();
        } else {
            song.recording.over = song.recording.over || file_ended;
            cut_off();
        }
        for (unsigned side = 0; side < SIDES; side++) {
            lr[2 * frame + side] += sample[side] + tail[side];
            tail[side] = fabsf(tail[side]) < SILENT ? 0.0f : tail[side] * TAIL_KEPT;
        }
    }
    if (plays) {
        song.recording.place = place_in_file();
        atomic_store_explicit(&played_until, (u64)stream_next - BEFORE, memory_order_release);
    } else if (!is_heard) {
        keep_time(frames);
    }
}
