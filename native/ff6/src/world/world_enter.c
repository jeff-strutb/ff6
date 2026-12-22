/* The way into the world map: which map it is and what the party travels with. */
#include "input/pads.h"
#include "system/game.h"
#include "world/world_flight.h"
#include "world/world_ground.h"

WorldNext world_next;

/* What has to be put in order once, when the field hands over to the world map: the buttons are forgotten, and which
   way the party faces is asked of the field's note after a parent map, or else of the way the map is entered. A
   heading that waits means the airship, whatever the party travels with. */
static void arrive(void)
{
    enum { ENTRY_FACING_SHIFT = 4, ENTRY_FACING = 3 };

    map_change.world_flags &= (u8)~WORLD_BATTLE;
    buttons = (PadButtons){ 0 };
    world_next = WORLD_NEXT_AGAIN;
    if (game.map != WORLD_SEA_FLOOR) {
        if (!game.returned_to_parent) {
            game.return_facing = game.map_flags >> ENTRY_FACING_SHIFT & ENTRY_FACING;
        }
        game.returned_to_parent = false;
        if (map_change.has_heading) {
            world_next = WORLD_NEXT_AIRSHIP;
        }
    }
}

/* Loads the map by what comes next. True when the party then walks, false when it rides. */
static bool load(void)
{
    u8 travel = map_change.how & TRAVEL_BITS;
    WorldNext next = world_next;

    world_next = WORLD_NEXT_LEAVE;
    if (next == WORLD_NEXT_AGAIN) {
        if (game.map == WORLD_SEA_FLOOR) {
            WorldSeaFloorSetUp();
            return false;
        }
        if (travel == TRAVEL_ON_FOOT) {
            WorldLoadWalking();
            return true;
        }
        if (travel == TRAVEL_CHOCOBO) {
            WorldLoadChocobo();
            return false;
        }
    }
    WorldLoadAirship();
    return false;
}

/*
 * @routine EE:8399 WorldEnter
 * WHAT IT DOES: The world map, from the field's handing over to it until the party leaves it.
 * HOW: Each time round the map is loaded for the way the party travels, and its main loop runs until something else
 * has to be loaded: after a battle or the menu, when the party boards the airship or gets off its mount.
 */
Flow WorldEnter(void)
{
    enum { ARRIVES, LOADS, WALKS, RIDES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == ARRIVES) {
        arrive();
        step->at = LOADS;
    }
    for (;;) {
        if (step->at == LOADS) {
            if (world_next == WORLD_NEXT_LEAVE) {
                return flow_done();
            }
            step->at = load() ? WALKS : RIDES;
        }
        if ((step->at == WALKS ? WorldStartWalk() : WorldStartRide()) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LOADS;
    }
}

/*
 * @routine EE:83F6 WorldEnterAgain
 * WHAT IT DOES: Has the world map start anew from within, when everything is to be loaded again.
 */
void WorldEnterAgain(void)
{
    world_next = WORLD_NEXT_AGAIN;
}
