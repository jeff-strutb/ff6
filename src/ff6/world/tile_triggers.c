/* What lies in wait on the world map's tiles: entrances to other maps, and events. */
#include "ff6.h"

/* Bits of $E7 to $E9 that are set when something was found. */
enum {
    SCRIPT_STARTS = 0x41,   /* $E7 */
    TILE_DONE = 0x08,       /* $E8 */
    FOUND_ON_TILE = 0x10    /* $E9 */
};

/*
 * @routine EE:20DF WorldFindEntrance
 * WHAT IT DOES: Looks whether the party stands on an entrance, and if so makes the change to the
 * map behind it ready.
 * HOW: A table of 16-bit offsets, one a map, tells where the map's entrances begin and end. Each
 * has six bytes: the tile across and down, the new map with flags, and the place on it. With flag
 * $0200 the present map, place and facing are kept as the way back. The script pointer at $EA is
 * set to CA:0000 and the leave counter at $19 goes up. The number of the map in $F4 is replaced
 * by the new one.
 * WAITS: no.
 * Entry: map in $F4, the party's tile in $E0 and $E2. Exit: nothing.
 */
void WorldFindEntrance(void)
{
    enum { ENTRY = 6, REMEMBER_WAY_BACK = 0x0200 };
    u16 map = (u16)((rd16(world_map_number) & 0x00FF) * 2);
    u16 at, end, target;

    at = rd16(tile_exits_offsets + map);
    wr16(world_scratch_1, at);
    end = rd16(tile_exits_offsets + 2 + map);
    wr16(world_scratch_2, end);
    if (at == end) {
        return;
    }

    do {
        u8 across = rd8(tile_exits_offsets + at);

        if (across == rd8(world_party_place_x + 1)) {
            u8 down = rd8(tile_exits_offsets + 1 + at);

            if (down == rd8(world_party_place_y + 1)) {
                target = rd16(tile_exits_offsets + 2 + at);
                wr16(world_map_number, target);
                if ((target & REMEMBER_WAY_BACK) != 0) {
                    wr16(parent_map, rd16(map_number_with_flags) & 0x01FF);
                    wr8(parent_map_place, rd8(world_party_place_x + 1));
                    wr8(parent_map_place + 1, rd8(world_party_place_y + 1));
                    wr8(parent_map_facing, rd8(world_party_facing));
                }
                wr16(world_next_map_place, rd16(tile_exits_offsets + 4 + at));
                wr16(world_next_map_flags, 0x0080);
                wr16(world_script_pointer, 0);
                wr16(world_script_pointer + 1, 0xCA00);
                (void)inc16(world_leave_asked);
                set16(world_scene_flags, FOUND_ON_TILE);
                set16(world_request_flags, TILE_DONE);
                return;
            }
        }
        at += ENTRY;
    } while (at != end);
}

/*
 * @routine EE:216C WorldFindEvent
 * WHAT IT DOES: Looks whether the party stands on a tile that starts an event, and if so starts
 * its script.
 * HOW: A table of 16-bit offsets, one a map, tells where the map's event tiles begin and end. Each
 * has five bytes: the tile across and down, and the script's address counted from CA:0000.
 * WAITS: no.
 * Entry: map in $F4, the party's tile in $E0 and $E2. Exit: nothing.
 */
void WorldFindEvent(void)
{
    enum { ENTRY = 5, EVENT_BANK = 0xCA };
    u16 map = (u16)((rd16(world_map_number) & 0x00FF) * 2);
    u16 at, end;

    at = rd16(map_trigger_lists + map);
    wr16(world_scratch_1, at);
    end = rd16(map_trigger_lists + 2 + map);
    wr16(world_scratch_2, end);

    for (; at != end; at += ENTRY) {
        u8 across = rd8(map_trigger_lists + at);
        u8 down;

        if (across != rd8(world_party_place_x + 1)) {
            continue;
        }
        down = rd8(map_trigger_lists + 1 + at);
        if (down != rd8(world_party_place_y + 1)) {
            continue;
        }
        wr8(world_script_pointer, rd8(map_trigger_lists + 2 + at));
        wr8(world_script_pointer + 1, rd8(map_trigger_lists + 3 + at));
        wr8(world_script_pointer + 2, (u8)(rd8(map_trigger_lists + 4 + at) + EVENT_BANK));
        set8(world_party_state, SCRIPT_STARTS);
        wr8(world_script_place, 0);
        wr8(world_script_place + 1, 0);
        set8(world_scene_flags, FOUND_ON_TILE);
        set8(world_request_flags, TILE_DONE);
        return;
    }
}
