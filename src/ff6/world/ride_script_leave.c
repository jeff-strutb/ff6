/* The world map's script for a vehicle: leaving the world map for a battle or another map. */
#include "ff6.h"

enum { MAP_NUMBER = 0x01FF, REMEMBER_PLACE = 0x0200, OPEN_DARK = 0x0040 };

/*
 * @routine EE:72EA WorldRideScriptBattle
 * WHAT IT DOES: Commands CA to CF: asks for a battle.
 * HOW: The first byte after the command is an entry of the table at CF:5000, four bytes with two
 * formations; the second one is taken when the play time's frame count is 45 or more, one time in
 * four. The byte after it is the background. Bit 1 of $11F6 is the request.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptBattle(void)
{
    u16 at = rd16(world_script_place);
    u16 entry = (u16)(rd8(rd24(world_script_pointer) + at) * 4);

    if (rd8(play_time_frames) >= 45) {
        entry = (u16)(entry + 2);
    }
    wr8(battle_formation, rd8(event_battle_groups + entry));
    wr8(battle_formation + 1, rd8(event_battle_groups + 1 + entry));
    at++;
    wr8(battle_background, rd8(rd24(world_script_pointer) + at));
    at++;
    wr16(world_script_place, at);
    wr8(battle_background + 1, 0);
    wr8(battle_request_flags, 0);
    set8(world_flags, 0x02);
    WorldRideScriptRest();
}

/* Takes the map, the place on it and the way of opening it from the script, asks the main loop to
   leave, and moves the script's pointer behind the command. */
static void leave_for_map(u16 more_flags)
{
    u16 at = rd16(world_script_place);
    u16 map = rd16(rd24(world_script_pointer) + at);
    u32 from;
    u8 low;
    bool carry = false;

    wr16(world_map_number, map);
    if ((map & REMEMBER_PLACE) != 0) {
        wr16(parent_map, rd16(map_number_with_flags) & MAP_NUMBER);
        wr16(world_scratch_1, (rd16(world_place_x) >> 4) & 0x00FF);
        from = (rd16(world_place_y) << 4) & 0xFF00;
        wr16(parent_map_place, (u16)(from + rd16(world_scratch_1)));
    }
    at = (u16)(at + 2);
    wr16(world_next_map_place, rd16(rd24(world_script_pointer) + at));
    at = (u16)(at + 2);
    wr16(world_next_map_flags, rd16(rd24(world_script_pointer) + at) | more_flags);
    at++;
    wr16(world_script_place, at);
    dec16(world_leave_asked);

    low = rd8(world_script_pointer);
    wr8(world_script_pointer, add8(low, rd8(world_script_place), &carry));
    low = rd8(world_script_pointer + 1);
    wr8(world_script_pointer + 1, add8(low, rd8(world_script_place + 1), &carry));
    wr8(world_script_pointer + 2, add8(rd8(world_script_pointer + 2), 0, &carry));
}

/*
 * @routine EE:7345 WorldRideScriptLoadMap
 * WHAT IT DOES: Command D2: leaves the world map for another map.
 * HOW: Five bytes: the map with its flags to $F4, the place on it to $1C, the way of opening it to
 * $F1 (a word is read, the last byte belongs to the next command). With bit 9 of the map's word the
 * present map and tile are kept at $1F69 and $1F6B as the place to come back to. $19 is counted down,
 * which tells the main loop to leave. The script's pointer goes on behind the command, so that the
 * script can be taken up again; the offset at $ED is left as it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptLoadMap(void)
{
    leave_for_map(0);
    WorldRideScriptRest();
}

/*
 * @routine EE:73A2 WorldRideScriptLoadMapDark
 * WHAT IT DOES: Command D3: leaves the world map for another map, which opens in the dark.
 * HOW: As the command before it, with bit 6 set in the way of opening the map: no fade in.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldRideScriptLoadMapDark(void)
{
    leave_for_map(OPEN_DARK);
    WorldRideScriptRest();
}
