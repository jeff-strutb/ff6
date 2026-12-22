/* the_end_stars.c: the stars that fly past on the game's last screen. */
#include "data/world_rides_tables.h"
#include "menu/ending_scenes.h"

static EndingStar ending_stars[SPRITES];        /* star n is sprite n */
static u8 random_place;                 /* $0500: in random_table, for the next star */
static u8 moves;                        /* $053E: how often a quarter was moved */

enum { TILE_FAR = 0x1F, TILE_NEARER = 0x0F, TILE_NEAR = 0x0E, TILE_NEAREST = 0x0D };

/*
 * @routine E5:F98E EndingStarStart
 * WHAT IT DOES: Starts one star near the middle, with its place, its speed and its nearness taken at random: the first
 * number by a counter that goes up by one a star, each of the others at the place the one before it names. A fast star
 * that would come nearer slowly does so twice as fast, from half the nearness.
 */
static void EndingStarStart(EndingStar *star)
{
    enum { FAST = 4, SLOW_GROWTH = 7 };
    u8 across = random_table[random_place++];
    u8 down = random_table[across];

    *star = (EndingStar){
        .x = (across & 0x3F) + 0x60, .y = (down & 0x1F) + 0x60,
        .speed_x = across & 7, .speed_y = (down & 7) != 0 ? down & 7 : 1,
        .nearness = random_table[down] & 0x3F, .tile = TILE_FAR
    };
    star->growth = star->nearness % 16 != 0 ? star->nearness % 16 : 1;
    if ((star->speed_x | star->speed_y) >= FAST && star->growth < SLOW_GROWTH) {
        star->growth *= 2;
        star->nearness /= 2;
    }
}

void ending_stars_begin(void)
{
    random_place = 0;
    for (unsigned n = SPRITES; n-- > 0;) {
        EndingStarStart(&ending_stars[n]);
    }
    random_place = 0;
    moves = 0;
}

/*
 * @routine E5:FA16 EndingStarsRenew
 * WHAT IT DOES: Starts afresh every star that has left the screen, from the last to the first.
 */
void EndingStarsRenew(void)
{
    for (unsigned n = SPRITES; n-- > 0;) {
        if (ending_stars[n].gone) {
            EndingStarStart(&ending_stars[n]);
        }
    }
}

/* Half as fast again, rounded up. */
static u8 faster(u8 speed)
{
    return (u8)(speed + (speed + 1) / 2);
}

/* A star comes to be shown nearer, and is faster from there on. */
static void come_near(EndingStar *star, u8 stage, u8 tile)
{
    star->tile = tile;
    if (star->stage != stage) {
        star->stage = stage;
        star->speed_x = faster(star->speed_x);
        star->speed_y = faster(star->speed_y);
    }
}

/* Away from the middle, and nearer. */
static void move_star(EndingStar *star)
{
    enum { MIDDLE_X = SCREEN_WIDTH / 2, MIDDLE_Y = SCREEN_LINES / 2, NEAREST = 0xFF };

    star->x += star->x < MIDDLE_X ? -star->speed_x : star->speed_x;
    star->y += star->y < MIDDLE_Y ? -star->speed_y : star->speed_y;
    if (star->x < picture_first_column() || star->x > picture_last_column() || star->y < picture_first_line()
        || star->y > picture_last_line()) {
        star->gone = true;
        return;
    }
    star->nearness = star->nearness > NEAREST - star->growth ? NEAREST : (u8)(star->nearness + star->growth);
    if (star->nearness >= 0xF0) {
        come_near(star, 2, TILE_NEAREST);
    } else if (star->nearness >= 0xC0) {
        come_near(star, 1, TILE_NEAR);
    } else if (star->nearness >= 0x40) {
        star->tile = TILE_NEARER;
    }
}

void ending_stars_move(void)
{
    enum { QUARTER = SPRITES / 4 };
    unsigned first = moves++ % 4 * QUARTER;

    for (unsigned n = first; n < first + QUARTER; n++) {
        if (!ending_stars[n].gone) {
            move_star(&ending_stars[n]);
        }
    }
}

void ending_stars_show(void)
{
    for (unsigned n = 0; n < SPRITES; n++) {
        const EndingStar *star = &ending_stars[n];

        picture.sprites[n] = (Sprite){
            .x = star->x, .y = star->y, .tile = star->tile, .palette = 4, .priority = 3, .shown = !star->gone
        };
    }
}
