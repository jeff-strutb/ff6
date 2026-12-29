/* The haze along the horizon, with the plain sky above it: one gradient from the sky's first plain row down to where
   the haze over the ground has thinned out. It is drawn as bands of a few shades, one below the other, each of a colour
   of its own for every quarter of a line. A band goes across the picture in pieces, whose tiles have it at the slope at
   which the horizon leans, so that it leans smoothly too. */
#include "video/picture.h"
#include "video/shades.h"
#include "video/view.h"

#include <math.h>
#include <string.h>

enum { DOTS = 8, TEXELS = 8 };          /* a tile's dots each way, and a dot's texels each way */
enum { TILE_SIDE = DOTS * TEXELS, SET_ROW = 16 };       /* tiles from one row of a sprite's tiles to the next */

/* A piece is of so many tiles. The slope's tiles come first in a row of the set and the level ones after them. */
enum { PIECE_ACROSS = 8, PIECE_DOWN = 2, LEVEL_TILES = PIECE_ACROSS, SLOPES = 2 };

enum { BAND_LINES = 3, SHADES_A_LINE = 4, BAND_SHADES = BAND_LINES * SHADES_A_LINE };
enum { BAND_TEXELS = BAND_LINES * TEXELS, TEXELS_A_SHADE = TEXELS / SHADES_A_LINE };
enum { UNDER = 2 };                     /* so many rows of texels a band goes on under the one before it */

/* The haze's own lines, of which the upper ones hide the sky and the lower ones are added to the ground. */
enum { HAZE_LINES = HAZE_ROWS * 16, UPPER_LINES = HAZE_ROWS_OVER_SKY * 16, LOWER_LINES = HAZE_LINES - UPPER_LINES };
enum { SKY_LINES_MOST = 32 };           /* of plain sky above the haze */
enum { UPPER_BANDS_MOST = (SKY_LINES_MOST + UPPER_LINES + BAND_LINES - 1) / BAND_LINES };
enum { LOWER_BANDS = LOWER_LINES / BAND_LINES, BANDS_MOST = LOWER_BANDS + UPPER_BANDS_MOST };

/* The bands' palettes are past those the game has. */
enum { PALETTE_FIRST = 8, COLOURS_FIRST = 256, SPRITE_COLOURS = 128 };

/* What the haze is in this picture. Its first line is the one that the original's sprites begin with. */
typedef struct Gradient {
    int above;                          /* so many lines higher than that the first band begins */
    int upper_bands;
} Gradient;

static nshvc_tiles tiles;

/* ---- the colours ---- */

/* The colour of a row of the sky if it is the same all along, else false. */
static bool plain_row(const Layer *sky, int row, u16 *colour)
{
    int first = 0;

    if (row < 0 || row >= sky->map->height * DOTS) {
        return false;
    }
    for (int x = 0; x < sky->map->width * DOTS; x++) {
        const Cell *cell = &sky->map->cells[row / DOTS * sky->map->width + x / DOTS];
        int down = row % DOTS, across = x % DOTS;
        int dot = sky->tiles->tiles[cell->tile].dots[cell->vflip ? DOTS - 1 - down : down]
                                                    [cell->hflip ? DOTS - 1 - across : across];
        int number = cell->palette * 16 + dot;

        if (dot == 0 || (x > 0 && number != first)) {
            return false;
        }
        first = number;
    }
    *colour = picture.colours[first];
    return true;
}

/* The colours of the haze's lines, from its tiles. Where the first is see-through it is what the sky has there. */
static void haze_lines(u16 lines[HAZE_LINES])
{
    for (int line = 0; line < HAZE_LINES; line++) {
        const HazePiece *piece = &picture.haze.pieces[line / 16];
        const Tile *tile = &picture.sprite_tiles->tiles[piece->tile + line % 16 / DOTS * SET_ROW];
        u8 dot = tile->dots[line % DOTS][0];

        lines[line] = dot != 0 ? picture.colours[SPRITE_COLOURS + piece->palette * 16 + dot] : picture.colours[0];
    }
}

