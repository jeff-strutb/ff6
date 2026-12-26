/*
 * movie_frame.c: a frame of a movie unpacked.
 *
 * A frame is cut into squares of 16 by 16 dots, column by column from the left. Each has six blocks of 8 by 8 values:
 * two of colour, for two by two dots each, and four of brightness. A block is packed as in MPEG-1: the strengths of
 * 64 patterns of waves, the plain one first and then the finer and finer ones. Most are 0, so what is stored is how
 * many zeros come before the next strength, and the strength, the most frequent pairs in the fewest bits.
 *
 * Nothing is done to the picture beyond that. What the packing left in it is movie_smooth.c's.
 */
#include <math.h>
#include <string.h>

#include "movie/movie.h"

enum { SQUARE = 16, BLOCK = 8, VALUES = BLOCK * BLOCK, BLOCKS = 6 };
enum { HEAD_BYTES = 8, FORM = 2 };                      /* of a frame's data; the one form of it that the movies have */
enum { RUNS = 32, CODE_BITS = 16, CODES = 1 << CODE_BITS };
enum { RUN_END = 0xFF, RUN_WRITTEN_OUT = 0xFE };        /* two codes that are no pair */

/* The pairs' codes: for each number of zeros those of the strengths from 1 up. */
typedef struct PairCode { u8 bits, code; } PairCode;
static const u8 strengths_of[RUNS] = {
    40, 18, 5, 4, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};
static const PairCode pair_codes[] = {
    { 2, 0x03 }, { 4, 0x04 }, { 5, 0x05 }, { 7, 0x06 }, { 8, 0x26 }, { 8, 0x21 }, { 10, 0x0A }, { 12, 0x1D },
    { 12, 0x18 }, { 12, 0x13 }, { 12, 0x10 }, { 13, 0x1A }, { 13, 0x19 }, { 13, 0x18 }, { 13, 0x17 }, { 14, 0x1F },
    { 14, 0x1E }, { 14, 0x1D }, { 14, 0x1C }, { 14, 0x1B }, { 14, 0x1A }, { 14, 0x19 }, { 14, 0x18 }, { 14, 0x17 },
    { 14, 0x16 }, { 14, 0x15 }, { 14, 0x14 }, { 14, 0x13 }, { 14, 0x12 }, { 14, 0x11 }, { 14, 0x10 }, { 15, 0x18 },
    { 15, 0x17 }, { 15, 0x16 }, { 15, 0x15 }, { 15, 0x14 }, { 15, 0x13 }, { 15, 0x12 }, { 15, 0x11 }, { 15, 0x10 },
    { 3, 0x03 }, { 6, 0x06 }, { 8, 0x25 }, { 10, 0x0C }, { 12, 0x1B }, { 13, 0x16 }, { 13, 0x15 }, { 15, 0x1F },
    { 15, 0x1E }, { 15, 0x1D }, { 15, 0x1C }, { 15, 0x1B }, { 15, 0x1A }, { 15, 0x19 }, { 16, 0x13 }, { 16, 0x12 },
    { 16, 0x11 }, { 16, 0x10 },
    { 4, 0x05 }, { 7, 0x04 }, { 10, 0x0B }, { 12, 0x14 }, { 13, 0x14 },
    { 5, 0x07 }, { 8, 0x24 }, { 12, 0x1C }, { 13, 0x13 },
    { 5, 0x06 }, { 10, 0x0F }, { 12, 0x12 },
    { 6, 0x07 }, { 10, 0x09 }, { 13, 0x12 },
    { 6, 0x05 }, { 12, 0x1E }, { 16, 0x14 },
    { 6, 0x04 }, { 12, 0x15 },
    { 7, 0x07 }, { 12, 0x11 },
    { 7, 0x05 }, { 13, 0x11 },
    { 8, 0x27 }, { 13, 0x10 },
    { 8, 0x23 }, { 16, 0x1A },
    { 8, 0x22 }, { 16, 0x19 },
    { 8, 0x20 }, { 16, 0x18 },
    { 10, 0x0E }, { 16, 0x17 },
    { 10, 0x0D }, { 16, 0x16 },
    { 10, 0x08 }, { 16, 0x15 },
    { 12, 0x1F }, { 12, 0x1A }, { 12, 0x19 }, { 12, 0x17 }, { 12, 0x16 }, { 13, 0x1F }, { 13, 0x1E }, { 13, 0x1D },
    { 13, 0x1C }, { 13, 0x1B }, { 16, 0x1F }, { 16, 0x1E }, { 16, 0x1D }, { 16, 0x1C }, { 16, 0x1B }
};
static const PairCode end_code = { 2, 0x02 }, written_out_code = { 6, 0x01 };
enum { RUN_BITS = 6, STRENGTH_BITS = 10 };              /* of a pair that has no code */

/* Where in a block the strengths go, in the order they are stored. */
static const u8 place_of[VALUES] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};
/* How coarse each strength is stored, by its place. */
const u8 movie_coarseness[VALUES] = {
    2, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38, 22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83
};

typedef struct Pair { u8 run, strength, bits; } Pair;
static Pair pairs[CODES];                               /* by the next 16 bits */
static float waves[BLOCK][BLOCK];                       /* the pattern's number; the place along it */
static bool made;

static void put_code(PairCode code, u8 run, u8 strength)
{
    u32 rest = CODE_BITS - code.bits;

    for (u32 n = 0; n < 1u << rest; n++) {
        pairs[(u32)code.code << rest | n] = (Pair){ .run = run, .strength = strength, .bits = code.bits };
    }
}

