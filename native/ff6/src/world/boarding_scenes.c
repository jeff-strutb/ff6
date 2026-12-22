/* The short scenes of the airship leaving the ground and coming down, and of getting off a chocobo. */
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { FROM_BEHIND_Y = 0x80 };          /* where the airship stands, seen from behind */

/* One frame of ground, horizon and sprites. As long as the horizon is on the screen the sky is above it; `horizon` is
   how far up it lies, which can be above the top. The ground's edge is the one that the last frame was drawn for. */
static void draw_view(u16 horizon)
{
    if (horizon < SCREEN_LINES) {
        picture.mode = 2;
        WorldGroundFromLine(SCREEN_LINES - world_view.ground.lines);
    } else {
        WorldGroundFromLine(0);
    }
    picture.math_subtract = false;
    picture.math_half = false;
    picture.math_layers = SHOW_1 | SHOW_2 | SHOW_BACKDROP;

    WorldSkyLeanColumns();
    WorldSkyLeanLines();
    world_view.ground.lines = world_view.ground_lines_level;
    WorldHorizonLeanSprites();
    WorldGroundPerspective();
    WorldPictureRoutinesRun();
    WorldPicturesDrawMap();
    WorldMoveSea();
}

/* The ground takes the lines up to the horizon, but never more than the screen has. */
static void set_ground_lines(u16 horizon)
{
    world_view.ground_lines_level = horizon < SCREEN_LINES ? horizon : SCREEN_LINES;
}

/* The view as it is seen from the ground. Gives the horizon, which lies above the top of the screen. */
static u16 view_from_ground(void)
{
    enum { HORIZON = 0xF2 };

    world_view.ground = (WorldGroundView){
        .lines = SCREEN_LINES, .scale = 0x9000, .distance_first = 0x8FFF, .distance_last = 0xFFFF
    };
    world_view.centre_y = 0x70;
    set_ground_lines(HORIZON);
    return HORIZON;
}

/* The view as it is seen from the air. Gives the horizon. */
static u16 view_from_air(void)
{
    enum { HORIZON = 0x92 };

    world_view.ground = (WorldGroundView){
        .lines = HORIZON, .scale = 0x3000, .distance_first = 0x1800, .distance_last = 0xFEFF
    };
    world_view.centre_y = 0xD0;
    set_ground_lines(HORIZON);
    return HORIZON;
}

/* The scene has been shown. */
static void scene_done(void)
{
    map_change.world_flags &= (u8)~WORLD_CHANGE_SHOWN;
}

/*
 * @routine EE:94D4 WorldAirshipLiftOff
 * WHAT IT DOES: The party on foot has gone on board: the airship starts its propellers, rises straight up out of the
 * picture, and the picture fades out.
 * HOW: Only the sprites move. Once the airship has come to a certain speed the screen begins to go dark, and the
 * scene ends when it is.
 */
