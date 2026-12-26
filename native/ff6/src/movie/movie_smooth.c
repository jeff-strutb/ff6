/*
 * movie_smooth.c: what the packing did to a frame, softened, so that it does not grow with the picture.
 *
 * The packing keeps a block of 8 by 8 dots as the strengths of 64 waves, each rounded to so many steps, and the colour
 * for two by two dots at a time. The rounding leaves false waves beside every edge, and steps between the blocks. A
 * frame says how coarse its steps are, so it is known how strong such a wave can be. The picture is therefore cut into
 * blocks again, at sixteen places other than the packing's, and there the waves are left out that are too weak to be
 * told from the rounding. What the sixteen say of a dot is put together, those with fewer waves left counting for more.
 * What is the picture's own is strong at most places and stays.
 */
#include <math.h>
#include <string.h>

#include "movie/movie.h"

enum { BLOCK = 8, VALUES = BLOCK * BLOCK, HALF = BLOCK / 2, LANES = 4, FOURS = BLOCK / LANES };
enum { STEP = 2, ROUND = BLOCK };       /* from one place to the next; the dots mirrored round the picture */
static const float weak_part = 0.6f;    /* of a step: a weaker wave is left out */

typedef float Four __attribute__((vector_size(16), aligned(4), may_alias));

static float half_waves[2][HALF][HALF]; /* the even waves and the odd ones, along half a block: the rest mirrors it */

static void make_waves(void)
{
    for (unsigned n = 0; n < BLOCK; n++) {
        for (unsigned at = 0; at < HALF; at++) {
            half_waves[n % 2][n / 2][at] = (n == 0 ? sqrtf(0.125f) : 0.5f)
                                           * cosf((float)((2 * at + 1) * n) * 3.14159265f / 16.0f);
        }
    }
}

/* Of each column the strengths of its waves. */
static inline void to_waves(Four rows[BLOCK][FOURS])
{
    Four made[BLOCK][FOURS];

    for (unsigned four = 0; four < FOURS; four++) {
        for (unsigned n = 0; n < HALF; n++) {
            Four even = { 0.0f }, odd = { 0.0f };

            for (unsigned y = 0; y < HALF; y++) {
                even += (rows[y][four] + rows[BLOCK - 1 - y][four]) * half_waves[0][n][y];
                odd += (rows[y][four] - rows[BLOCK - 1 - y][four]) * half_waves[1][n][y];
            }
            made[2 * n][four] = even;
            made[2 * n + 1][four] = odd;
        }
    }
    memcpy(rows, made, sizeof made);
}

/* And back. */
static inline void from_waves(Four rows[BLOCK][FOURS])
{
    Four made[BLOCK][FOURS];

    for (unsigned four = 0; four < FOURS; four++) {
        for (unsigned y = 0; y < HALF; y++) {
            Four even = { 0.0f }, odd = { 0.0f };

            for (unsigned n = 0; n < HALF; n++) {
                even += rows[2 * n][four] * half_waves[0][n][y];
                odd += rows[2 * n + 1][four] * half_waves[1][n][y];
            }
            made[y][four] = even + odd;
            made[BLOCK - 1 - y][four] = even - odd;
        }
    }
    memcpy(rows, made, sizeof made);
}

static inline void turn(Four rows[BLOCK][FOURS])
{
    float from[BLOCK][BLOCK], to[BLOCK][BLOCK];

    memcpy(from, rows, sizeof from);
    for (unsigned y = 0; y < BLOCK; y++) {
        for (unsigned x = 0; x < BLOCK; x++) {
            to[x][y] = from[y][x];
        }
    }
    memcpy(rows, to, sizeof to);
}

/* A block without its weak waves. The result is how much it counts. `weakest` is turned, as the waves are here. */
static float leave_out_weak(Four rows[BLOCK][FOURS], const float weakest[VALUES])
{
    float strengths[VALUES];
    unsigned left = 0;

    to_waves(rows);
    turn(rows);
    to_waves(rows);
    memcpy(strengths, rows, sizeof strengths);
    for (unsigned n = 0; n < VALUES; n++) {
        bool stays = fabsf(strengths[n]) >= weakest[n];

        strengths[n] = stays ? strengths[n] : 0.0f;
        left += stays;
    }
    memcpy(rows, strengths, sizeof strengths);
    from_waves(rows);
    turn(rows);
    from_waves(rows);
    return 1.0f / (float)left;
}

static unsigned mirrored(int at, unsigned size)
{
    return at < 0 ? (unsigned)(-at - 1) : at >= (int)size ? 2 * size - 1 - (unsigned)at : (unsigned)at;
}

