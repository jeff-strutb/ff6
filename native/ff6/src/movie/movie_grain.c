/*
 * movie_grain.c: the grain of film, for the movies' pictures.
 *
 * A colour film has three layers, one for each colour, and in each the picture is made of small round clouds of dye.
 * They lie by chance, are of many sizes, and overlap. So their grain is not a dot here and there that is off, but soft
 * clumps of uneven size, and it is another one in each colour. Here a square of such a film is made: cloud by cloud,
 * for each of the three layers. It goes on over its edges, so it can be laid side by side. shaders/movie.shade lays it
 * over the picture.
 */
#include "movie/movie.h"
#include <math.h>

/* Of each layer (red, green, blue): how large its middling cloud is, in texels from the middle to the edge. The blue
   layer has the coarsest grain and the green the finest. */
static const float middling[3] = { 2.5f, 2.3f, 3.1f };
/* How many clouds lie over each place, on the average. */
static const float deep = 2.5f;

static u32 chance_state;

/* 0 to 1 */
static float chance(void)
{
    chance_state ^= chance_state << 13;
    chance_state ^= chance_state >> 17;
    chance_state ^= chance_state << 5;
    return (float)(chance_state >> 8) / 16777216.0f;
}

/* A cloud is thickest in its middle and has no hard edge. */
static void lay_cloud(float *film, float x, float y, float radius)
{
    s32 left = (s32)floorf(x - radius), right = (s32)ceilf(x + radius);
    s32 top = (s32)floorf(y - radius), bottom = (s32)ceilf(y + radius);

    for (s32 row = top; row <= bottom; row++) {
        for (s32 column = left; column <= right; column++) {
            float dx = (float)column - x, dy = (float)row - y;
            float in = 1.0f - (dx * dx + dy * dy) / (radius * radius);

            if (in > 0.0f) {
                film[(row & (GRAIN_TILE - 1)) * GRAIN_TILE + (column & (GRAIN_TILE - 1))] += in * in;
            }
        }
    }
}

/* The red, green and blue of a texel are the three layers: 128 is their average, and 40 more or less is as far as they
   are from it on the average. */
void movie_grain(u32 *texels)
{
    static float film[GRAIN_TILE * GRAIN_TILE];

    chance_state = 0x2F6E2B1u;
    for (u32 n = 0; n < COUNT(film); n++) {
        texels[n] = 0xFF000000u;
    }
    for (u32 layer = 0; layer < 3; layer++) {
        u32 clouds = (u32)(deep * (float)COUNT(film) / (3.14159f * middling[layer] * middling[layer]));
        double sum = 0.0, squares = 0.0;
        float average, spread;

        for (u32 n = 0; n < COUNT(film); n++) {
            film[n] = 0.0f;
        }
        for (u32 n = 0; n < clouds; n++) {
            float x = chance() * GRAIN_TILE, y = chance() * GRAIN_TILE;
            float size = chance() + chance() + chance() - 1.5f;        /* most near 0, few near 1.5 either way */

            lay_cloud(film, x, y, middling[layer] * expf(0.8f * size));
        }
        for (u32 n = 0; n < COUNT(film); n++) {
            sum += film[n];
            squares += (double)film[n] * film[n];
        }
        average = (float)(sum / COUNT(film));
        spread = sqrtf((float)(squares / COUNT(film)) - average * average);
        for (u32 n = 0; n < COUNT(film); n++) {
            float value = 128.5f + 40.0f * (film[n] - average) / spread;

            texels[n] |= (u32)(value < 0.0f ? 0.0f : value > 255.0f ? 255.0f : value) << (16 - 8 * layer);
        }
    }
}
