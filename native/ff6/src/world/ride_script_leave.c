/* The world map's script for a vehicle: leaving the world map for a battle or another map. */
#include "system/game.h"
#include "world/world_ground.h"
#include "world/world_rides.h"

/*
 * @routine EE:72EA WorldRideScriptBattle
 * WHAT IT DOES: Commands CA to CF: asks for a battle against one of the two formations of a group, before the
 * background given.
 * HOW: The second formation is taken in the last quarter of each second of the play time.
 */
void WorldRideScriptBattle(void)
{
    enum { LAST_QUARTER = 45 };
    const BattleGroup *group = &event_battle_groups[WorldScriptTakeByte()];

    battle_request.formation = group->formation[game.frames >= LAST_QUARTER ? 1 : 0];
    battle_request.background = WorldScriptTakeByte();
    battle_request.background_flags = 0;
    battle_request.flags = 0;
    map_change.world_flags |= WORLD_BATTLE;
}

/*
 * @routine EE:7345 WorldRideScriptLoadMap
 * @routine EE:73A2 WorldRideScriptLoadMapDark
 * WHAT IT DOES: Commands D2 and D3: leaves the world map for another map. With D3 that map opens in the dark. The map
 * can ask that the present map and the square under the vehicle be kept to come back to.
 */
void WorldRideScriptLoadMap(bool dark)
{
    if (WorldScriptTakeMap(dark)) {
        game.parent_map = game.map;
        game.parent_place.x = (u8)(world_place_x / WORLD_SQUARE);
        game.parent_place.y = (u8)(world_place_y / WORLD_SQUARE);
    }
}