Flow WorldAirshipLiftOff(void)
{
    enum { START, SEEN };
    enum { ON_THE_GROUND = 0x78, FIRST_BEAT = 10, DARKENS_AT_SPEED = 0x3C0 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        world_picture_routine = WORLD_PICTURE_AIRSHIP_RISE;
        world_airship_lift = (WorldAirshipLift){
            .y = ON_THE_GROUND, .speed = 0x100, .frames_left = 1, .frames_each = FIRST_BEAT
        };
        world_pictures[1].shape = WORLD_NO_SHAPE;
    } else {
        WorldBrightnessStepNow();
        if (world_brightness == 0) {
            return flow_done();
        }
    }
    WorldPictureRoutinesRun();
    WorldPicturesDrawCut();
    WorldMoveSea();
    if (world_airship_lift.speed == DARKENS_AT_SPEED) {
        world_brightness_wanted = 0;
    }
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:9543 WorldAirshipClimb
 * WHAT IT DOES: The start of a flight after the airship has lifted off: the view climbs from the ground into the air
 * while the airship, seen from behind, comes down into its place.
 * HOW: The view goes through the 32 rows of its table, one a frame. The steps are small at both ends and large in the
 * middle, so the movement eases in and out.
 */
Flow WorldAirshipClimb(void)
{
    enum { START, FRAME, SEEN };
    struct { u16 horizon; u8 row; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const WorldBoardingStep *row;

    if (step->at == START) {
        k->horizon = view_from_ground();
        world_picture_routine = WORLD_PICTURE_AIRSHIP_DROP_IN;
        world_airship_lift = (WorldAirshipLift){ .y = 0, .speed = 0x640, .frames_left = 1 };
        step->at = FRAME;
        return flow_wait();
    }
    if (step->at == SEEN) {
        WorldBrightnessStepNow();
        k->row++;
        if (k->row == WORLD_BOARDING_STEPS) {
            scene_done();
            return flow_done();
        }
    }

    draw_view(k->horizon);
    row = &boarding_view_steps[k->row];
    world_view.ground.scale -= row->scale;
    world_view.ground.distance_first -= row->distance_first;
    world_view.ground.distance_last -= row->distance_last;
    k->horizon -= row->ground_lines;
    set_ground_lines(k->horizon);
    world_view.centre_y += row->ground_lines;
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:9653 WorldAirshipDescend
 * WHAT IT DOES: The end of a flight: the view sinks to the ground, the airship rises out of the picture, and the
 * picture fades out.
 * HOW: The table of WorldAirshipClimb from its last row to its first, its steps added; after the first row the view
 * stays. The screen begins to go dark on the way, and the scene ends when it is. That the change is shown stays
 * noted, for the walking view's half of the scene.
 */
Flow WorldAirshipDescend(void)
{
    enum { START, FRAME, SEEN };
    enum { DARKENS_WITH_ROWS_LEFT = 16 };
    struct { u16 horizon; u8 rows_left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        WorldSmallMapHide();
        WorldSmallMapMarksHide();
        k->horizon = view_from_air();
        k->rows_left = WORLD_BOARDING_STEPS;
        world_picture_routine = WORLD_PICTURE_AIRSHIP_LIFT_OUT;
        world_airship_lift = (WorldAirshipLift){ .y = FROM_BEHIND_Y, .speed = 0x100, .frames_left = 1 };
        world_shadow_hide();
        step->at = FRAME;
        return flow_wait();
    }
    if (step->at == SEEN) {
        WorldBrightnessStepNow();
        if (k->rows_left == DARKENS_WITH_ROWS_LEFT) {
            world_brightness_wanted = 0;
        }
        if (world_brightness == 0) {
            return flow_done();
        }
    }

    draw_view(k->horizon);
    if (k->rows_left != 0) {
        const WorldBoardingStep *row = &boarding_view_steps[k->rows_left - 1];

        world_view.ground.scale += row->scale;
        world_view.ground.distance_first += row->distance_first;
        world_view.ground.distance_last += row->distance_last;
        k->horizon += row->ground_lines;
        set_ground_lines(k->horizon);
        world_view.centre_y -= row->centre_y;
        k->rows_left--;
    }
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:9776 WorldAirshipTouchDown
 * WHAT IT DOES: The start of walking after a flight: the airship comes down from above onto the map, and the party is
 * on foot.
 * HOW: It ends when the airship's own routine has handed over to that of the party on foot.
 */
Flow WorldAirshipTouchDown(void)
{
    enum { START, FRAME, SEEN };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == START) {
        view_from_ground();
        world_picture_routine = WORLD_PICTURE_AIRSHIP_LAND;
        world_airship_lift = (WorldAirshipLift){ .land_y = -0x260, .speed = 0x2C8, .frames_left = 1 };
        world_brightness_wanted = WORLD_FULL_LIGHT;
        step->at = FRAME;
        return flow_wait();
    }
    if (step->at == SEEN) {
        WorldBrightnessStepNow();
        if (world_picture_routine == WORLD_PICTURE_ON_FOOT) {
            scene_done();
            return flow_done();
        }
    }
    WorldGroundMatrixLevel();
    WorldPictureRoutinesRun();
    WorldPicturesDrawCut();
    WorldMoveSea();
    step->at = SEEN;
    return flow_wait();
}

/*
 * @routine EE:97FE WorldChocoboLeaves
 * WHAT IT DOES: The party gets off its chocobo: the leader jumps down to the left, and the chocobo runs away out of the
 * picture.
 * HOW: The view stays as it is. After a second the screen begins to go dark. The scene ends when the chocobo is gone,
 * whether the screen is dark or not.
 */
Flow WorldChocoboLeaves(void)
{
    enum { START, FRAME, SEEN };
    enum { DARKENS_AT = 60 };
    struct { u16 horizon; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == START) {
        k->horizon = view_from_air();
        world_picture_routine = WORLD_PICTURE_LEAP;
        world_leap = (WorldLeap){
            .mount_down = 0xB8, .mount_across = 0x8000, .fall_speed = -3, .leader_down = 0xA8, .leader_across = 0x78
        };
        world_shadow_hide();
        step->at = FRAME;
        return flow_wait();
    }
    if (step->at == SEEN) {
        WorldBrightnessStepNow();
        if (world_leap.frame == DARKENS_AT) {
            world_brightness_wanted = 0;
        }
        if (world_picture_routine == WORLD_PICTURE_NONE) {
            scene_done();
            return flow_done();
        }
    }
    draw_view(k->horizon);
    step->at = SEEN;
    return flow_wait();
}
