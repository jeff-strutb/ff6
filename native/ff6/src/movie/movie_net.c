/*
 * movie_net.c: a frame drawn anew at four times its size, by a small net that has learnt these two movies.
 *
 * It has seven layers. In each, every number of every dot is a sum over the numbers that the dot and its eight
 * neighbours had in the layer before, each times a weight. Four go in for a dot: its brightness as it was unpacked,
 * the same without the packing's traces, and its colour. Sixteen a dot go from layer to layer, of which those below
 * nothing become nothing; at the end the first layer's are added. The last layer makes 24 of them: the brightness of
 * the sixteen dots that take the place of one, and how the colour, which is there for two by two of those, differs from
 * the picture's evenly enlarged.
 *
 * The weights are in several tables, each for the scenes it draws best (movie_net_weights.h). All were taught from the
 * same first one, so where one scene turns into another the table can turn into the next one's too.
 *
 * It is plain sums, so it runs on any processor and is the same everywhere. It is a lot of them, 800 million a frame.
 * So a frame is made while the one before it shows, by the engine's other threads: the picture is cut into bands, a
 * job each, which know as many rows beyond their own as a dot can depend on.
 */
#include <string.h>

#include "movie/movie.h"
#include "movie/movie_net_weights.h"
#include "nshvc/nshvc.h"

enum { ADDING_LAYER = 5, LAST_LAYER = 6, FIRST_INPUTS = 4, NUMBERS = 16, LAST_NUMBERS = 24, LANES = 4 };
enum { DOTS_AT_ONCE = 4, LAST_DOTS_AT_ONCE = 2 };
enum { BANDS = 2, BAND = PICTURE_HEIGHT / BANDS, BEYOND = 8 };
/* Round what a band works on lies one dot of nothing, so that every dot has eight neighbours. */
enum { LINE = MOVIE_WIDTH + 2, LINES = BAND + 2 * BEYOND + 2 };
enum { TURNING = 10 };                  /* frames that a table takes to turn into the next */

typedef float Four __attribute__((vector_size(16), aligned(4), may_alias));     /* four numbers worked on together */

typedef struct Band {
    float in[LINES * LINE * FIRST_INPUTS];
    float first[LINES * LINE * NUMBERS], even[LINES * LINE * NUMBERS], odd[LINES * LINE * NUMBERS];
    float made[BAND + 2 * BEYOND][MOVIE_WIDTH * LAST_NUMBERS];
    float red[2 * (BAND + 2 * BEYOND)][2 * MOVIE_WIDTH], blue[2 * (BAND + 2 * BEYOND)][2 * MOVIE_WIDTH];
} Band;

static const MovieParts *source;
static float weights[NET_WEIGHTS], added[NET_SUMS];    /* the frame's table */
static u32 texels[MOVIE_NET_HEIGHT * MOVIE_NET_WIDTH];
static nshvc_job_group in_work;

/* A row of a layer. `from` and `to` are its first dot in the layer before and in this one, `inputs` how many numbers a
   dot has there, and `fours` how many times four it gets. `dots` are made together. */
static inline __attribute__((always_inline)) void sum_row(const float *from, unsigned inputs, const float *weight_of,
                                                          const float *add, float *to, unsigned fours, unsigned dots)
{
    for (unsigned x = 0; x < MOVIE_WIDTH; x += dots) {
        const float *weight = weight_of;
        Four sums[DOTS_AT_ONCE][LAST_NUMBERS / LANES];

        for (unsigned dot = 0; dot < dots; dot++) {
            for (unsigned n = 0; n < fours; n++) {
                sums[dot][n] = *(const Four *)(add + n * LANES);
            }
        }
        for (int near = 0; near < 9; near++) {
            const float *input = from + ((near / 3 - 1) * LINE + (int)x + near % 3 - 1) * (int)inputs;

            for (unsigned i = 0; i < inputs; i++, weight += fours * LANES) {
                for (unsigned dot = 0; dot < dots; dot++) {
                    for (unsigned n = 0; n < fours; n++) {
                        sums[dot][n] += *(const Four *)(weight + n * LANES) * input[dot * inputs + i];
                    }
                }
            }
        }
        for (unsigned dot = 0; dot < dots; dot++) {
            memcpy(to + (x + dot) * fours * LANES, sums[dot], fours * sizeof(Four));
        }
    }
}

static void first_row(const float *from, float *to)
{
    sum_row(from, FIRST_INPUTS, weights, added, to, NUMBERS / LANES, DOTS_AT_ONCE);
}

