/* The airship seen while it leaves the ground, comes down, and passes from one view to the other. */
#include "ff6.h"

/* Leaves in $5A the airship's still picture and in $5C the way to its second, for this world. */
static void pick_airship(void)
{
    if ((rd16(map_number_with_flags) & 0x01FF) != 0) {
        wr16(world_scratch_2, 0x64);
        wr16(world_scratch_3, 2);
    } else {
        wr16(world_scratch_2, 0x47);
        wr16(world_scratch_3, 6);
    }
}

/* In the views from behind the two pictures, 1 and 2, take turns every five frames. */
static void beat_from_behind(void)
{
    u16 left = (u16)(rd16(world_picture_records + 4) - 1);

    if (left == 0) {
        wr16(world_picture_records + 6, rd16(world_picture_records + 6) != 0 ? 0 : 1);
        left = 5;
    }
    wr16(world_picture_records + 4, left);
}

/* Gives the first picture its place and the number `first` plus what the beat adds. */
static void show_airship(u8 down, u8 across, u8 first)
{
    wr8(world_picture_list + 4, down);
    wr8(world_picture_list + 2, across);
    wr8(world_picture_list, (u8)(first + rd8(world_picture_records + 6)));
}

/*
 * @routine EE:4BBA WorldPictureAirshipRise
 * WHAT IT DOES: Shows the airship starting its propellers and rising straight up off the screen.
 * HOW: The two pictures take turns, each time a frame sooner, from $B668 frames down to one. Only
 * then does it rise: the speed $B662 grows by $20 / 256 of a line each frame, and its whole lines
 * are taken off the place $B660, which stops at 8 above the top.
 * WAITS: no.
 * Entry: $B660 to $B669 set up. Exit: nothing.
 */
void WorldPictureAirshipRise(void)
{
    enum { ABOVE_SCREEN = 0xFFF8 };
    u16 left, down;

    pick_airship();
    left = (u16)(rd16(world_picture_records + 4) - 1);
    if (left == 0) {
        u16 turn;

        wr16(world_picture_records + 6, rd16(world_picture_records + 6) != 0 ? 0 : rd16(world_scratch_3));
        turn = rd16(world_picture_records + 8);
        if (turn >= 2) {
            wr16(world_picture_records + 8, (u16)(turn - 1));
        }
        left = rd16(world_picture_records + 8);
    }
    wr16(world_picture_records + 4, left);

    if (rd16(world_picture_records + 8) >= 2) {
        down = rd16(world_picture_records);
    } else {
        wr16(world_scratch_1, rd16(world_picture_records + 3) & 0xFF);
        wr16(world_picture_records + 2, (u16)(rd16(world_picture_records + 2) + 0x20));
        down = rd16(world_picture_records);
        down = (u16)(down - rd16(world_scratch_1));
        wr16(world_picture_records, down);
        if ((s16)(u16)(down - ABOVE_SCREEN) < 0) {
            down = ABOVE_SCREEN;
            wr16(world_picture_records, down);
        }
    }
    show_airship(LO(down), 0x75, rd8(world_scratch_2));
}

/*
 * @routine EE:4C5B WorldPictureAirshipDropIn
 * WHAT IT DOES: Shows the airship from behind coming down from the top to the middle of the
 * screen, where the routine for flight takes over.
 * HOW: The speed $B662 falls by $20 / 256 of a line each frame and its whole lines are added to
 * the place $B660. At line $80 routine 1 is set; the place itself is not cut, only what is shown.
 * WAITS: no.
 * Entry: $B660 to $B667 set up. Exit: nothing.
 */
void WorldPictureAirshipDropIn(void)
{
    enum { MIDDLE = 0x80, IN_FLIGHT = 1 };
    u16 down;

    beat_from_behind();
    wr16(world_picture_records + 2, (u16)(rd16(world_picture_records + 2) - 0x20));
    wr16(world_scratch_1, rd16(world_picture_records + 3) & 0xFF);
    down = rd16(world_picture_records);
    down = (u16)(down + rd16(world_scratch_1));
    wr16(world_picture_records, down);
    if ((s16)(u16)(down - MIDDLE) >= 0) {
        wr16(world_picture_routines, IN_FLIGHT);
        down = MIDDLE;
    }
    show_airship(LO(down), 0x80, 1);
}