static void colours_send(int first_band, int bands, const u16 *lines, int count, int skipped, bool to_nothing)
{
    static float shade[SHADE_PARTS][SHADE_LINES_MOST * SHADES_A_LINE];
    float *shades[SHADE_PARTS] = { shade[0], shade[1], shade[2] };
    u32 colours[BANDS_MOST * 16] = { 0 };

    shades_between(lines, count, SHADES_A_LINE, to_nothing, shades);
    for (int i = 0; i < bands * BAND_SHADES; i++) {
        int from = i + skipped * SHADES_A_LINE, last = count * SHADES_A_LINE - 1;

        from = from > last ? last : from;
        colours[i / BAND_SHADES * 16 + 1 + i % BAND_SHADES] =
            shade_colour(shade[0][from], shade[1][from], shade[2][from]);
    }
    nshvc_palette_write_rgb(COLOURS_FIRST + (u32)first_band * 16, (u32)bands * 16, colours);
}

/* The sky's plain rows belong to the gradient. It begins in the middle of the first run of them that are the same,
   which looks like the row above in any case, and so the clouds are not touched where they lean by whole lines. */
static Gradient gradient_make(void)
{
    const Layer *sky = &picture.layer[LAYER_2];
    u16 haze[HAZE_LINES], upper[SKY_LINES_MOST + UPPER_LINES];
    int above = 0, first_run = 1, skipped;
    Gradient gradient;

    haze_lines(haze);
    if (sky->tiles != NULL && sky->map != NULL) {
        u16 colour;

        if (plain_row(sky, picture.haze.sky_row, &colour)) {
            haze[0] = colour;
        }
        while (above < SKY_LINES_MOST && plain_row(sky, picture.haze.sky_row - above - 1, &colour)) {
            above++;
            upper[SKY_LINES_MOST - above] = colour;
        }
    }
    memcpy(&upper[SKY_LINES_MOST], haze, UPPER_LINES * sizeof *haze);
    while (first_run < above && upper[SKY_LINES_MOST - above + first_run] == upper[SKY_LINES_MOST - above]) {
        first_run++;
    }
    skipped = above > 0 ? first_run / 2 : 0;
    gradient.above = above - skipped;
    gradient.upper_bands = (gradient.above + UPPER_LINES + BAND_LINES - 1) / BAND_LINES;
    colours_send(0, LOWER_BANDS, &haze[UPPER_LINES], LOWER_LINES, 0, true);
    colours_send(LOWER_BANDS, gradient.upper_bands, &upper[SKY_LINES_MOST - above], above + UPPER_LINES, skipped,
                 false);
    return gradient;
}

/* ---- the tiles ---- */

/* How many texels the slope goes down over a piece of `across` tiles. */
static float piece_slope(int size, int across)
{
    return (float)(size * across * DOTS * TEXELS) / SCREEN_WIDTH;
}

/* So many tiles across that the slope has room in a piece. */
static int piece_across(int size)
{
    int across = PIECE_ACROSS;

    while (across > 1 && piece_slope(size, across) > PIECE_DOWN * TILE_SIDE - BAND_TEXELS - UNDER) {
        across /= 2;
    }
    return across;
}

/* A band goes on under the one before it, so that nothing shows between the two: not at the corners of the slope's
   steps either, which cover only a part of a pixel. */
static void tiles_make(int lean, int across)
{
    static u8 texels[PIECE_DOWN * SET_ROW][TILE_SIDE][TILE_SIDE];
    static int made_lean;
    float slope = piece_slope(lean < 0 ? -lean : lean, across) / (float)(across * TILE_SIDE);

    if (tiles.id != 0 && made_lean == lean) {
        return;
    }
    memset(texels, 0, sizeof texels);
    for (int level = 0; level < SLOPES; level++) {
        for (int x = 0; x < PIECE_ACROSS * TILE_SIDE; x++) {
            float along = (float)(lean > 0 ? across * TILE_SIDE - x : x);
            int top = level || along < 0 ? 0 : (int)(slope * along + 0.5f);

            for (int y = 0; y < UNDER + BAND_TEXELS && top + y < PIECE_DOWN * TILE_SIDE; y++) {
                int tile = (top + y) / TILE_SIDE * SET_ROW + level * LEVEL_TILES + x / TILE_SIDE;

                texels[tile][(top + y) % TILE_SIDE][x % TILE_SIDE] =
                    (u8)(1 + (y < UNDER ? 0 : (y - UNDER) / TEXELS_A_SHADE));
            }
        }
    }
    if (tiles.id == 0) {
        tiles = nshvc_tiles_create(4, PIECE_DOWN * SET_ROW, TEXELS);
    }
    nshvc_tiles_write(tiles, 0, texels, PIECE_DOWN * SET_ROW, NSHVC_TILES_PACKED);
    made_lean = lean;
}

