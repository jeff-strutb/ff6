/* One frame of travel by airship or on a mount: turning, leaning, moving and climbing. */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

WorldFlight world_flight;
WorldView world_view;
WorldLeave world_leave;
u8 world_brightness;

void WorldFlightVariablesClear(void)
{
    world_flight = (WorldFlight){ 0 };
    world_view = (WorldView){ 0 };
    world_leave = WORLD_STAYS;
    world_brightness = 0;
    world_picture_routine = WORLD_PICTURE_KEPT;
}

static void turn(void)
{
    enum { WHOLE_TURN = WORLD_WHOLE_TURN * 256 };

    world_flight.heading += world_flight.turn_speed;
    if (world_flight.heading < 0) {
        world_flight.heading += WHOLE_TURN;
    } else if (world_flight.heading >= WHOLE_TURN) {
        world_flight.heading -= WHOLE_TURN;
    }
}

/* The backdrop behind the horizon goes by twice in a whole turn. */
static void turn_backdrop(void)
{
    enum { BACKDROP_DOTS = 512, DOTS_BEYOND_ONE = 108 };    /* for a degree, in 256ths, doubled below */
    unsigned heading = world_heading();
    unsigned across = (heading * DOTS_BEYOND_ONE / 256 + heading) * 2 % BACKDROP_DOTS;

    world_view.backdrop_x = (u16)(BACKDROP_DOTS - 1 - across);
}

/* How far a speed of turning or climbing tips the view, the same to both sides: the more the faster the flight is. */
static int tip(s16 speed)
{
    int size = speed < 0 ? -speed : speed;

    return (size / 8) * (world_flight.speed / 16) / 256 * 240 / 256;
}

/* The horizon leans into a turn. */
static void lean(void)
{
    int amount = tip(world_flight.turn_speed);

    world_view.lean = (s16)(world_flight.turn_speed < 0 ? amount : -amount);
}

/* The ground takes more of the picture when sinking and less when climbing. */
static void pitch(void)
{
    enum { LEVEL = 0x92 };
    int amount = tip(world_flight.climb_speed);

    world_view.ground_lines_level = (u16)(world_flight.climb_speed < 0 ? LEVEL + amount : LEVEL - amount);
}

/* The height goes on by the climbing speed, and the ground's scale at the two ends of the picture follows it. */
static void climb(void)
{
    enum { HIGHEST = 0x7E00, SCALE_ON_GROUND = 0x3000, DISTANCE_ON_GROUND = 0x1800, DISTANCE_BY_HEIGHT = 0x4F };
    int height = world_flight.height + world_flight.climb_speed;

    if (height >= 0 && height <= HIGHEST) {
        world_flight.height = (u16)height;
    }
    world_view.ground.scale = (u16)(world_flight.height + SCALE_ON_GROUND);
    world_view.ground.distance_first = (u16)(world_flight.height / 256 * DISTANCE_BY_HEIGHT + DISTANCE_ON_GROUND);
}

/* While the choice of left or right is open the pad's cross makes it. */
static void choose_side(void)
{
    if (!world_requests.arrow_follows_pad) {
        return;
    }
    if (buttons.bare & BUTTON_RIGHT) {
        event_flag_set(FLAG_LEFT_CHOSEN, false);
    } else if (buttons.bare & BUTTON_LEFT) {
        event_flag_set(FLAG_LEFT_CHOSEN, true);
    }
}

/*
 * @routine EE:1998 WorldFlightStep
 * WHAT IT DOES: One frame of travel by airship or on a mount: the pad or a running script steers, then direction,
 * backdrop, the horizon's lean and height, the place and the height above the ground follow.
 * HOW: A scene or a script can switch single parts off. A mount, which keeps to the ground, is taken back when the
 * new square bars it, and tries to slide aside. A height below the ground or above the highest is not taken.
 */
Flow WorldFlightStep(void)
{
    enum { STEERS, SCRIPT_STEERS, MOVES };
    struct { Buttons pressed; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == STEERS) {
        world_tile_properties = WorldTileUnderView();
        if (world_party_state.script_runs) {
            step->at = SCRIPT_STEERS;
        } else {
            if (!(world_flight.off & FLIGHT_OFF_PAD)) {
                WorldVehiclePadSteer();
            }
            step->at = MOVES;
        }
    }
    if (step->at == SCRIPT_STEERS) {
        if (WorldRideScriptStep(&k->pressed) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        WorldVehicleScriptSteer(k->pressed);
    }

    choose_side();
    if (!(world_flight.off & FLIGHT_OFF_TURNING)) {
        turn();
    }
    if (!(world_flight.off & FLIGHT_OFF_BACKDROP)) {
        turn_backdrop();
    }
    if (!(world_flight.off & FLIGHT_OFF_LEANING)) {
        lean();
    }
    if (!(world_flight.off & FLIGHT_OFF_PITCHING)) {
        pitch();
    }

    world_place_keep();
    WorldMoveAhead();
    if (world_view_mode == VIEW_CHOCOBO && (WorldTileUnderView() & GROUND_BARS_CHOCOBO)) {
        WorldMoveUndo();
        WorldSlideAside();
    }

    if (!(world_flight.off & FLIGHT_OFF_CLIMBING)) {
        climb();
    }
    return flow_done();
}