static void inner_row(const float *from, unsigned layer, float *to)
{
    enum { BEFORE = 9 * FIRST_INPUTS * NUMBERS, EACH = 9 * NUMBERS * NUMBERS };

    sum_row(from, NUMBERS, weights + BEFORE + (layer - 1) * EACH, added + layer * NUMBERS, to, NUMBERS / LANES,
            DOTS_AT_ONCE);
}

static void last_row(const float *from, float *to)
{
    sum_row(from, NUMBERS, weights + NET_WEIGHTS - 9 * NUMBERS * LAST_NUMBERS, added + LAST_LAYER * NUMBERS, to,
            LAST_NUMBERS / LANES, LAST_DOTS_AT_ONCE);
}

static float *dots_of(float *layer, unsigned row, unsigned numbers)
{
    return layer + ((row + 1) * LINE + 1) * numbers;
}

/* The picture's rows from `top` on as the first layer has them, each number a part of white. */
static void put_in(Band *band, unsigned top, unsigned rows)
{
    for (unsigned row = 0; row < rows; row++) {
        float red[MOVIE_WIDTH], blue[MOVIE_WIDTH], *in = dots_of(band->in, row, FIRST_INPUTS);
        unsigned first, second;
        float part = movie_between(top + row, 2, COLOUR_HEIGHT, &first, &second);

        movie_enlarge_row(source->red[first], source->red[second], part, COLOUR_WIDTH, 2, red);
        movie_enlarge_row(source->blue[first], source->blue[second], part, COLOUR_WIDTH, 2, blue);
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            in[x * FIRST_INPUTS] = source->rough[top + row][x] / 255.0f;
            in[x * FIRST_INPUTS + 1] = source->bright[top + row][x] / 255.0f;
            in[x * FIRST_INPUTS + 2] = blue[x] / 255.0f;
            in[x * FIRST_INPUTS + 3] = red[x] / 255.0f;
        }
    }
    memset(band->in + (rows + 1) * LINE * FIRST_INPUTS, 0, LINE * FIRST_INPUTS * sizeof(float));
}

/* All seven layers. The row below the last is nothing, whatever a band with more rows left there. */
static void run_layers(Band *band, unsigned rows)
{
    float *layers[] = { band->first, band->even, band->odd };

    for (unsigned n = 0; n < 3; n++) {
        memset(layers[n] + (rows + 1) * LINE * NUMBERS, 0, LINE * NUMBERS * sizeof(float));
    }
    for (unsigned row = 0; row < rows; row++) {
        first_row(dots_of(band->in, row, FIRST_INPUTS), dots_of(band->first, row, NUMBERS));
    }
    for (unsigned layer = 1; layer < LAST_LAYER; layer++) {
        float *from = layer == 1 ? band->first : layer % 2 == 0 ? band->odd : band->even;
        float *into = layer % 2 == 0 ? band->even : band->odd;

        for (unsigned row = 0; row < rows; row++) {
            const float *first = dots_of(band->first, row, NUMBERS);
            float *to = dots_of(into, row, NUMBERS);

            inner_row(dots_of(from, row, NUMBERS), layer, to);
            for (unsigned n = 0; n < MOVIE_WIDTH * NUMBERS; n++) {
                to[n] = layer == ADDING_LAYER ? to[n] + first[n] : to[n] > 0.0f ? to[n] : 0.0f;
            }
        }
    }
    for (unsigned row = 0; row < rows; row++) {
        last_row(dots_of(band->odd, row, NUMBERS), band->made[row]);
    }
}

/* The colour at twice the picture's size: evenly enlarged, and what the net has of it. Its rows are the band's. */
static void make_colour(Band *band, unsigned top, unsigned rows)
{
    for (unsigned row = 0; row < 2 * rows; row++) {
        const float *made = band->made[row / 2] + NET_TIMES * NET_TIMES + row % 2 * 4;
        unsigned first, second;
        float part = movie_between(2 * top + row, NET_TIMES, COLOUR_HEIGHT, &first, &second);

        movie_enlarge_row(source->red[first], source->red[second], part, COLOUR_WIDTH, NET_TIMES, band->red[row]);
        movie_enlarge_row(source->blue[first], source->blue[second], part, COLOUR_WIDTH, NET_TIMES, band->blue[row]);
        for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
            for (unsigned half = 0; half < 2; half++) {
                band->blue[row][2 * x + half] += 255.0f * made[x * LAST_NUMBERS + 2 * half];
                band->red[row][2 * x + half] += 255.0f * made[x * LAST_NUMBERS + 2 * half + 1];
            }
        }
    }
}

