/* The sky and the horizon, which lean with the picture of the world map. */
#include "world/world_flight.h"

u8 world_slopes[WORLD_LEANS][WORLD_SLOPE_PLACES];

/* The slope of the present lean, whichever way it goes. For a level horizon, which has none, the first. */
static const u8 *present_slope(void)
{
    int size = world_view.lean < 0 ? -world_view.lean : world_view.lean;

    return world_slopes[size == 0 ? 0 : size - 1];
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
    s32 *scroll = picture_lines(NSHVC_LINE_SCROLL_X + LAYER_2);
    const u8 *slope = present_slope();
    int sky_lines = SCREEN_LINES - world_view.ground.lines;

    for (int line = 0; line < sky_lines; line++) {
        int shift = 0;

        if (world_view.lean > 0) {
            shift = -slope[line / LINES_A_PLACE];
        } else if (world_view.lean < 0) {
            shift = slope[line / LINES_A_PLACE];
        }
        scroll[line] = world_view.backdrop_x + shift;
    }
}

/* What a piece of the haze lies on. */
typedef enum { PIECE_LEVEL, PIECE_RISES, PIECE_FALLS } PieceKind;

static Sprite *haze(unsigned row, unsigned column)
{
    return &world_sprites[WORLD_SPRITE_HAZE + row * WORLD_HAZE_COLUMNS + column];
}

/* The column's five sprites, 16 lines apart from `y` down. Rows go round from below the screen to above it. */
static void set_heights(unsigned column, u8 y)
{
    enum { APART = 16 };

    for (unsigned row = 0; row < WORLD_HAZE_ROWS; row++) {
        haze(row, column)->y = world_sprite_row((u8)(y + row * APART));
        haze(row, column)->shown = true;
    }
}

static void set_tiles(unsigned column, PieceKind kind)
{
    static const u8 level_tiles[WORLD_HAZE_ROWS] = { 0x00, 0x04, 0x08, 0x0C, 0x20 };

    for (unsigned row = 0; row < WORLD_HAZE_ROWS; row++) {
        haze(row, column)->tile = (u16)(level_tiles[row] + kind);
    }
}

/*
 * @routine EE:3888 WorldHorizonLeanSprites
 * WHAT IT DOES: Sets the heights and the tiles of the haze along the horizon, so that it follows it when it leans.
 * HOW: The slope is followed two places for each sprite. A change of its height at the first of them takes the
 * sloping tile, and a change at either moves the sprites after it one line, up when the lean is above 0 and down when
 * it is below. Going up, the sprite's own height is set before its first change, going down after it.
 */
void WorldHorizonLeanSprites(void)
{
    enum { TOP_FROM_FOOT = 192 };
    const u8 *slope = present_slope();
    int line = TOP_FROM_FOOT - world_view.ground.lines;
    int step = world_view.lean > 0 ? -1 : 1;

    if (world_view.lean > 0) {
        line += world_view.lean;
    }
    for (unsigned column = 0; column < WORLD_HAZE_COLUMNS; column++) {
        bool first_changes = world_view.lean != 0 && slope[column * 2 + 1] != slope[column * 2];
        bool second_changes = world_view.lean != 0 && slope[column * 2 + 2] != slope[column * 2 + 1];

        if (step < 0) {
            set_heights(column, (u8)line);
        }
        if (first_changes) {
            line += step;
        }
        if (step > 0) {
            set_heights(column, (u8)line);
        }
        set_tiles(column, !first_changes ? PIECE_LEVEL : step < 0 ? PIECE_RISES : PIECE_FALLS);
        if (second_changes) {
            line += step;
        }
    }
}

/*
 * @routine EE:39FF WorldSkyLeanColumns
 * WHAT IT DOES: Gives the sky its scroll down, for each of its 32 columns, so that it leans with the picture.
 * HOW: The sky is scrolled to the horizon, which lies HORIZON_IN_SKY lines from its picture's foot, and each column
 * further by the slope's height there.
 */
void WorldSkyLeanColumns(void)
{
    enum { HORIZON_IN_SKY = 100 };
    Layer *sky = &picture.layer[LAYER_2];
    const u8 *slope = present_slope();
    int scroll = world_view.ground.lines - HORIZON_IN_SKY;

    if (world_view.lean > 0) {
        scroll -= world_view.lean;
    }
    sky->scroll_y = (s16)scroll;
    sky->by_column = true;
    for (unsigned column = 0; column < SCREEN_COLUMNS; column++) {
        int shift = 0;

        if (world_view.lean > 0) {
            shift = slope[column];
        } else if (world_view.lean < 0) {
            shift = -slope[column];
        }
        sky->column_scroll_y[column] = (s16)(scroll + shift);
    }
}