static void make_tables(void)
{
    const PairCode *code = pair_codes;

    for (unsigned run = 0; run < RUNS; run++) {
        for (unsigned strength = 1; strength <= strengths_of[run]; strength++) {
            put_code(*code++, (u8)run, (u8)strength);
        }
    }
    put_code(end_code, RUN_END, 0);
    put_code(written_out_code, RUN_WRITTEN_OUT, 0);
    for (unsigned n = 0; n < BLOCK; n++) {
        for (unsigned at = 0; at < BLOCK; at++) {
            waves[n][at] = (n == 0 ? sqrtf(0.125f) : 0.5f) * cosf((float)((2 * at + 1) * n) * 3.14159265f / 16.0f);
        }
    }
    made = true;
}

/* The bits of a frame: pairs of bytes, the second first. */
typedef struct Bits { const u8 *at, *end; u32 held; unsigned count; } Bits;

static u32 look(Bits *bits, unsigned count)
{
    while (bits->count < count) {
        u32 next = 0;

        if (bits->end - bits->at >= 2) {
            next = bits->at[0] | (u32)bits->at[1] << 8;
        }
        bits->at += 2;                                  /* past the end too, which tells that it was passed */
        bits->held = bits->held << 16 | next;
        bits->count += 16;
    }
    return bits->held >> (bits->count - count) & ((1u << count) - 1);
}

static u32 take(Bits *bits, unsigned count)
{
    u32 value = look(bits, count);

    bits->count -= count;
    return value;
}

static s32 take_signed(Bits *bits, unsigned count)
{
    s32 value = (s32)take(bits, count);

    return value >= 1 << (count - 1) ? value - (1 << count) : value;
}

/* The strengths of a block. False: the data is not good. */
static bool read_block(Bits *bits, s32 coarse, float strengths[VALUES])
{
    unsigned at = 0;

    memset(strengths, 0, VALUES * sizeof *strengths);
    strengths[0] = (float)(take_signed(bits, STRENGTH_BITS) * movie_coarseness[0]);
    for (;;) {
        Pair pair = pairs[look(bits, CODE_BITS)];
        s32 strength = pair.strength;

        if (pair.bits == 0) {
            return false;
        }
        bits->count -= pair.bits;
        if (pair.run == RUN_END) {
            return true;
        }
        if (pair.run == RUN_WRITTEN_OUT) {
            at += take(bits, RUN_BITS);
            strength = take_signed(bits, STRENGTH_BITS);
        } else {
            at += pair.run;
            strength = take(bits, 1) != 0 ? -strength : strength;
        }
        if (++at >= VALUES) {
            return false;
        }
        strengths[place_of[at]] = (float)(strength * movie_coarseness[place_of[at]] * coarse) / 8.0f;
    }
}

/* The waves added up, along the rows first and then down the columns. */
static void add_waves(const float strengths[VALUES], float values[VALUES])
{
    float rows[VALUES] = { 0.0f };

    memset(values, 0, VALUES * sizeof *values);
    for (unsigned y = 0; y < BLOCK; y++) {
        for (unsigned n = 0; n < BLOCK; n++) {
            float strength = strengths[y * BLOCK + n];

            if (strength != 0.0f) {
                for (unsigned x = 0; x < BLOCK; x++) {
                    rows[y * BLOCK + x] += strength * waves[n][x];
                }
            }
        }
    }
    for (unsigned n = 0; n < BLOCK; n++) {
        for (unsigned y = 0; y < BLOCK; y++) {
            for (unsigned x = 0; x < BLOCK; x++) {
                values[y * BLOCK + x] += rows[n * BLOCK + x] * waves[n][y];
            }
        }
    }
}

static u32 level(float value)
{
    return value <= 0.0f ? 0 : value >= 255.0f ? 255 : (u32)(value + 0.5f);
}

enum { RED, BLUE, BRIGHT };             /* a square's blocks: two of how far from grey it is, four of brightness */

static void put_square(float values[BLOCKS][VALUES], u32 *texels)
{
    for (unsigned y = 0; y < SQUARE; y++) {
        for (unsigned x = 0; x < SQUARE; x++) {
            unsigned colour = y / 2 * BLOCK + x / 2;
            float red = values[RED][colour], blue = values[BLUE][colour];
            float bright = values[BRIGHT + y / BLOCK * 2 + x / BLOCK][y % BLOCK * BLOCK + x % BLOCK] + 128.0f;

            texels[y * MOVIE_WIDTH + x] = 0xFF000000u | level(bright + 1.402f * red) << 16
                                          | level(bright - 0.3437f * blue - 0.7143f * red) << 8
                                          | level(bright + 1.772f * blue);
        }
    }
}

u32 movie_frame_coarse(const u8 *data, u32 size)
{
    return size < HEAD_BYTES ? 0 : data[4];
}

void movie_frame_unpack(const u8 *data, u32 size, u32 *texels)
{
    Bits bits = { .at = data + HEAD_BYTES, .end = data + size };
    s32 coarse;

    if (!made) {
        make_tables();
    }
    if (size < HEAD_BYTES || data[6] != FORM) {
        return;
    }
    coarse = (s32)movie_frame_coarse(data, size);
    for (unsigned x = 0; x < MOVIE_WIDTH; x += SQUARE) {
        for (unsigned y = 0; y < MOVIE_HEIGHT; y += SQUARE) {
            float strengths[VALUES], values[BLOCKS][VALUES];

            for (unsigned block = 0; block < BLOCKS; block++) {
                if (!read_block(&bits, coarse, strengths)) {
                    return;
                }
                add_waves(strengths, values[block]);
            }
            put_square(values, texels + y * MOVIE_WIDTH + x);
        }
    }
}
