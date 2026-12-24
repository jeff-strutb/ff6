/* The sky and the horizon, which lean with the picture of the world map. */
#include "world/world_flight.h"
#include "world/world_ground.h"

#include <string.h>

/* The haze's columns are counted from the first on the screen; there are more before it and after the last. */
enum { HAZE_LEFT = 8, HAZE_APART = 16 };
#define COLUMNS_BEFORE(margin) (((margin) + HAZE_LEFT + HAZE_APART - 1) / HAZE_APART)

static Sprite side_haze[2 * COLUMNS_BEFORE(MARGIN_MOST) * WORLD_HAZE_ROWS];
u32 world_side_haze_count;
static Sprite side_haze_shown[COUNT(side_haze)];

enum { SLOPE_PLACES = 32 };             /* across the screen */

/*
 * @routine EE:073D WorldBuildSlopeTable
 * WHAT IT DOES: The slanting line with which the horizon leans when the airship turns: how far the line has gone down
 * at a place across, whichever way it leans. Places are 8 dots, from 0 to 31 on the screen; the line goes on beside it.
 * HOW: The original drew the 31 slopes into a table, by adding up an error. Here a line's place is worked out: it goes
 * down by the lean over the screen's width. On its lower side it goes level where it would be further down than the
 * steepest slope goes, as the haze that covers the edge of the ground reaches no further.
 */
static int slope_down(int lean, int place)
{
    enum { LOWEST = 31 };
    int size = lean < 0 ? -lean : lean;
    int gone = size * (place + 1);
    int down = gone >= 0 ? gone / SLOPE_PLACES : -((SLOPE_PLACES - 1 - gone) / SLOPE_PLACES);

    if (lean > 0) {
        return down < size - LOWEST ? size - LOWEST : down;
    }
    return down > LOWEST ? LOWEST : down;
}

/*
 * @routine EE:37B6 WorldSkyLeanLines
 * WHAT IT DOES: Gives every line of the sky its scroll across, so that the sky leans with the picture.
 * HOW: Eight lines at a time are shifted by the height of the slope at the next of its places, to one side or the
 * other.
 */
void WorldSkyLeanLines(void)
{
    enum { LINES_A_PLACE = 8 };
    s32 *scroll = picture_lines_tall(NSHVC_LINE_SCROLL_X + LAYER_2);
    int sky_lines = SCREEN_LINES - world_view.ground.lines;

    for (int line = picture_first_line(); line < sky_lines; line++) {
        int place = line < 0 ? (line + 1) / LINES_A_PLACE - 1 : line / LINES_A_PLACE;
        int down = slope_down(world_view.lean, place);

        scroll[line] = world_view.backdrop_x + (world_view.lean > 0 ? -down : down);
    }
}

/* What a piece of the haze lies on. */
typedef enum { PIECE_LEVEL, PIECE_RISES, PIECE_FALLS } PieceKind;

static int columns_before(void)
{
    return COLUMNS_BEFORE(view.margin);
}

/* As many at each side. */
static void make_side_haze(void)
{
    world_side_haze_count = 2u * (u32)columns_before() * WORLD_HAZE_ROWS;
}

static Sprite *haze(unsigned row, int column)
{
    int beside = column < 0 ? column + columns_before() : column - WORLD_HAZE_COLUMNS + columns_before();

    if (column >= 0 && column < WORLD_HAZE_COLUMNS) {
        return &world_sprites[WORLD_SPRITE_HAZE + (int)row * WORLD_HAZE_COLUMNS + column];
    }
    return &side_haze[beside * WORLD_HAZE_ROWS + (int)row];
}

/* What was made for the next frame is shown together with the sprites of the screen, and not before them. */
void world_side_haze_show(void)
{
    memcpy(side_haze_shown, side_haze, world_side_haze_count * sizeof *side_haze);
    picture.side_sprites = side_haze_shown;
    picture.side_sprite_count = world_side_haze_count;
}

/* A sprite of the screen keeps the size its place was given: scenes use some of them for pictures.

   The five sprites of a column, 16 dots apart from line `y` down. Rows go round from below the screen to above it. The
   two upper rows have a palette and a priority of their own. */
static void place_column(int column, u8 y, PieceKind kind)
{
    enum { UPPER_ROWS = 2, UPPER_COLOURS = 3, LOWER_COLOURS = 4 };
    static const u8 level_tiles[WORLD_HAZE_ROWS] = { 0x00, 0x04, 0x08, 0x0C, 0x20 };

    for (unsigned row = 0; row < WORLD_HAZE_ROWS; row++) {
        Sprite *sprite = haze(row, column);
        bool on_screen = column >= 0 && column < WORLD_HAZE_COLUMNS;

        *sprite = (Sprite){
            .x = (s16)(HAZE_LEFT + column * HAZE_APART), .y = world_sprite_row((u8)(y + row * HAZE_APART)),
            .tile = (u16)(level_tiles[row] + kind), .palette = row < UPPER_ROWS ? UPPER_COLOURS : LOWER_COLOURS,
            .priority = row < UPPER_ROWS ? 1 : 0, .large = !on_screen || sprite->large,
            .shown = true
        };
    }
}

/*
 * @routine EE:3888 WorldHorizonLeanSprites
 * WHAT IT DOES: Sets the heights and the tiles of the haze along the horizon, so that it follows it when it leans.
 * HOW: The slope is followed two places for each sprite. A change of its height at the first of them takes the sloping
 * tile. Going up, when the lean is above 0, a sprite stands where the line is before that change; going down, after it.
 */
void WorldHorizonLeanSprites(void)
{
    enum { TOP_FROM_FOOT = 192 };
    int lean = world_view.lean;
    int top = TOP_FROM_FOOT - world_view.ground.lines;

    make_side_haze();
    for (int column = -columns_before(); column < WORLD_HAZE_COLUMNS + columns_before(); column++) {
        int before = slope_down(lean, column * 2), after = slope_down(lean, column * 2 + 1);

        place_column(column, (u8)(lean > 0 ? top + lean - before : top + after),
                     before == after ? PIECE_LEVEL : lean > 0 ? PIECE_RISES : PIECE_FALLS);
    }
}

/* The lean and the scroll down that the sky was given last. */
static struct { int lean, scroll; } sky_shown;

static s16 sky_column_scroll(int column)
{
    int down = slope_down(sky_shown.lean, column);

    return (s16)(sky_shown.scroll + (sky_shown.lean > 0 ? down : -down));
}

/*
 * @routine EE:39FF WorldSkyLeanColumns
 * WHAT IT DOES: Gives the sky its scroll down, for each of its columns, so that it leans with the picture.
 * HOW: The sky is scrolled to the horizon, which lies HORIZON_IN_SKY lines from its picture's foot, and each column
 * further by the slope's height there.
 */
void WorldSkyLeanColumns(void)
{
    enum { HORIZON_IN_SKY = 100 };
    Layer *sky = &picture.layer[LAYER_2];

    sky->map = view.margin_rows > 0 ? &world_tall_sky_map : &world_sky_map;
    sky_shown.lean = world_view.lean;
    sky_shown.scroll = world_view.ground.lines - HORIZON_IN_SKY - (world_view.lean > 0 ? world_view.lean : 0);
    sky->scroll_y = (s16)sky_shown.scroll;
    sky->by_column = true;
    sky->side_scroll_y = sky_column_scroll;
    for (int column = 0; column < SCREEN_COLUMNS; column++) {
        sky->column_scroll_y[column] = sky_column_scroll(column);
    }
}