static void clean(float *values, unsigned width, unsigned height, u32 coarse)
{
    enum { LINE = MOVIE_WIDTH + 2 * ROUND, LINES = PICTURE_HEIGHT + 2 * ROUND };
    static float from[LINES][LINE], sums[LINES][LINE], weights[LINES][LINE];
    float weakest[VALUES];

    for (unsigned n = 0; n < VALUES; n++) {
        weakest[n] = n == 0 ? 0.0f
                     : weak_part * (float)(coarse * movie_coarseness[n % BLOCK * BLOCK + n / BLOCK]) / 8.0f;
    }
    for (unsigned y = 0; y < height + 2 * ROUND; y++) {
        for (unsigned x = 0; x < width + 2 * ROUND; x++) {
            from[y][x] = values[mirrored((int)y - ROUND, height) * width + mirrored((int)x - ROUND, width)];
            sums[y][x] = 0.0f;
            weights[y][x] = 0.0f;
        }
    }
    for (unsigned y = STEP; y < height + ROUND; y += STEP) {
        for (unsigned x = STEP; x < width + ROUND; x += STEP) {
            Four rows[BLOCK][FOURS];
            float weight;

            for (unsigned row = 0; row < BLOCK; row++) {
                memcpy(rows[row], &from[y + row][x], sizeof rows[row]);
            }
            weight = leave_out_weak(rows, weakest);
            for (unsigned row = 0; row < BLOCK; row++) {
                for (unsigned four = 0; four < FOURS; four++) {
                    *(Four *)&sums[y + row][x + four * LANES] += rows[row][four] * weight;
                    *(Four *)&weights[y + row][x + four * LANES] += weight;
                }
            }
        }
    }
    for (unsigned y = 0; y < height; y++) {
        for (unsigned x = 0; x < width; x++) {
            values[y * width + x] = sums[y + ROUND][x + ROUND] / weights[y + ROUND][x + ROUND];
        }
    }
}

static void take_apart(const u32 *texels, MovieParts *parts)
{
    for (unsigned y = 0; y < PICTURE_HEIGHT; y++) {
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            u32 texel = texels[y * MOVIE_WIDTH + x];
            float r = (float)(texel >> 16 & 0xFF), g = (float)(texel >> 8 & 0xFF), b = (float)(texel & 0xFF);
            float bright = 0.299f * r + 0.587f * g + 0.114f * b;

            parts->rough[y][x] = bright;
            parts->bright[y][x] = bright;
            if (y % 2 == 0 && x % 2 == 0) {
                parts->red[y / 2][x / 2] = 0.0f;
                parts->blue[y / 2][x / 2] = 0.0f;
            }
            parts->red[y / 2][x / 2] += (r - bright) / (4.0f * 1.402f);
            parts->blue[y / 2][x / 2] += (b - bright) / (4.0f * 1.772f);
        }
    }
}

void movie_smooth(const u32 *texels, u32 coarse, MovieParts *parts)
{
    take_apart(texels, parts);
    if (coarse == 0) {
        return;                         /* nothing was rounded but what cannot be seen */
    }
    if (half_waves[0][0][0] == 0.0f) {
        make_waves();
    }
    clean(parts->bright[0], MOVIE_WIDTH, PICTURE_HEIGHT, coarse);
    clean(parts->red[0], COLOUR_WIDTH, COLOUR_HEIGHT, coarse);
    clean(parts->blue[0], COLOUR_WIDTH, COLOUR_HEIGHT, coarse);
}

float movie_between(unsigned row, unsigned times, unsigned height, unsigned *first, unsigned *second)
{
    float place = ((float)row + 0.5f) / (float)times - 0.5f;

    if (place <= 0.0f) {
        *first = *second = 0;
        return 0.0f;
    }
    *first = (unsigned)place;
    *second = *first + 1 < height ? *first + 1 : *first;
    return place - (float)*first;
}

void movie_enlarge_row(const float *first, const float *second, float part, unsigned width, unsigned times, float *to)
{
    float row[MOVIE_NET_WIDTH / 2 + 2]; /* with one more at each end */

    for (unsigned x = 0; x < width; x++) {
        row[x + 1] = first[x] + part * (second[x] - first[x]);
    }
    row[0] = row[1];
    row[width + 1] = row[width];
    for (unsigned n = 0; n < times; n++) {
        float from_middle = ((float)n + 0.5f) / (float)times - 0.5f;
        const float *left = from_middle < 0.0f ? row : row + 1;
        float way = from_middle < 0.0f ? from_middle + 1.0f : from_middle;

        for (unsigned x = 0; x < width; x++) {
            to[x * times + n] = left[x] + way * (left[x + 1] - left[x]);
        }
    }
}

static inline u32 level(float value)
{
    value = value > 0.0f ? value : 0.0f;
    value = value < 255.0f ? value : 255.0f;
    return (u32)(s32)(value + 0.5f);
}

void movie_join_row(const float *bright, const float *red, const float *blue, unsigned width, u32 *texels)
{
    for (unsigned x = 0; x < width; x++) {
        texels[x] = 0xFF000000u | level(bright[x] + 1.402f * red[x]) << 16
                    | level(bright[x] - 0.3437f * blue[x] - 0.7143f * red[x]) << 8
                    | level(bright[x] + 1.772f * blue[x]);
    }
}

void movie_join(const MovieParts *parts, u32 *texels)
{
    for (unsigned row = 0; row < PICTURE_HEIGHT; row++) {
        float red[MOVIE_WIDTH], blue[MOVIE_WIDTH];
        unsigned first, second;
        float part = movie_between(row, 2, COLOUR_HEIGHT, &first, &second);

        movie_enlarge_row(parts->red[first], parts->red[second], part, COLOUR_WIDTH, 2, red);
        movie_enlarge_row(parts->blue[first], parts->blue[second], part, COLOUR_WIDTH, 2, blue);
        movie_join_row(parts->bright[row], red, blue, MOVIE_WIDTH, texels + row * MOVIE_WIDTH);
    }
}
