/* The airship seen while it leaves the ground, comes down, and passes from one view to the other. */
#include "system/game.h"
#include "world/world_flight.h"

enum { ABOVE_SCREEN = -8, FASTER = 0x20, FROM_ABOVE_X = 0x75, FROM_BEHIND_X = 0x80 };

WorldAirshipLift world_airship_lift;

/* How far up it goes to be out of the picture, which can reach higher than the original's screen. */
static int out_of_picture(void)
{
    return ABOVE_SCREEN - view.margin_rows;
}

/* A place on the way from the top of the picture down to where it stands in the end. */
static int on_way_down(int y, int stands)
{
    return y - view.margin_rows * (stands - y) / stands;
}

/* The airship as this world has it from above: its still picture, and how much further on its second is. */
typedef struct AboveView { u8 shape, to_second; } AboveView;

static AboveView view_from_above(void)
{
    return game.map != WORLD_OF_BALANCE ? (AboveView){ 0x64, 2 } : (AboveView){ 0x47, 6 };
}

static void show_from_above(int y)
{
    AboveView view = view_from_above();

    world_pictures[0] = (WorldPicture){
        .shape = (u8)(view.shape + (world_airship_lift.second ? view.to_second : 0)), .x = FROM_ABOVE_X, .y = (s16)y
    };
}

static void show_from_behind(int y)
{
    enum { FIRST = 1 };

    world_pictures[0] = (WorldPicture){
        .shape = (u8)(FIRST + world_airship_lift.second), .x = FROM_BEHIND_X, .y = (s16)y
    };
}

/* From behind the two pictures take turns every five frames. */
static void beat_from_behind(void)
{
    enum { FRAMES = 5 };

    world_airship_lift.frames_left--;
    if (world_airship_lift.frames_left == 0) {
        world_airship_lift.second = !world_airship_lift.second;
        world_airship_lift.frames_left = FRAMES;
    }
}

/*
 * @routine EE:4BBA WorldPictureAirshipRise
 * WHAT IT DOES: Shows the airship starting its propellers and rising straight up off the screen.
 * HOW: The two pictures take turns, each time a frame sooner. Only when they change every frame does it rise, faster
 * and faster, until it is above the screen.
 */
void WorldPictureAirshipRise(void)
{
    WorldAirshipLift *lift = &world_airship_lift;

    lift->frames_left--;
    if (lift->frames_left == 0) {
        lift->second = !lift->second;
        if (lift->frames_each > 1) {
            lift->frames_each--;
        }
        lift->frames_left = lift->frames_each;
    }

    if (lift->frames_each <= 1) {
        lift->y -= lift->speed / 256;
        lift->speed += FASTER;
        if (lift->y < out_of_picture()) {
            lift->y = (s16)out_of_picture();
        }
    }
    show_from_above(lift->y);
}

/*
 * @routine EE:4C5B WorldPictureAirshipDropIn
 * WHAT IT DOES: Shows the airship from behind coming down from the top to the middle of the screen, slower and
 * slower, where the routine for flight takes over.
 */
void WorldPictureAirshipDropIn(void)
{
    enum { MIDDLE = 0x80 };
    WorldAirshipLift *lift = &world_airship_lift;

    beat_from_behind();
    lift->speed -= FASTER;
    lift->y += lift->speed / 256;
    if (lift->y >= MIDDLE) {
        world_picture_routine = WORLD_PICTURE_AIRSHIP;
        show_from_behind(MIDDLE);
    } else {
        show_from_behind(on_way_down(lift->y, MIDDLE));
    }
}

/*
 * @routine EE:4CC2 WorldPictureAirshipLiftOut
 * WHAT IT DOES: Shows the airship from behind rising off the top of the screen, after which the routine for landing
 * takes over.
 * HOW: In the last frame it is above the screen.
 */
void WorldPictureAirshipLiftOut(void)
{
    enum { LANDING_SPEED = 0x640 };
    WorldAirshipLift *lift = &world_airship_lift;

    beat_from_behind();
    lift->y -= lift->speed / 256;
    lift->speed += FASTER;
    if (lift->y < out_of_picture()) {
        lift->y = (s16)out_of_picture();
        lift->land_y = ABOVE_SCREEN * 256;
        lift->speed = LANDING_SPEED;
        world_picture_routine = WORLD_PICTURE_AIRSHIP_LAND;
    }
    show_from_behind(lift->y);
}

/*
 * @routine EE:4D34 WorldPictureAirshipLand
 * WHAT IT DOES: Shows the airship coming down on the map from above, its propellers running down, after which the
 * routine for the party on foot takes over.
 * HOW: It comes down slower and slower. The two pictures take turns a frame later each time, and in the end only the
 * first is shown.
 */
void WorldPictureAirshipLand(void)
{
    enum { GROUND = 0x7800, SLOWER = 8, SLOWEST = 0x10, STANDS_STILL = 15, ALL_OVER = 17, LONGEST = 19 };
    WorldAirshipLift *lift = &world_airship_lift;

    lift->frames_left--;
    if (lift->frames_left == 0) {
        lift->second = !lift->second && lift->frames_each < STANDS_STILL;
        if (lift->frames_each < LONGEST) {
            lift->frames_each++;
        }
        lift->frames_left = lift->frames_each;
    }

    if (lift->speed >= SLOWEST) {
        lift->speed -= SLOWER;
        lift->land_y += (s16)lift->speed;
    }
    show_from_above(on_way_down((lift->land_y < GROUND ? lift->land_y : GROUND) >> 8, GROUND >> 8));
    if (lift->frames_each == ALL_OVER) {
        world_picture_routine = WORLD_PICTURE_ON_FOOT;
    }
}
