/*
 * movie_sound.c: a movie's sound: unpacked on the game's thread, played on the audio thread.
 *
 * It is stereo at 37800 Hz. A sector has 18 groups, a group four parts for each side, a part 28 values of four bits:
 * what is to be added to a guess from the two values before.
 *
 * The two threads share a ring of values. The game says after each update which value is due, and the audio thread
 * plays from there at its own pace, but never far from it: when the game stands still, the sound does.
 */
#include <math.h>
#include <stdatomic.h>
#include <string.h>

#include "movie/movie.h"
#include "nshvc/nshvc.h"

enum { MOVIE_HZ = 37800, UPDATE_FRAMES = MOVIE_HZ / 60 };
enum { GROUPS = 18, GROUP_BYTES = 128, GROUP_HEAD = 16, PARTS = 8, PART_VALUES = 28, SIDES = 2 };
enum { SECTOR_FRAMES = GROUPS * PARTS / SIDES * PART_VALUES };          /* 2016, the length of eight sectors */
enum { RING_FRAMES = 1 << 16 };
enum { STRAYS_MOST = 8 * UPDATE_FRAMES, FADE_FRAMES = 256 };
enum { TAPS = 24, STEPS = 128 };
#define NOTHING_DUE UINT32_MAX

static s16 ring[RING_FRAMES][SIDES];
static _Atomic u32 there_until;         /* the frames before this one are in the ring */
static _Atomic u32 due = NOTHING_DUE;
static atomic_bool fades_out;

/* ---- unpacking ---- */

static s32 before[SIDES][2];            /* each side's last value, and the one before that */

static void unpack_part(const u8 *group, unsigned part, u32 first)
{
    static const s16 last_counts[4] = { 0, 60, 115, 98 }, older_counts[4] = { 0, 0, -52, -55 };     /* in 64ths */
    unsigned side = part % SIDES, kind = group[4 + part] >> 4 & 3, finer = group[4 + part] & 15;
    s32 *last = before[side];

    for (u32 n = 0; n < PART_VALUES; n++) {
        u32 bits = group[GROUP_HEAD + n * 4 + part / 2] >> part % 2 * 4 & 15;
        s32 step = ((s32)bits - (bits >= 8 ? 16 : 0)) * 4096;
        s32 value = (step >> finer) + ((last[0] * last_counts[kind] + last[1] * older_counts[kind] + 32) >> 6);

        value = value < -32768 ? -32768 : value > 32767 ? 32767 : value;
        last[1] = last[0];
        last[0] = value;
        ring[(first + n) % RING_FRAMES][side] = (s16)value;
    }
}

void movie_sound_begin(void)
{
    movie_sound_off();
    memset(ring, 0, sizeof ring);
    memset(before, 0, sizeof before);
    atomic_store_explicit(&there_until, 0, memory_order_release);
}

void movie_sound_add(u32 number, const u8 *groups)
{
    u32 first = number * SECTOR_FRAMES;

    for (unsigned group = 0; group < GROUPS; group++) {
        for (unsigned part = 0; part < PARTS; part++) {
            unpack_part(groups + group * GROUP_BYTES, part, first + (group * PARTS + part) / SIDES * PART_VALUES);
        }
    }
    atomic_store_explicit(&there_until, first + SECTOR_FRAMES, memory_order_release);
}

/* ---- playing ---- */

/* A sector's sound is heard once it has been read, which is when the time of its eight sectors is over. */
void movie_sound_at(u32 update, bool fades)
{
    u32 frames = update * UPDATE_FRAMES;

    atomic_store_explicit(&fades_out, fades, memory_order_relaxed);
    atomic_store_explicit(&due, frames < SECTOR_FRAMES ? NOTHING_DUE : frames - SECTOR_FRAMES, memory_order_release);
}

void movie_sound_off(void)
{
    atomic_store_explicit(&due, NOTHING_DUE, memory_order_release);
}

/* How much each of the values round a place counts, by how far it is on to the next: the engine has fewer frames a
   second, and what is too high for it must go. */
static float weights[STEPS][TAPS];

static void make_weights(void)
{
    const float pi = 3.14159265f, kept = 0.95f * NSHVC_SOUND_HZ / MOVIE_HZ;

    for (unsigned step = 0; step < STEPS; step++) {
        float sum = 0.0f;

        for (unsigned tap = 0; tap < TAPS; tap++) {
            float x = (float)tap - (float)(TAPS / 2 - 1) - (float)step / STEPS;
            float wave = fabsf(x) < 1e-6f ? kept : sinf(pi * kept * x) / (pi * x);

            weights[step][tap] = wave * (0.5f + 0.5f * cosf(2.0f * pi * x / (TAPS + 1)));
            sum += weights[step][tap];
        }
        for (unsigned tap = 0; tap < TAPS; tap++) {
            weights[step][tap] /= sum;
        }
    }
}

static float value_at(double place, unsigned side)
{
    u32 whole = (u32)place;
    const float *weight = weights[(unsigned)((place - whole) * STEPS)];
    float sum = 0.0f;

    for (unsigned tap = 0; tap < TAPS; tap++) {
        sum += weight[tap] * ring[(whole + tap - (TAPS / 2 - 1)) % RING_FRAMES][side];
    }
    return sum / 32768.0f;
}

void movie_mix(float *lr, u32 frames)
{
    static double place;                /* in the movie's frames */
    static bool plays, stands;          /* it has come too far, and waits until the game is there too */
    static float swell;                 /* it begins softly, so that nothing clicks, and fades out when it is skipped */
    static bool made;
    u32 now = atomic_load_explicit(&due, memory_order_acquire);
    bool fades = atomic_load_explicit(&fades_out, memory_order_relaxed);
    double until = (double)atomic_load_explicit(&there_until, memory_order_acquire) - TAPS;

    if (!made) {
        make_weights();
        made = true;
    }
    if (now == NOTHING_DUE) {
        plays = false;
        return;
    }
    if (!plays || fabs(place - now) > 2 * STRAYS_MOST || place + STRAYS_MOST < now) {
        place = now;
        plays = true;
        stands = false;
        swell = 0.0f;
    }
    if (stands && place > now) {
        return;
    }
    if (until > (double)now + STRAYS_MOST) {
        until = (double)now + STRAYS_MOST;
    }
    stands = false;
    for (u32 frame = 0; frame < frames; frame++) {
        float volume = (float)(until - place) / FADE_FRAMES;

        if (volume <= 0.0f) {
            stands = true;
            swell = 0.0f;
            return;
        }
        swell += fades ? -60.0f / (FADE_UPDATES * NSHVC_SOUND_HZ) : 1.0f / FADE_FRAMES;
        swell = swell < 0.0f ? 0.0f : swell > 1.0f ? 1.0f : swell;
        volume = volume < swell ? volume : swell;
        for (unsigned side = 0; side < SIDES; side++) {
            lr[2 * frame + side] += value_at(place, side) * volume;
        }
        place += (double)MOVIE_HZ / NSHVC_SOUND_HZ;
    }
}
