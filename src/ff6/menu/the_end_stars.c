/* The stars that fly past on the game's last screen: 128 sprites, four bytes of each table a star. */
#include "ff6.h"

/* Stars are counted 4, 8 and so on to $200, so every base stands one star before its table. */
enum {
    STAR_LAST = 0x200,
    STAR_SIZE = 4,
    STAR_GONE = 0x80,       /* in the speed across: it has left the screen */
    TILE_FAR = 0x1F,
    LOOK = 0x38             /* in front, palette 4 */
};

/*
 * @routine E5:F98E EndingStarStart
 * WHAT IT DOES: Starts one star of the last screen near the middle, with its place, its speed and
 * its nearness taken at random.
 * HOW: Three bytes of the random table: the first by a counter that goes up by one a star, each
 * of the others at the place the one before it names. From them: speed across 0 to 7, place across
 * $60 to $9F; speed down 1 to 7, place down $60 to $7F; nearness 0 to 63 and how fast it grows, 1
 * to 15. A star with a speed of 4 or more and a growth under 7 grows twice as fast from half the
 * nearness. The interrupt moves the star away from the middle, and shows a bigger tile the nearer
 * it is. The table is reached through words, whose high bytes $0501 and $0503 are taken as they
 * are: $0503 is never set here, so what the map left there picks the bytes.
 * WAITS: no.
 * Entry: the star, 4 to $200 in fours. Exit: nothing.
 */
void EndingStarStart(u16 star)
{
    u16 place = rd16(the_end_random_place);
    inc8(the_end_random_place);
    u8 number = rd8(random_table + place);
    wr8(the_end_random_number, number);
    u8 speed_x = number & 7;
    wr8(the_end_scratch, speed_x);
    wr8(the_end_star_speed_x + star, speed_x);
    wr8(the_end_star_x + star, (u8)((rd8(the_end_random_number) & 0x3F) + 0x60));

    place = rd16(the_end_random_number);
    number = rd8(random_table + place);
    wr8(the_end_random_number, number);
    u8 speed_y = number & 7;
    if (speed_y == 0) {
        speed_y = 1;
    }
    wr8(the_end_star_speed_y + star, speed_y);
    wr8(the_end_star_speeds, speed_y | rd8(the_end_scratch));
    wr8(the_end_star_y + star, (u8)((rd8(the_end_random_number) & 0x1F) + 0x60));

    place = rd16(the_end_random_number);
    u8 nearness = rd8(random_table + place) & 0x3F;
    wr8(the_end_star_nearness + star, nearness);
    u8 growth = nearness & 0x0F;
    if (growth == 0) {
        growth = 1;
    }
    wr8(the_end_star_growth + star, growth);

    if (rd8(the_end_star_speeds) >= 4) {
        growth = rd8(the_end_star_growth + star);
        if (growth < 7) {
            wr8(the_end_star_growth + star, (u8)(growth << 1));
            wr8(the_end_star_nearness + star, rd8(the_end_star_nearness + star) >> 1);
        }
    }

    wr8(the_end_star_tile + star, TILE_FAR);
    wr8(the_end_star_look + star, LOOK);
    wr8(the_end_star_stage + star, 0);
}

/*
 * @routine E5:FA16 EndingStarsRenew
 * WHAT IT DOES: Starts afresh every star of the last screen that has left it.
 * HOW: Goes through the 128 stars from the last to the first; the interrupt puts $FF in the speed
 * across of one that is gone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingStarsRenew(void)
{
    for (u16 star = STAR_LAST; star != 0; star -= STAR_SIZE) {
        if (rd8(the_end_star_speed_x + star) & STAR_GONE) {
            EndingStarStart(star);
        }
    }
}
