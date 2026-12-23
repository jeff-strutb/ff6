/* The ways out of the world map, and what is handed to the field with them. */
#include "data/bonus_tables.h"
#include "field/field.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

void world_leave_for(u16 map, MapPlace place)
{
    world_next_map = map;
    world_next_map_flags = 0;
    world_next_map_place = place;
    world_next_map_how = OPEN_RUNS_SCRIPT;
    world_script = NO_SCRIPT;
    world_leave = WORLD_LEAVES_BY_SCRIPT;
}

/* What comes next is given to the field: the new map, the place on it, how it opens, and the script to go on with. One
   that the world map began itself goes on only on another world map. */
static void hand_over(void)
{
    bool to_a_world = world_next_map < FIRST_FIELD_MAP;

    if (to_a_world || !world_party_state.script_stays_here) {
        map_change.script = world_script;
    } else {
        map_change.script = NO_SCRIPT;
    }
    map_change.script_is_worlds = to_a_world && world_party_state.script_stays_here;
    map_change.how = world_next_map_how;

    game.map = world_next_map;
    game.map_flags = world_next_map_flags;
    if (world_next_map < WORLD_SEA_FLOOR) {
        game.world_place = world_next_map_place;
    } else {
        game.camera_place = world_next_map_place;
    }
    world_next = WORLD_NEXT_LEAVE;
}

/*
 * @routine EE:91D2 WorldRideLeave
 * WHAT IT DOES: Ends a flight or a ride: the party gets off and the world map starts anew on foot, or it goes to the
 * map a script has named.
 * HOW: If the change is to be shown, a chocobo first runs away.
 */
Flow WorldRideLeave(void)
{
    enum { GETS_OFF, CHOCOBO_LEAVES, LEAVES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == GETS_OFF) {
        bool shown = (map_change.world_flags & WORLD_CHANGE_SHOWN) && world_view_mode == VIEW_CHOCOBO;

        step->at = shown ? CHOCOBO_LEAVES : LEAVES;
    }
    if (step->at == CHOCOBO_LEAVES) {
        if (WorldChocoboLeaves() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LEAVES;
    }
    WorldScreenOff();
    if (world_leave == WORLD_LEAVES_BY_SCRIPT) {
        hand_over();
    } else {
        map_change.how = TRAVEL_ON_FOOT;
        map_change.script = NO_SCRIPT;
        map_change.script_is_worlds = false;
        WorldEnterAgain();
    }
    return flow_done();
}

/*
 * @routine EE:9284 WorldWalkLeave
 * WHAT IT DOES: The way from walking on the world map to another map.
 */
void WorldWalkLeave(void)
{
    WorldScreenOff();
    hand_over();
}

/*
 * @routine EE:931A WorldTunnelRideLeave
 * WHAT IT DOES: Ends the ride through the trench. Where the party goes is the event's to say.
 */
void WorldTunnelRideLeave(void)
{
    WorldScreenOff();
    world_next = WORLD_NEXT_LEAVE;
}

/*
 * @routine EE:9335 WorldLeaveAfterDefeat
 * WHAT IT DOES: Leaves the world map after a lost battle, for the map and the script that end the game.
 */
void WorldLeaveAfterDefeat(void)
{
    enum { SCRIPT_GAME_OVER = 0x2E };

    WorldScreenOff();
    game.map = FIRST_FIELD_MAP;
    game.map_flags = 0;
    map_change.script = SCRIPT_GAME_OVER;
    map_change.script_is_worlds = false;
    map_change.world_flags &= (u8)~WORLD_BATTLE;
    world_next = WORLD_NEXT_LEAVE;
}

/* The bonus content: above the Soul Shrine, once the Kaiser Dragon is beaten, and above the Dragon's Den, with
   Crusader, the airship lands there. */
static bool land_at_bonus_place(void)
{
    enum { MAP_SHRINE = 229, MAP_DEN = 227, BONUS_FLAG_KAISER_BEATEN = 0x08, ESPER_CRUSADER = 15 };
    enum { SQUARE_DOTS = 16, SHRINE_LEFT = 229 * SQUARE_DOTS, SHRINE_TOP = 132 * SQUARE_DOTS, SHRINE_WIDTH = 88,
           SHRINE_HEIGHT = 96, DEN_LEFT = 50, DEN_TOP = 6, DEN_WIDTH = 3, DEN_HEIGHT = 4 };
    int x = world_place_dot_x(), y = world_place_dot_y();

    if (!bonus_there()) {
        return false;
    }
    if (bonus_flag(BONUS_FLAG_KAISER_BEATEN) && x >= SHRINE_LEFT && x < SHRINE_LEFT + SHRINE_WIDTH
        && y >= SHRINE_TOP && y < SHRINE_TOP + SHRINE_HEIGHT) {
        world_leave_for(MAP_SHRINE, (MapPlace){ 12, 8 });
        return true;
    }
    x /= SQUARE_DOTS;
    y /= SQUARE_DOTS;
    if (bit_get(game.espers, ESPER_CRUSADER) && x >= DEN_LEFT && x < DEN_LEFT + DEN_WIDTH && y >= DEN_TOP
        && y < DEN_TOP + DEN_HEIGHT) {
        world_leave_for(MAP_DEN, (MapPlace){ 15, 8 });
        return true;
    }
    return false;
}

/*
 * @routine EE:936E WorldLand
 * WHAT IT DOES: Lands the airship, or lets the party get off its mount, where that is allowed.
 * HOW: Some ground bars the airship's landing. In the World of Ruin two places start a script instead, and with the
 * bonus content two more lead to a map. Marked ground sets an event flag. Then all movement stops, the pad no longer
 * steers, and the party is on the square below; the airship too if that is what it came with.
 */
void WorldLand(void)
{
    if (world_view_mode != VIEW_CHOCOBO) {
        if (world_tile_properties & GROUND_BARS_LANDING) {
            return;
        }
        if (game.map == WORLD_OF_RUIN) {
            if (land_at_bonus_place()) {
                game.airship_place.x = (u8)(world_place_x / WORLD_SQUARE);
                game.airship_place.y = (u8)(world_place_y / WORLD_SQUARE);
                return;
            }
            if (world_tile_properties & GROUND_SCRIPT_FIRST) {
                ground_script_start(world_ground_scripts->landing_first);
                return;
            }
            if (world_tile_properties & GROUND_SCRIPT_SECOND) {
                ground_script_start(world_ground_scripts->landing_second);
                return;
            }
        }
    }

    if (world_tile_properties & GROUND_MARKED) {
        event_flag_set(FLAG_ON_MARKED_GROUND, true);
    }
    world_leave = WORLD_LANDS;
    world_flight.off |= FLIGHT_OFF_PAD;
    world_flight.turn_speed = 0;
    world_flight.speed = 0;
    world_flight.climb_speed = 0;

    game.world_place = (MapPlace){ (u8)(world_place_x / WORLD_SQUARE), (u8)(world_place_y / WORLD_SQUARE) };
    if (world_view_mode == VIEW_AIRSHIP) {
        game.airship_place = game.world_place;
    }
}
