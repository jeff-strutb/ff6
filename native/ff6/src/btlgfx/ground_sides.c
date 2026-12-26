/* ground_sides.c: what some backgrounds have beside the original's screen in a wide picture.
 *
 * As in a mirror, or over again, they would show a thing twice that is there once: a second cave, tower, tree or empty
 * picture frame, or a house that comes to a point. So each of them goes on as the place that it is, laid from its own
 * tiles: a row of houses with more houses, a slanting wall down past the picture's foot, a cliff with more rock.
 *
 * It is laid in bands of rows. A band says for each cell, counted outward from the edge, which of the background's
 * columns it is like. The rocks' columns are chosen by how well their edges fit together.
 */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_enemies.h"

enum { SIDE = BACKGROUND_SIDE, OWN_ROWS = GROUND_ROWS / 8 };

/* The backgrounds by their numbers. */
enum {
    STREET = 4, WASTE = 5, TOWN_BY_NIGHT = 8, CLIFFS = 11, RIVER = 13, CAMP = 14, TOWN_BY_DAY = 19, BONES_AND_SKY = 22,
    GALLERY = 26, HOUSES = 30, HALL = 32, ARCADE = 38, RUINS = 39, BONES = 40,
    STREET_BY_DAY = 43, BOARDS = 45, SNAKES = 55
};

enum { LEFT, RIGHT, OWN = 127 };        /* OWN: a cell that another band has, or that is as in a mirror */
#define T(column) (~(column))           /* turned round */

/* Rows `first` up to `end` at one side. They are like the rows `down` further down in the background. */
typedef struct Band {
    u8 background, side, first, end;
    s8 down, columns[GROUND_SIDE_CELLS];
} Band;

