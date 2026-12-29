/* The sky and the horizon, which lean with the picture of the world map. */
#include "world/world_flight.h"
#include "world/world_ground.h"

Haze world_haze;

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

/*
 * @routine EE:3888 WorldHorizonLeanSprites
 * WHAT IT DOES: Sets the height and the slope of the haze along the horizon, so that it follows it when it leans.
 * HOW: The original placed 75 sprites along the slope, with tiles that go up or down by a line in their middle, and
 * the haze went up by such steps. Here it is drawn along the slope itself.
 */
void WorldHorizonLeanSprites(void)
{
    enum { LINE_FROM_FOOT = 193, SKY_ROW = 94, UPPER_COLOURS = 3, LOWER_COLOURS = 4 };
    static const HazePiece pieces[HAZE_ROWS] = {
        { 0x00, UPPER_COLOURS }, { 0x04, UPPER_COLOURS },
        { 0x08, LOWER_COLOURS }, { 0x0C, LOWER_COLOURS }, { 0x20, LOWER_COLOURS }
    };

    world_haze = (Haze){
        .pieces = pieces, .line = (s16)(LINE_FROM_FOOT - world_view.ground.lines), .lean = world_view.lean,
        .over = (s16)world_view.ground.lines_over, .sky_row = SKY_ROW
    };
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
