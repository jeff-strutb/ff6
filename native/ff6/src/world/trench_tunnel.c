/* The Serpent Trench: the tunnel of rock that bends round the party as the current carries it. */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

#include <string.h>

enum {
    ROWS_BENT = 24,                     /* rows whose middle is worked out each turn */
    MIDDLE_ACROSS = 0x40,               /* the middle of the picture, in its own dots */
    MIDDLE_DOWN = 0x28,
    HORIZON_DOWN = 0x32,
    WHOLE_TURN = WORLD_WHOLE_TURN * 256 /* in 256ths of a degree */
};

TrenchRide trench;

/* The rows in view as they were listed, for what goes on beside their walls. */
static struct { s16 middle_x, middle_y; u8 shape, scale; } rows_listed[TRENCH_ROWS_DRAWN];

/* So many 256ths of a number, cut off towards 0. */
static int part_of(int number, u8 part)
{
    return number < 0 ? -(-number * part >> 8) : number * part >> 8;
}

/* Where the middle of each row stands down the screen. */
static void bend_down(void)
{
    unsigned row = trench.row;
    int middle = trench.depth[row] + MIDDLE_DOWN;
    int bent_before = trench.bend_down[row];

    for (unsigned left = ROWS_BENT; left != 0; left--) {
        int bend = trench.bend_down[row] - bent_before;

        trench.middle_y[row] = (s16)(part_of(HORIZON_DOWN - middle, trench_bend_scales[left]) - bend + middle);
        row = (row + 1) % TRENCH_RING;
        if (row % TRENCH_HALF == 0) {
            /* A new step of the course begins: its bends are counted from here on. */
            bent_before = trench.bend_down[row] - bend;
        }
    }
}

/* Where the middle of each row stands across the screen. Each row takes its own part of the bend where the party is. A
   bend above zero goes to the left. */
static void bend_across(void)
{
    int bend = trench.bend_across[trench.row];

    for (unsigned i = 0; i < ROWS_BENT; i++) {
        unsigned row = (trench.row + i) % TRENCH_RING;

        trench.middle_x[row] = (s16)(MIDDLE_ACROSS - bend * trench.bend_parts[i] / 256);
    }
}

/* One coordinate of a dot, drawn in towards the middle of its row. */
static s16 drawn_in(u8 coordinate, s16 middle, u8 scale)
{
    return (s16)(part_of((s8)(coordinate - middle), scale) + middle);
}

/* The dots of the rows in view, from the farthest to the nearest. */
static void list_dots(void)
{
    for (unsigned i = 0; i < TRENCH_ROWS_DRAWN; i++) {
        unsigned ahead = TRENCH_ROWS_DRAWN - i;
        unsigned row = (trench.row + ahead + 1) % TRENCH_RING;
        const TunnelDot *shape = trench_shapes[trench.shapes[row]];
        u8 scale = trench_row_scales[ahead];

        rows_listed[i].middle_x = trench.middle_x[row];
        rows_listed[i].middle_y = trench.middle_y[row];
        rows_listed[i].shape = trench.shapes[row];
        rows_listed[i].scale = scale;
        for (unsigned n = 0; n < TRENCH_ROW_DOTS; n++) {
            TunnelDot dot = shape[n];
            TunnelPlace place = { .picture = dot.picture };

            if (dot.x != 0 || dot.y != 0) {
                place.x = drawn_in(dot.x, trench.middle_x[row], scale);
                place.y = drawn_in(dot.y, trench.middle_y[row], scale);
            }
            trench.dots[i][n] = place;
        }
    }
}

/* The tunnel's two walls end at the edges of the original's screen. Beside them more of the same machines stand in a
   wider picture, column after column, each with the wall's pieces in another order. When the picture has turned they go
   on above and below as well, as far as its corners then need. */