/*
 * @routine EE:4CC2 WorldPictureAirshipLiftOut
 * WHAT IT DOES: Shows the airship from behind rising off the top of the screen, after which the
 * routine for landing takes over.
 * HOW: The speed $B662 grows by $20 / 256 of a line each frame and its whole lines are taken off
 * the place $B660. Eight lines above the top routine 9 is set, with a first speed of $0640.
 * Original bug: in that last frame the low byte of the new speed is taken for the place down, so
 * the airship is put at line $40 once instead of above the screen.
 * WAITS: no.
 * Entry: $B660 to $B667 set up. Exit: nothing.
 */
void WorldPictureAirshipLiftOut(void)
{
    enum { ABOVE_SCREEN = 0xFFF8, LANDING = 9, LANDING_SPEED = 0x0640 };
    u16 down;
    u8 shown;

    beat_from_behind();
    wr16(world_scratch_1, rd16(world_picture_records + 3) & 0xFF);
    wr16(world_picture_records + 2, (u16)(rd16(world_picture_records + 2) + 0x20));
    down = rd16(world_picture_records);
    down = (u16)(down - rd16(world_scratch_1));
    wr16(world_picture_records, down);
    shown = LO(down);
    if ((s16)(u16)(down - ABOVE_SCREEN) < 0) {
        wr16(world_picture_records, ABOVE_SCREEN);
        wr16(world_picture_routines, LANDING);
        wr16(world_picture_records + 2, LANDING_SPEED);
        shown = LO(LANDING_SPEED);
    }
    show_airship(shown, 0x80, 1);
}

/*
 * @routine EE:4D34 WorldPictureAirshipLand
 * WHAT IT DOES: Shows the airship coming down on the map from above, its propellers running down,
 * after which the routine for the party on foot takes over.
 * HOW: The place $B660 is in 256ths of a line. The speed $B662 is added after it has lost 8, until
 * it is below 16; what is shown stops at line $78, the place itself is not cut. The two pictures
 * take turns a frame later each time, up to 19 frames, and from 15 on only the first is shown. At
 * 17 routine 3 is set.
 * WAITS: no.
 * Entry: $B660 to $B669 set up. Exit: nothing.
 */
void WorldPictureAirshipLand(void)
{
    enum { GROUND = 0x7800, ON_FOOT = 3 };
    u16 left, down;

    pick_airship();
    left = (u16)(rd16(world_picture_records + 4) - 1);
    if (left == 0) {
        u16 second = 0;
        u16 turn;

        if (rd16(world_picture_records + 6) == 0 && rd16(world_picture_records + 8) < 15) {
            second = rd16(world_scratch_3);
        }
        wr16(world_picture_records + 6, second);
        turn = rd16(world_picture_records + 8);
        if (turn < 19) {
            wr16(world_picture_records + 8, (u16)(turn + 1));
        }
        left = rd16(world_picture_records + 8);
    }
    wr16(world_picture_records + 4, left);

    if ((s16)(u16)(rd16(world_picture_records + 2) - 0x0010) < 0) {
        down = rd16(world_picture_records);
    } else {
        wr16(world_picture_records + 2, (u16)(rd16(world_picture_records + 2) - 8));
        down = rd16(world_picture_records + 2);
        down = (u16)(down + rd16(world_picture_records));
        wr16(world_picture_records, down);
        if ((s16)(u16)(down - GROUND) >= 0) {
            down = GROUND;
        }
    }
    show_airship(HI(down), 0x75, rd8(world_scratch_2));
    if (rd8(world_picture_records + 8) == 17) {
        wr8(world_picture_routines, ON_FOOT);
    }
}