/* A row of the large picture. `top` is the picture's row that is the band's first. */
static void make_row(const Band *band, unsigned top, unsigned row)
{
    float bright[MOVIE_NET_WIDTH], red[MOVIE_NET_WIDTH], blue[MOVIE_NET_WIDTH];
    const float *made = band->made[row / NET_TIMES - top] + row % NET_TIMES * NET_TIMES;
    unsigned first, second;
    float part = movie_between(row, 2, MOVIE_NET_HEIGHT / 2, &first, &second);

    for (unsigned x = 0; x < MOVIE_WIDTH; x++) {
        for (unsigned n = 0; n < NET_TIMES; n++) {
            bright[x * NET_TIMES + n] = 255.0f * made[x * LAST_NUMBERS + n];
        }
    }
    first -= 2 * top;
    second -= 2 * top;
    movie_enlarge_row(band->red[first], band->red[second], part, MOVIE_NET_WIDTH / 2, 2, red);
    movie_enlarge_row(band->blue[first], band->blue[second], part, MOVIE_NET_WIDTH / 2, 2, blue);
    movie_join_row(bright, red, blue, MOVIE_NET_WIDTH, texels + row * MOVIE_NET_WIDTH);
}

static void make_band(void *context, u32 number)
{
    static Band bands[BANDS];
    unsigned from = number * BAND, top = number == 0 ? 0 : from - BEYOND;
    unsigned rows = (number + 1 == BANDS ? PICTURE_HEIGHT : from + BAND + BEYOND) - top;

    (void)context;
    put_in(&bands[number], top, rows);
    run_layers(&bands[number], rows);
    make_colour(&bands[number], top, rows);
    for (unsigned row = NET_TIMES * from; row < NET_TIMES * (from + BAND); row++) {
        make_row(&bands[number], top, row);
    }
}

/* Adds of a table that part. */
static void mix_table(unsigned table, float part)
{
    const s16 *weight = net_weights[table];
    float *to = weights;

    for (unsigned layer = 0; layer < NET_LAYERS; layer++) {
        const float *step = net_steps[table] + layer * NUMBERS;
        unsigned inputs = layer == 0 ? FIRST_INPUTS : NUMBERS, numbers = layer == LAST_LAYER ? LAST_NUMBERS : NUMBERS;

        for (unsigned n = 0; n < 9 * inputs; n++) {
            for (unsigned number = 0; number < numbers; number++) {
                *to++ += part * step[number] * (float)*weight++;
            }
        }
    }
    for (unsigned n = 0; n < NET_SUMS; n++) {
        added[n] += part * net_added[table][n];
    }
}

/* The table of the frame's scene. Where the next scene does not begin with a cut, the two are mixed round there. */
static void choose_table(Movie movie, u32 number)
{
    enum { SCENES = sizeof net_scenes / sizeof net_scenes[0] };
    unsigned now = 0;
    float part = 1.0f;

    while (now + 1 < SCENES && (net_scenes[now + 1].movie < movie
                                || (net_scenes[now + 1].movie == movie && net_scenes[now + 1].from <= number))) {
        now++;
    }
    memset(weights, 0, sizeof weights);
    memset(added, 0, sizeof added);
    if (now + 1 < SCENES && net_scenes[now + 1].movie == movie && net_scenes[now + 1].turns
            && net_scenes[now + 1].from - number <= TURNING / 2) {
        part = 0.5f + (float)(net_scenes[now + 1].from - number) / (float)TURNING;
        mix_table(net_scenes[now + 1].table, 1.0f - part);
    } else if (net_scenes[now].turns && number - net_scenes[now].from < TURNING / 2) {
        part = 0.5f + (float)(number - net_scenes[now].from) / (float)TURNING;
        mix_table(net_scenes[now - 1].table, 1.0f - part);
    }
    mix_table(net_scenes[now].table, part);
}

void movie_net_begin(const MovieParts *parts, Movie movie, u32 number)
{
    movie_net_end();
    source = parts;
    choose_table(movie, number);
    in_work = nshvc_jobs_begin(make_band, NULL, BANDS);
}

const u32 *movie_net_end(void)
{
    nshvc_jobs_wait(in_work);
    in_work.id = 0;
    return texels;
}