void trench_walls_beside(unsigned row_listed, void (*put)(TunnelPlace piece, unsigned row_listed))
{
    enum { PIECES = 5, LEFT_FIRST = 0, RIGHT_FIRST = 17, PIECE = 16, WALL = PIECES * PIECE, HALF_TURN = 180 };
    enum { COLUMNS_A_DOT = 3, CORNERS = 110, WALL_FIRST = 32, WALL_LAST = 96 };     /* its pieces' places down */
    int middle_x = rows_listed[row_listed].middle_x, middle_y = rows_listed[row_listed].middle_y;
    u8 scale = rows_listed[row_listed].scale;
    int reach = (SCREEN_WIDTH / 2 + view.margin) / COLUMNS_A_DOT + PIECE;
    int sine = world_sine_table[(trench.angle >> 8) % HALF_TURN];
    int above = CORNERS * (sine < 0 ? -sine : sine) / 256;
    int most = above != 0 ? above / part_of(WALL, scale) + 1 : 0;

    if (view.margin == 0) {
        return;
    }
    for (unsigned n = 0; n < TRENCH_ROW_DOTS; n++) {
        TunnelDot dot = trench_shapes[rows_listed[row_listed].shape][n];
        bool right = dot.picture >= RIGHT_FIRST;
        int first = right ? RIGHT_FIRST : LEFT_FIRST;
        int piece = dot.picture - first;

        if ((dot.x == 0 && dot.y == 0) || piece >= PIECES) {
            continue;
        }
        for (int column = 0; ; column++) {
            int x = part_of(dot.x + (right ? PIECE : -PIECE) * column - middle_x, scale) + middle_x;

            if (x < MIDDLE_ACROSS - reach || x > MIDDLE_ACROSS + reach) {
                break;
            }
            for (int times = -most; times <= most; times++) {       /* the wall once more, so often further down */
                int y = dot.y + times * WALL;
                int past = y < WALL_FIRST ? WALL_FIRST - y : y - WALL_LAST;     /* above it or below it */

                if ((column == 0 && times == 0) || (times != 0 && part_of(past - PIECE, scale) >= above)) {
                    continue;
                }
                put((TunnelPlace){
                    .x = (s16)x, .y = (s16)(part_of(y - middle_y, scale) + middle_y),
                    .picture = (u8)(first + (piece + 2 * column) % PIECES)
                }, row_listed);
            }
        }
    }
}

/* The picture sways: its speed of turning grows one way or the other for a random time. The party goes twice as
   fast. */
static void sway(void)
{
    enum { WAY = 0x80, TIME = 0x3F, GROWS = 2 };

    trench.row = (trench.row + 1) % TRENCH_RING;
    if (trench.sway_left == 0) {
        u8 random = random_table[trench.sway_random++];

        trench.sways_back = (random & WAY) != 0;
        trench.sway_left = (u8)((random & TIME) + 1);
    }
    trench.sway_left--;
    trench.turn_speed += trench.sways_back ? -GROWS : GROWS;

    trench.angle += trench.turn_speed;
    if (trench.angle < 0) {
        trench.angle += WHOLE_TURN;
    } else if (trench.angle >= WHOLE_TURN) {
        trench.angle -= WHOLE_TURN;
    }
}

/* The turned picture. The original showed 192 lines of it, each dot 8/3 lines high, and the tunnel ends below them;
   here those fill the picture from top to foot. */
static void turn_picture(void)
{
    enum { TIMES = 3 * 192, QUARTER = 90, HALF = 180 };
    int lines = SCREEN_LINES + 2 * view.margin_rows;
    int angle = trench.angle >> 8;
    int sine = world_sine_table[angle % HALF];
    int cosine = world_cosine_table[angle % HALF];

    if (angle >= HALF) {
        sine = -sine;
    }
    if (angle >= QUARTER && angle < HALF + QUARTER) {
        cosine = -cosine;
    }
    picture.mode7.a = (s16)(TIMES * cosine / lines);
    picture.mode7.b = (s16)(TIMES * sine / lines);
    picture.mode7.c = (s16)(-TIMES * sine / lines);
    picture.mode7.d = (s16)(TIMES * cosine / lines);
}

/*
 * @routine EE:235B WorldTrenchDrawTunnel
 * WHAT IT DOES: A turn of the Serpent Trench: works out how the tunnel ahead bends, lists the dots its walls are made
 * of, turns the picture and moves one row on.
 * HOW: First the middle of 24 rows is worked out, down and across, each row taking a part of the bend by its
 * distance. Then 22 rows, the farthest first, each give the twelve dots of the shape the step names, drawn in towards
 * the middle of the row by its distance. If the story has the picture sway, it turns, and the party moves on by two
 * rows.
 */
void WorldTrenchDrawTunnel(void)
{
    bend_down();
    bend_across();
    list_dots();
    if (map_change.world_flags & WORLD_TRENCH_SWAYS) {
        sway();
    }
    turn_picture();
    trench.row = (trench.row + 1) % TRENCH_RING;
}

/*
 * @routine EE:25F5 WorldTrenchLoadStep
 * WHAT IT DOES: Reads the next step of the course: how 32 rows bend, how they look, and the order that is carried out
 * next.
 */
void WorldTrenchLoadStep(unsigned first_row)
{
    const TrenchStep *step = &trench_course[trench.step];
    const TrenchBendDown *down = &trench_bends_down[step->bend_down];

    memcpy(&trench.bend_down[first_row], down->bend, TRENCH_HALF);
    memcpy(&trench.depth[first_row], down->depth, TRENCH_HALF);
    memcpy(&trench.bend_across[first_row], trench_bends_across[step->bend_across], TRENCH_HALF);
    memcpy(&trench.shapes[first_row], trench_shape_lines[step->shapes], TRENCH_HALF);
    memcpy(trench.bend_parts, trench_bend_parts[step->bend_parts], TRENCH_HALF);
    trench.order = step->order;
    trench.step++;
}