/* Where two bands have a cell the first counts. */
static const Band bands[] = {
    /* The street of the town, by night and by day: the wall steps back at the left of the pillar as it does at its
       right. */
    { STREET, LEFT, 0, 9, 0,
      { T(10), T(11), T(12), T(13), T(14), T(15), T(16), T(17), T(18), T(19), T(20), T(21), T(22), T(23), T(24),
        T(25) } },
    { STREET, LEFT, 9, 19, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    /* The waste: hills and ground without the trees and the stones. */
    { WASTE, LEFT, 7, 9, 0, { T(15), 10, T(9), 12, 13, 17, 14, 11, T(19), 16, 20, 21, 18, 22, 10, T(9) } },
    { WASTE, LEFT, 9, 14, 0, { T(1), 2, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), T(2) } },
    { WASTE, LEFT, 14, 17, -3, { T(1), 2, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), T(2) } },
    { WASTE, LEFT, 17, 19, -6, { OWN, OWN, OWN, OWN, OWN, 0, T(1), 0, T(1), 0, T(1), 0, T(1), 0, T(1), T(2) } },
    { WASTE, RIGHT, 7, 9, 0, { 10, 9, 12, 13, T(11), 19, 14, 16, 15, T(17), 18, T(20), T(21), T(10), 9, 12 } },
    { WASTE, RIGHT, 12, 14, 0, { 24, T(25), T(20), 22, 19, T(18), 21, 20, 24, T(25), 27, 28, 26, 24, T(25), 23 } },
    { WASTE, RIGHT, 14, 17, 0, { 29, 30, 29, 30, 29, 30, 29, 30, 29, 30, T(31), T(29), T(31), T(29), 30, 31 } },
    /* The town in the snow, by night: the dark wall goes on at the left, the front of the houses at the right. */
    { TOWN_BY_NIGHT, LEFT, 0, 9, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { TOWN_BY_NIGHT, LEFT, 9, 12, -6, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { TOWN_BY_NIGHT, LEFT, 12, 13, -2, { 1, 2, T(1), T(2), 1, 2, T(1), T(2), 1, 2, T(1), T(2), 1, 2, T(1), T(2) } },
    { TOWN_BY_NIGHT, LEFT, 13, 19, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { TOWN_BY_NIGHT, RIGHT, 3, 4, 4, { 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, 16 } },
    { TOWN_BY_NIGHT, RIGHT, 4, 7, -4, { 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, 16 } },
    { TOWN_BY_NIGHT, RIGHT, 0, 9, 0, { 16, 17, 15, 16, 17, 15, 16, 17, 15, 16, 17, 15, 16, 17, 15, 16 } },
    { TOWN_BY_NIGHT, RIGHT, 9, 11, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
    { TOWN_BY_NIGHT, RIGHT, 11, 12, 1,
      { 31, 30, 31, T(30), 31, 30, 31, T(30), 31, 30, 31, T(30), 31, 30, 31, T(30) } },
    { TOWN_BY_NIGHT, RIGHT, 12, 16, 3, { 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31 } },
    { TOWN_BY_NIGHT, RIGHT, 16, 19, 0, { 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31 } },
    /* The same town by day. */
    { TOWN_BY_DAY, LEFT, 0, 9, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { TOWN_BY_DAY, LEFT, 9, 13, -6, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { TOWN_BY_DAY, LEFT, 13, 19, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { TOWN_BY_DAY, RIGHT, 3, 4, 4, { 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, 16 } },
    { TOWN_BY_DAY, RIGHT, 4, 7, -4, { 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, OWN, OWN, OWN, 16, 17, 15, 16 } },
    { TOWN_BY_DAY, RIGHT, 0, 9, 0, { 16, 17, 15, 16, 17, 15, 16, 17, 15, 16, 17, 15, 16, 17, 15, 16 } },
    { TOWN_BY_DAY, RIGHT, 9, 13, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
    { TOWN_BY_DAY, RIGHT, 13, 19, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    /* The two cliffs, and the grass without the stones at its end. */
    { CLIFFS, LEFT, 0, 8, 0, { T(3), T(4), 6, 2, 1, T(3), T(4), 6, 2, 1, T(3), T(4), 6, 2, 1, 0 } },
    { CLIFFS, LEFT, 8, 10, 0, { T(3), 6, T(7), 2, T(4), T(5), 7, T(6), T(1), 7, T(2), 5, 4, 3, T(6), 0 } },
    { CLIFFS, LEFT, 10, 17, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { CLIFFS, LEFT, 17, 19, 0,
      { T(0), T(1), T(2), T(3), OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { CLIFFS, LEFT, 17, 19, -7, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { CLIFFS, RIGHT, 0, 11, 0,
      { T(26), 28, 29, 30, T(25), T(24), T(22), T(27), T(26), 28, 29, 30, T(25), T(24), T(22), T(21) } },
    { CLIFFS, RIGHT, 11, 17, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    { CLIFFS, RIGHT, 17, 19, -6, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    /* The river: cliffs with more caves. The raft goes on to its other end, as in a mirror. */
    { RIVER, LEFT, 0, 7, 0,
      { T(1), T(21), T(25), T(26), 28, 29, 30, 31, 27, T(22), 23, T(20), T(2), 0, T(1), T(21) } },
    { RIVER, LEFT, 7, 19, 0, { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 } },
    { RIVER, RIGHT, 0, 7, 0, { 31, 31, 31, 31, 31, 31, 9, 18, 19, 20, 21, 22, 23, 24, 25, 26 } },
    /* The camp: the rampart without a second tower. */
    { CAMP, LEFT, 0, 4, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { CAMP, LEFT, 4, 12, 0, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 1, 2, 0, 1, 2, 3 } },
    { CAMP, LEFT, 12, 19, 0, { 5, 4, 3, 2, 1, 0, 5, 4, 3, 2, 1, 0, 5, 4, 3, 2 } },
    { CAMP, RIGHT, 5, 9, 0,
      { 26, 27, T(27), T(26), 26, 27, T(27), T(26), 26, 27, T(27), T(26), 26, 27, T(27), T(26) } },
    /* The cave of bones with a view of the sky, which is there once. */
    { BONES_AND_SKY, LEFT, 0, 10, 0,
      { 30, T(15), T(12), 29, T(25), 26, 22, 24, 16, 30, T(15), T(12), 29, T(25), T(26), T(22) } },
    { BONES_AND_SKY, LEFT, 10, 17, 0, { 0, 1, 2, T(0), T(2), 1, 0, T(1), 2, 0, 1, T(0), 2, T(1), 0, 1 } },
    { BONES_AND_SKY, LEFT, 17, 19, 0,
      { T(0), T(1), T(2), T(3), OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { BONES_AND_SKY, LEFT, 17, 19, -4, { 0, 1, 2, T(0), T(2), 1, 0, T(1), 2, 0, 1, T(0), 2, T(1), 0, 1 } },
    { BONES_AND_SKY, RIGHT, 0, 12, 0,
      { 26, 22, T(30), T(23), 25, T(27), 15, 12, T(29), T(24), 16, 31, 26, 22, T(30), T(23) } },
    { BONES_AND_SKY, RIGHT, 12, 19, 0,
      { T(21), 25, T(19), T(24), 26, 28, T(22), 31, T(21), 25, T(19), T(24), 26, 28, T(22), 31 } },
    /* The cave of bones. */
    { BONES, LEFT, 0, 8, 0,
      { T(5), T(6), T(7), T(8), T(9), T(10), T(3), T(4), T(5), T(6), T(7), T(8), T(9), T(10), T(3), T(4) } },
    { BONES, LEFT, 8, 10, 0, { 1, 14, 16, T(2), 3, 17, T(19), 15, T(20), 22, 24, T(26), T(0), 1, 14, 16 } },
    { BONES, LEFT, 10, 13, 4, { 0, 1, T(1), T(0), 1, 0, T(1), 1, 0, T(0), 1, T(1), 0, 1, T(0), 0 } },
    { BONES, LEFT, 13, 19, 0, { 0, 1, T(1), T(0), 1, 0, T(1), 1, 0, T(0), 1, T(1), 0, 1, T(0), 0 } },
    { BONES, RIGHT, 0, 12, 0, { T(30), 15, 27, T(25), T(24), 26, 22, 23, T(28), 16, 31, T(30), 15, 27, T(24), 29 } },
    { BONES, RIGHT, 12, 19, 0, { T(27), 19, 28, 15, T(12), 16, T(22), 10, 24, T(20), 31, T(27), 19, 28, T(30), 11 } },
    /* The gallery: the wall of the bastion, down which the stairs go out of sight, and more of the hall's back wall. */
    { GALLERY, LEFT, 0, 1, 0, { 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 0, 1, 1, { OWN, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 5, 8, -1, { 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 7, 8, -2, { OWN, OWN, OWN, 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { GALLERY, LEFT, 0, 2, 3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { GALLERY, LEFT, 2, 6, 0, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { GALLERY, LEFT, 6, 8, -3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { GALLERY, LEFT, 8, 19, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { GALLERY, RIGHT, 0, 8, 0, { 29, 30, 31, 23, 24, 25, 26, 27, 28, 29, 30, 31, 29, 30, 31, 23 } },
    { GALLERY, RIGHT, 8, 19, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    /* The same gallery over the snakes. The claw at the edge gets its other half. */
    { SNAKES, LEFT, 0, 1, 0, { 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 0, 1, 1, { OWN, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 4, 7, -1, { 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 6, 7, -2, { OWN, OWN, OWN, 2, 1, 0, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN, OWN } },
    { SNAKES, LEFT, 0, 2, 2, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { SNAKES, LEFT, 2, 5, 0, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { SNAKES, LEFT, 5, 7, -3, { T(1), 0, 2, T(0), 1, T(2), 0, T(1), 2, 0, T(2), 1, T(0), 2, T(1), 0 } },
    { SNAKES, LEFT, 7, 19, 0,
      { 1, T(25), 19, T(7), T(8), 26, T(20), T(21), T(22), T(23), T(24), T(25), 19, T(7), 1, 0 } },
    { SNAKES, RIGHT, 0, 5, 0, { 29, 30, 31, 29, 30, 31, 23, 24, 25, 26, 27, 28, 29, 30, 31, 29 } },
    { SNAKES, RIGHT, 11, 19, 0, { 0, 1, 2, 3, 4, T(22), T(21), T(20), 26, T(8), T(7), 19, T(25), T(6), T(5), 23 } },
    /* The houses by the wood: both fronts go on, in the shadow of the grass. */
    { HOUSES, LEFT, 0, 9, 0, { 2, 1, 0, 2, 1, 0, 2, 1, 0, 2, 1, 0, 2, 1, 0, 2 } },
    { HOUSES, LEFT, 9, 19, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { HOUSES, RIGHT, 0, 9, 0, { 26, 27, 28, 29, 30, 31, 26, 27, 28, 29, 30, 31, 26, 27, 28, 29 } },
    { HOUSES, RIGHT, 9, 13, 0, { 24, 25, 26, 27, 28, 29, 30, 31, 24, 25, 26, 27, 28, 29, 30, 31 } },
    { HOUSES, RIGHT, 13, 19, 0, { 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31 } },
    /* The hall: the slanting wall goes on without a second picture, the row of pillars and windows at the right. */
    { HALL, RIGHT, 0, 8, 0, { 10, 11, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27 } },
    { HALL, RIGHT, 8, 19, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
    /* The ruins in the cave: the pillar and the rocks at the edges are made whole, and the arcade goes on. */
    { ARCADE, LEFT, 0, 11, 0, { 10, 9, 13, 12, 11, 10, 9, 13, 12, 11, 10, 9, 13, 12, 11, 10 } },
    { ARCADE, LEFT, 11, 19, 0, { OWN, OWN, OWN, 15, 14, 13, 12, 11, 10, 9, 15, 14, 13, 12, 11, 10 } },
    { ARCADE, RIGHT, 0, 11, 0, { T(31), T(30), T(29), 11, 12, 13, 9, 10, 11, 12, 13, 9, 10, 11, 12, 13 } },
    { ARCADE, RIGHT, 11, 19, 0, { OWN, OWN, OWN, OWN, 9, 10, 11, 12, 13, 14, 15, 9, 10, 11, 12, 13 } },
    /* The ruins: the rubble and the pipes without the two posts. */
    { RUINS, LEFT, 0, 3, 0, { 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0 } },
    { RUINS, LEFT, 3, 7, 0, { 1, T(11), 4, T(8), T(3), 9, T(1), 11, T(4), 8, T(2), T(3), 9, T(1), 11, T(4) } },
    { RUINS, LEFT, 7, 10, 0, { 1, 2, 3, 8, 9, 10, 1, 2, 8, 3, 9, 10, 8, 1, 2, 3 } },
    { RUINS, LEFT, 10, 13, 0, { 1, 2, 3, 7, 8, 4, 9, 10, 11, 0, 1, 2, 3, 7, 8, 0 } },
    { RUINS, LEFT, 13, 19, 0, { 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 } },
    { RUINS, RIGHT, 0, 12, 0,
      { T(27), 29, T(30), 28, T(25), 31, T(27), 29, T(30), 28, T(25), 31, T(27), 29, 30, T(28) } },
    { RUINS, RIGHT, 12, 19, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    /* The planks: more of them in another order; the boards of the floor go on slanting (boards_to_left). */
    { BOARDS, LEFT, 0, 1, 0, { 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16 } },
    { BOARDS, LEFT, 1, 11, 0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { BOARDS, RIGHT, 0, 1, 0, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 } },
    { BOARDS, RIGHT, 1, 11, 0, { 20, 21, 14, 15, 16, 17, 22, 23, 18, 19, 28, 29, 20, 21, 24, 25 } },
    { BOARDS, RIGHT, 11, 19, 0, { 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } },
};

/* The cell of the background that one beside it is like. */
typedef struct Source { int row, column; bool turned; } Source;

/* A floor goes on past the background's last column with its last half again. */
static int column_of_floor(int column)
{
    return column < SIDE ? column : SIDE / 2 + column % (SIDE / 2);
}

/* The hall's slanting wall and the floor before it go down one row to a column. What is on their line is like the end
   of it in the picture, and all above it is the wall's paper, two rows of which come again and again. */
static Source hall_to_left(int row, int past)
{
    enum { PAPER = 12, LINE_FIRST = 15, LAST_WHOLE = 17 };
    int line = row - 1 - past;

    if (row < OWN_ROWS - 1 || line < LINE_FIRST) {
        return (Source){ row < PAPER ? row : PAPER + row % 2, 0, false };
    }
    if (line < LAST_WHOLE) {
        return (Source){ line, 0, false };
    }
    return (Source){ LAST_WHOLE, column_of_floor(line - LAST_WHOLE), false };
}

/* The boards of a floor go down one row to two columns, and the dark at their end with them. */
static Source boards_to_left(int row, int past)
{
    int rows = past / 2 + 1, least = row - (OWN_ROWS - 1);

    rows = rows < least ? least : rows;
    return (Source){ row - rows, column_of_floor(2 * rows - 1 - past), false };
}

static bool find_source(u8 background, bool right, int row, int past, Source *source)
{
    enum { FLOOR_FIRST = 11, BOARD_ROWS = 4 };

    if (background == STREET_BY_DAY) {
        background = STREET;
    }
    if (background == HALL && !right) {
        *source = hall_to_left(row, past);
        return true;
    }
    if (background == BOARDS && !right && row >= FLOOR_FIRST) {
        *source = boards_to_left(row, past);
        return true;
    }
    if (background == BOARDS && row >= OWN_ROWS) {
        row = OWN_ROWS - BOARD_ROWS + (row - OWN_ROWS) % BOARD_ROWS;
    }
    for (unsigned n = 0; n < COUNT(bands); n++) {
        const Band *band = &bands[n];
        int column;

        if (band->background != background || (band->side == RIGHT) != right || row < band->first || row >= band->end
            || band->columns[past] == OWN) {
            continue;
        }
        column = band->columns[past];
        *source = (Source){ row + band->down, column < 0 ? ~column : column, column < 0 };
        return true;
    }
    return false;
}

/* The cell `past` cells beside a background, at its left or at its right, in one of its rows or in one that is laid
   below them. False where it has none of its own. */
bool ground_side_cell(u8 number, bool next, bool right, int row, unsigned past, Cell *cell)
{
    const BattleBackground *background = &battle_backgrounds[number];
    Source from;

    if (row < 0 || past >= GROUND_SIDE_CELLS || !find_source(number, right, row, (int)past, &from)) {
        return false;
    }
    *cell = background_maps[background->maps[0]][from.row * SIDE + from.column];
    if (from.turned) {
        cell->hflip = !cell->hflip;
    }
    *cell = ground_cell(background, *cell, next);
    return true;
}
