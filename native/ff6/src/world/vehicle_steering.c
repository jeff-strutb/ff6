/* Steering the airship and the chocobo on the world map, by the pad or by a script. */
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

enum { TURN_STEP = 0x20, TURN_FASTEST = 0x200, AIRSHIP_TURN_SETTLES = 0x10, CHOCOBO_TURN_SETTLES = 0x20 };
enum { AIRSHIP_FASTEST = 0x800, CHOCOBO_FASTEST = 0x100 };

/* Without left or right the turn dies down. */
static void turn_settle(s16 step)
{
    if (world_flight.turn_speed < 0) {
        world_flight.turn_speed += step;
    } else if (world_flight.turn_speed > 0) {
        world_flight.turn_speed -= step;
    }
}

/* Right and left change the turning speed. */
static void steer(Buttons pressed, s16 settle_step)
{
    if (pressed & BUTTON_RIGHT) {
        world_flight.turn_speed -= TURN_STEP;
        if (world_flight.turn_speed < -TURN_FASTEST) {
            world_flight.turn_speed = -TURN_FASTEST;
        }
    } else if (pressed & BUTTON_LEFT) {
        world_flight.turn_speed += TURN_STEP;
        if (world_flight.turn_speed > TURN_FASTEST) {
            world_flight.turn_speed = TURN_FASTEST;
        }
    } else {
        turn_settle(settle_step);
    }
}

/* Faster, unless that would be more than `fastest`. */
static void speed_up(int fastest)
{
    enum { FASTER = 0x40 };

    if (world_flight.speed + FASTER <= fastest) {
        world_flight.speed += FASTER;
    }
}

static void slow_down(void)
{
    enum { SLOWER = 0x80 };

    world_flight.speed = world_flight.speed > SLOWER ? (u16)(world_flight.speed - SLOWER) : 0;
}

/* Without up or down the climb dies away. What is left of a rise below one step stays. */
static void climb_settle(void)
{
    enum { STEP = 0x10 };

    if (world_flight.climb_speed < 0) {
        world_flight.climb_speed += STEP;
    } else if (world_flight.climb_speed >= STEP) {
        world_flight.climb_speed -= STEP;
    }
}

/* Up sinks and down climbs. */
static void climb(Buttons pressed)
{
    enum { STEP = 0x20, FASTEST = 0x200 };

    if (pressed & BUTTON_UP) {
        if (world_flight.climb_speed - STEP >= -FASTEST) {
            world_flight.climb_speed -= STEP;
        }
    } else if (pressed & BUTTON_DOWN) {
        if (world_flight.climb_speed + STEP <= FASTEST) {
            world_flight.climb_speed += STEP;
        }
    } else {
        climb_settle();
    }
}

/* Left with L, or right with R, turns two degrees more at once. */
static void turn_sharply(Buttons pressed)
{
    enum { DEGREES = 2 };

    if ((pressed & BUTTON_LEFT) && (pressed & BUTTON_L)) {
        world_heading_set((u16)((world_heading() + DEGREES) % WORLD_WHOLE_TURN));
    }
    if ((pressed & BUTTON_RIGHT) && (pressed & BUTTON_R)) {
        world_heading_set((u16)((world_heading() + WORLD_WHOLE_TURN - DEGREES) % WORLD_WHOLE_TURN));
    }
}

/* B gets off, where that can be done. */
static void land_button(void)
{
    if (buttons.bare & BUTTON_B) {
        WorldLand();
    }
}

/* Start, newly pressed, puts the small map away or brings it back. */
static void small_map_button(void)
{
    if ((world_pad_before & BUTTON_START) || !(buttons.bare & BUTTON_START)) {
        return;
    }
    if (map_change.world_flags & WORLD_SMALL_MAP_HIDDEN) {
        map_change.world_flags &= (u8)~WORLD_SMALL_MAP_HIDDEN;
        WorldSmallMapShow();
    } else {
        map_change.world_flags |= WORLD_SMALL_MAP_HIDDEN;
        WorldSmallMapHide();
        WorldSmallMapMarksHide();
    }
}

/* The cross of the pad, or of two pads together, as one of the ways it can point. Right goes before left and up before
   down, as in steering. */
static unsigned cross_way(void)
{
    Buttons cross = buttons.bare & BUTTONS_DIRECTIONS;

    if (cross & BUTTON_RIGHT) {
        cross &= (Buttons)~BUTTON_LEFT;
    }
    if (cross & BUTTON_UP) {
        cross &= (Buttons)~BUTTON_DOWN;
    }
    return cross / BUTTON_RIGHT;
}

