/* The world map's scripts: leaving for another map, the fades, the small map, pauses. */
#include "data/field_map_tables.h"
#include "field/field.h"
#include "world/world_flight.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/*
 * @routine EE:7D2F WorldWalkScriptMoveAirship
 * @routine EE:727B WorldRideScriptMoveAirship
 * WHAT IT DOES: Puts the airship at another place of the world map, given across and down.
 */
void WorldScriptMoveAirship(void)
{
    game.airship_place.x = WorldScriptTakeByte();
    game.airship_place.y = WorldScriptTakeByte();
}

/*
 * What the commands that leave for another map have in common (WorldWalkScriptLoadMap, WorldRideScriptLoadMap)
 * WHAT IT DOES: Takes the map, the place on it and the way of opening it from the script, and has the main loop leave
 * the world map. The script stands behind the command then, for the next map to go on with it.
 */
bool WorldScriptTakeMap(bool dark)
{
    enum { MAP_NUMBER = 0x01FF, MAP_FLAGS = 0xFE };
    u16 map = WorldScriptTakeWord();

    world_next_map = map & MAP_NUMBER;
    world_next_map_flags = (u8)(map >> 8) & MAP_FLAGS;
    world_next_map_place.x = WorldScriptTakeByte();
    world_next_map_place.y = WorldScriptTakeByte();
    world_next_map_how = WorldScriptTakeByte();
    if (dark) {
        world_next_map_how |= OPEN_STAYS_DARK;
    }
    world_leave = WORLD_LEAVES_BY_SCRIPT;
    return (world_next_map_flags & ENTER_NOTES_PARENT) != 0;
}

/*
 * @routine EE:7DF4 WorldWalkScriptLoadMap
 * @routine EE:7E4C WorldWalkScriptLoadMapDark
 * WHAT IT DOES: Commands D2 and D3: leaves the world map for the map named in the script. With D3 that map stays dark
 * until its script fades it in. The map can ask that the party's present map, place and facing be kept to come back
 * to.
 */
void WorldWalkScriptLoadMap(bool dark)
{
    if (WorldScriptTakeMap(dark)) {
        game.parent_map = game.map;
        game.parent_place.x = (u8)(world_party_place_x >> 8);
        game.parent_place.y = (u8)(world_party_place_y >> 8);
        game.parent_facing = world_party_facing;
    }
}

/*
 * @routine EE:7F0E WorldWalkScriptFadeIn
 * @routine EE:7402 WorldRideScriptFadeIn
 * WHAT IT DOES: Has the picture come up from the dark; each frame goes there a step.
 */
void WorldScriptFadeIn(void)
{
    world_brightness_wanted = 15;
}

/*
 * @routine EE:7F17 WorldWalkScriptFadeOut
 * @routine EE:740B WorldRideScriptFadeOut
 * WHAT IT DOES: Has the picture go dark; each frame goes there a step.
 */
void WorldScriptFadeOut(void)
{
    world_brightness_wanted = 0;
}

/*
 * @routine EE:7F1E WorldWalkScriptHideSmallMap
 * @routine EE:7439 WorldRideScriptHideSmallMap
 * WHAT IT DOES: Takes the small map in the corner away, with the marks on it.
 */
void WorldScriptHideSmallMap(void)
{
    map_change.world_flags |= WORLD_SMALL_MAP_HIDDEN;
    WorldSmallMapHide();
    WorldSmallMapMarksHide();
}

/*
 * @routine EE:7F33 WorldWalkScriptShowSmallMap
 * @routine EE:7461 WorldRideScriptShowSmallMap
 * WHAT IT DOES: Brings the small map in the corner back.
 */
void WorldScriptShowSmallMap(void)
{
    map_change.world_flags &= (u8)~WORLD_SMALL_MAP_HIDDEN;
    WorldSmallMapShow();
}

/*
 * @routine EE:7F45 WorldWalkScriptPause
 * @routine EE:7473 WorldRideScriptWait
 * WHAT IT DOES: Command E0: lets the script rest for a number of rounds. The first lasts 15 frames, that of the command
 * included, the others 4 each. No rounds are a rest of the one frame.
 */
void WorldScriptPause(void)
{
    enum { FIRST_ROUND = 15, ROUND = 4 };
    static u8 frames_left;

    if (!world_party_state.command_goes_on) {
        world_script_count = WorldScriptTakeByte();
        if (world_script_count == 0) {
            return;
        }
        frames_left = FIRST_ROUND;
        world_party_state.command_goes_on = true;
    }
    frames_left--;
    if (frames_left == 0) {
        world_script_count--;
        if (world_script_count == 0) {
            world_party_state.command_goes_on = false;
        } else {
            frames_left = ROUND;
        }
    }
}

/*
 * @routine EE:7F76 WorldWalkScriptChangeRider
 * WHAT IT DOES: Commands E1 to FC: has the party drawn as something else, two pictures for each way it faces.
 */
void WorldWalkScriptChangeRider(void)
{
    world_picture_routine = WORLD_PICTURE_ON_FOOT_TWO_STEP;
}