/* ---- the sprites ---- */

/* The place down of the haze's first line at column `x` of the screen, in lines, on the slope. */
static float slope_at(int x)
{
    enum { FROM = 4 };                  /* the middle of the original's steps */
    int size = picture.haze.lean < 0 ? -picture.haze.lean : picture.haze.lean;
    float down = (float)(size * (x - FROM)) / SCREEN_WIDTH;

    return (float)picture.haze.line + (picture.haze.lean > 0 ? (float)size - down : down);
}

/* The same with the slope's two ends. */
static float line_at(int x)
{
    int most = HAZE_LOWEST_OVER - picture.haze.over;
    float line = slope_at(x), highest = (float)(picture.haze.line - picture.haze.over);
    float lowest = (float)(picture.haze.line + (most < HAZE_LOWEST ? most : HAZE_LOWEST));

    return line < highest ? highest : line > lowest ? lowest : line;
}

static bool level_at(int x)
{
    return line_at(x) == line_at(x + DOTS);
}

/* All bands of one piece across. A sprite is seen one line below its place. The first band over the ground has no other
   before it, and begins at the horizon with the rows that the others have under the one before. */
static u32 bands_send(const Gradient *gradient, int x, int across, float line, bool level, nshvc_sprite *to)
{
    enum { PART = 256 };

    for (int band = 0; band < LOWER_BANDS + gradient->upper_bands; band++) {
        bool lower = band < LOWER_BANDS;
        int from = lower ? UPPER_LINES + band * BAND_LINES : (band - LOWER_BANDS) * BAND_LINES - gradient->above;
        int place = (int)floorf((line + (float)from) * PART) - (band == 0 ? 0 : UNDER * PART / TEXELS);
        int row = (int)floorf((float)place / PART);

        to[band] = (nshvc_sprite){
            .x = x + view.margin, .y = row - 1 + view.margin_rows, .y_sub = (s16)(place - row * PART),
            .width = (u8)across, .height = PIECE_DOWN, .tiles = tiles, .tile = level ? LEVEL_TILES : 0,
            .palette = (u32)(PALETTE_FIRST + band), .priority = lower ? 0 : 1
        };
    }
    return (u32)(LOWER_BANDS + gradient->upper_bands);
}

u32 haze_sprites_most(void)
{
    int columns = (SCREEN_WIDTH + 2 * view.margin) / DOTS + 2;

    return picture.haze.pieces == NULL || picture.sprite_tiles == NULL ? 0 : (u32)(columns * BANDS_MOST);
}

/* The bands over the ground come first: they decide where the haze that hides everything ends. */
u32 haze_draw(nshvc_sprite *to)
{
    int lean = picture.haze.lean, across = piece_across(lean < 0 ? -lean : lean);
    int end = SCREEN_WIDTH + view.margin;
    Gradient gradient;
    u32 count = 0;

    if (picture.haze.pieces == NULL) {
        return 0;
    }
    gradient = gradient_make();
    tiles_make(lean, across);
    for (int x = -(view.margin + DOTS - 1) / DOTS * DOTS, tiles_on; x < end; x += tiles_on * DOTS) {
        bool level = level_at(x);
        float slope = level || lean < 0 ? 0 : piece_slope(lean, across) / TEXELS;

        /* a piece ends where the slope does */
        for (tiles_on = 1; tiles_on < across && x + tiles_on * DOTS < end; tiles_on++) {
            if (level_at(x + tiles_on * DOTS) != level) {
                break;
            }
        }
        count += bands_send(&gradient, x, tiles_on, level ? line_at(x) : slope_at(x) - slope, level, &to[count]);
    }
    return count;
}