/* With Y held the airship slides the way the cross points and keeps its heading. */
static void slide(void)
{
    enum { TWO_DOTS = 0x200 };
    unsigned cross = cross_way();

    if (cross != 0) {
        world_move(world_way((u16)((pad_cross_degrees[cross] + world_heading()) % WORLD_WHOLE_TURN)), TWO_DOTS);
    }
}

/* X opens the airship's own script, unless a way off the map is already chosen. The flight goes on after it with the
   same height and heading. */
static void deck_button(void)
{
    if (world_leave != WORLD_STAYS || !(buttons.pressed & BUTTON_X)) {
        return;
    }
    map_change.height = world_flight.height;
    map_change.heading = world_heading();
    map_change.has_heading = true;
    ground_script_start(world_flight_scripts->airship_deck);
}

/* The enemy that roams the ruined world's sky: is the airship, with A held, at one of its two places? */
static bool sky_enemy_met(void)
{
    enum { PLACES_LOOKED_AT = 2, DOTS_A_STEP = 64 };

    if (game.map != WORLD_OF_RUIN || !(buttons.bare & BUTTON_A) || bit_get(game.battle_flags, BATTLE_FLAG_SKY_ENEMY)) {
        return false;
    }
    for (unsigned i = 0; i < PLACES_LOOKED_AT; i++) {
        if (sky_enemy_places[i].column == world_place_dot_x() / DOTS_A_STEP
            && sky_enemy_places[i].row == world_place_dot_y() / DOTS_A_STEP) {
            return true;
        }
    }
    return false;
}

static void sky_enemy_battle(void)
{
    enum { GROUP = 93, BACKGROUND = 0x29 };

    world_flight.speed = 0;
    world_flight.turn_speed = 0;
    world_flight.climb_speed = 0;
    battle_request = (BattleRequest){ .formation = event_battle_groups[GROUP].formation[0], .background = BACKGROUND };
    map_change.world_flags |= WORLD_BATTLE | WORLD_EVENT_AFTER_BATTLE;
    map_change.how |= TRAVEL_AIRSHIP;
}

static void airship_steer(void)
{
    if (buttons.bare & BUTTON_Y) {
        slide();
        turn_settle(AIRSHIP_TURN_SETTLES);
        climb_settle();
        slow_down();
    } else {
        steer(buttons.bare, AIRSHIP_TURN_SETTLES);
        if (buttons.bare & BUTTON_A) {
            speed_up(AIRSHIP_FASTEST);
        } else {
            slow_down();
        }
        climb(buttons.bare);
        turn_sharply(buttons.bare);
        land_button();
    }
    small_map_button();
    world_pad_before = buttons.bare;
    deck_button();
    if (sky_enemy_met()) {
        sky_enemy_battle();
    }
}

/* The chocobo does not climb and is slower, and up runs as well as A. */
static void chocobo_steer(void)
{
    steer(buttons.bare, CHOCOBO_TURN_SETTLES);
    if (buttons.bare & (BUTTON_A | BUTTON_UP)) {
        speed_up(CHOCOBO_FASTEST);
    } else {
        slow_down();
    }
    turn_sharply(buttons.bare);
    land_button();
    small_map_button();
    world_pad_before = buttons.bare;
}

/*
 * @routine EE:6BEC WorldVehiclePadSteer
 * WHAT IT DOES: One frame of the player's steering on the world map: the airship or the chocobo. Turns, speeds up,
 * climbs, gets off, puts the small map away; on the airship also slides sideways, opens the airship's own script and
 * meets the enemy that roams the sky.
 * HOW: Mostly only speeds are changed here; the frame's work adds them to the place, the heading and the height.
 */
void WorldVehiclePadSteer(void)
{
    if (world_view_mode == VIEW_CHOCOBO) {
        chocobo_steer();
    } else {
        airship_steer();
    }
}

/*
 * @routine EE:75D3 WorldVehicleScriptSteer
 * WHAT IT DOES: One frame of steering by a script: does with the buttons a script has pressed what the player's
 * steering does with the pad's.
 * HOW: Letting go of A does not slow the vehicle down here; only B does.
 */
void WorldVehicleScriptSteer(Buttons pressed)
{
    steer(pressed, AIRSHIP_TURN_SETTLES);
    if (pressed & BUTTON_A) {
        speed_up(AIRSHIP_FASTEST);
    }
    if (pressed & BUTTON_B) {
        slow_down();
    }
    climb(pressed);
    turn_sharply(pressed);
}
