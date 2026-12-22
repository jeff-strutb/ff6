/* The ways out of the world map, and what is handed to the field program with them. */
#include "ff6.h"

enum {
    SCREEN_OFF = 0x80,
    NO_SCRIPT_BANK = 0xCA, /* an event at CA:0000 is no event */

    /* $E7 */
    SCRIPT_RUNS = 0x01,
    SCRIPT_TOP_BIT_ADDED = 0x40
};

/* Picture, interrupts and table channels off. */
static void screen_off(void)
{
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * The new map, the place on it, the transport and the event to go on with are kept over the
 * return of the field's variables, which lies over them, and then stored for the field program.
 */
static void hand_over(void)
{
    enum { MAP_NUMBER = 0x01FF, FIRST_FIELD_MAP = 3, SEA_FLOOR_MAP = 2 };
    u8 low, middle, bank, transport;
    u16 place, map;

    if ((rd16(world_map_number) & MAP_NUMBER) < FIRST_FIELD_MAP) {
        low = rd8(world_script_pointer);
        middle = rd8(world_script_pointer + 1);
        if (rd8(world_party_state) & SCRIPT_TOP_BIT_ADDED) {
            bank = (u8)(rd8(world_script_pointer + 2) - 0x80);
        } else {
            bank = rd8(world_script_pointer + 2);
        }
    } else if (rd8(world_party_state) & SCRIPT_TOP_BIT_ADDED) {
        low = 0;
        middle = 0;
        bank = NO_SCRIPT_BANK;
    } else {
        low = rd8(world_script_pointer);
        middle = rd8(world_script_pointer + 1);
        bank = rd8(world_script_pointer + 2);
    }
    transport = rd8(world_next_map_flags);
    place = rd16(world_next_map_place);
    map = rd16(world_map_number);

    WorldFieldStateBack();

    wr16(map_number_with_flags, map);
    if ((map & MAP_NUMBER) < SEA_FLOOR_MAP) {
        wr16(world_party_place, place);
    } else {
        wr16(camera_start_place, place);
    }
    wr8(world_transport, transport);
    wr8(map_change_event + 2, bank);
    wr8(map_change_event + 1, middle);
    wr8(map_change_event, low);
}

/*
 * @routine EE:91D2 WorldRideLeave
 * WHAT IT DOES: Ends a ride over the world map: either the party gets off and the map starts
 * again, or the party goes to another map.
 * HOW: When $11F6 asks for it and the party is on a chocobo, the chocobo is first shown leaving. The
 * picture and the interrupts go off. $19 other than $FF is getting off: the field's variables come
 * back, transport and event are cleared, and the world map is loaded anew for walking. Otherwise
 * the map at $F4, the place at $1C, the transport at $F1 and the rest of the script at $EA are
 * handed over in $1F64, $1F60 or $1F66, $11FA and $11FD. A script whose top address bit was only
 * added for the world map loses it for a world map and is dropped for any other.
 * WAITS: as the chocobo's leaving does.
 * Entry: as above. Exit: nothing.
 */
void WorldRideLeave(void)
{
    enum { CHANGE_SCENE = 0x10, VIEW_CHOCOBO = 2, LEAVE_FOR_EVENT = 0xFF };

    if (rd8(world_flags) & CHANGE_SCENE) {
        if (rd8(world_view_mode) == VIEW_CHOCOBO) {
            WorldChocoboLeaves();
        }
    }
    screen_off();
    if (rd8(world_leave_asked) != LEAVE_FOR_EVENT) {
        WorldFieldStateBack();
        wr8(world_transport, 0);
        wr8(map_change_event, 0);
        wr8(map_change_event + 1, 0);
        wr8(map_change_event + 2, 0);
        WorldEnterAgain();
        return;
    }
    hand_over();
}

/*
 * @routine EE:9284 WorldWalkLeave
 * WHAT IT DOES: The way from walking on the world map to another map.
 * HOW: Picture and interrupts off, then the same handing over as at the end of a ride: map,
 * place, transport and the rest of the script.
 * WAITS: no.
 * Entry: the new map in $F4, the place in $1C, the transport in $F1, the script in $EA and $E7.
 * Exit: nothing.
 */
void WorldWalkLeave(void)
{
    screen_off();
    hand_over();
}

/*
 * @routine EE:931A WorldTunnelRideLeave
 * WHAT IT DOES: Ends the ride through the tunnel.
 * HOW: Picture, interrupts and table channels off, and the field's variables back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTunnelRideLeave(void)
{
    screen_off();
    WorldFieldStateBack();
}

/*
 * @routine EE:9335 WorldLeaveAfterDefeat
 * WHAT IT DOES: The way out of the world map after a battle that ended with bit 0 of $1DD1 set:
 * sends the field program to map 3 with the event at CA:002E.
 * HOW: Picture and interrupts off, the field's variables back, then map and event stored for the
 * field program, and the mark of a return from battle taken off $11F6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldLeaveAfterDefeat(void)
{
    enum { AFTER_BATTLE = 0x02 };

    screen_off();
    WorldFieldStateBack();
    wr8(map_number_with_flags, 3);
    wr8(map_number_with_flags + 1, 0);
    wr8(map_change_event + 2, 0xCA);
    wr8(map_change_event + 1, 0x00);
    wr8(map_change_event, 0x2E);
    clear8(world_flags, AFTER_BATTLE);
}

/* Has the script run that the 24-bit offset at `offset` leads to, counted from CA:0000. */
static void run_script(u32 offset)
{
    wr8(world_script_pointer, rd8(offset));
    wr8(world_script_pointer + 1, rd8(offset + 1));
    wr8(world_script_pointer + 2, (u8)(rd8(offset + 2) + 0xCA));
    wr8(world_script_place, 0);
    wr8(world_script_place + 1, 0);
    set8(world_party_state, SCRIPT_RUNS | SCRIPT_TOP_BIT_ADDED);
}

/*
 * @routine EE:936E WorldLand
 * WHAT IT DOES: The airship lands, or the party gets off its chocobo, if the ground allows it.
 * HOW: Looks at the tile's properties in $C2 and $C3. For all but the chocobo: bit 1 of $C2 forbids
 * landing, and in the second world bits 7 and 6 of $C3 mark two places where a script starts
 * instead of a landing. Otherwise bit 5 of $C3 is kept in bit 3 of $1EB7, $19 becomes 3, bit 0 of
 * $1E is set, the speeds stop, and the place in dots becomes the party's place in tiles at $1F60.
 * The airship, view 1, stays there: the place goes to $1F62 too.
 * WAITS: no.
 * Entry: the place in $34 and $38, the tile's properties in $C2, the view in $20. Exit: nothing.
 */
void WorldLand(void)
{
    enum {
        VIEW_AIRSHIP = 1, VIEW_CHOCOBO = 2,
        NO_LANDING = 0x02,          /* $C2 */
        FIRST_SCRIPT_PLACE = 0x80,  /* $C3 */
        SECOND_SCRIPT_PLACE = 0x40,
        MARKED_GROUND = 0x20
    };
    u8 tile;
    u16 across, down;

    if (rd8(world_view_mode) != VIEW_CHOCOBO) {
        if (rd8(world_tile_properties) & NO_LANDING) {
            return;
        }
        if (rd8(map_number_with_flags) == 1) {
            tile = rd8(world_tile_properties + 1);
            if (tile & FIRST_SCRIPT_PLACE) {
                run_script(world_landing_script_first);
                return;
            }
            if (tile & SECOND_SCRIPT_PLACE) {
                run_script(world_landing_script_second);
                return;
            }
        }
    }

    if (rd8(world_tile_properties + 1) & MARKED_GROUND) {
        set8(event_flags + 55, 0x08);
    }
    wr8(world_leave_asked, 3);
    set8(world_flight_off, 0x01);
    wr16(world_turn_speed, 0);
    wr16(world_turn_speed + 2, 0);
    wr16(world_speed, 0);
    wr8(world_speed + 2, 0);
    wr16(world_climb_speed, 0);

    across = (rd16(world_place_x) >> 4) & 0x00FF;
    wr16(world_party_place, across);
    down = (u16)(rd16(world_place_y) << 4) & 0xFF00;
    wr16(world_party_place, (u16)(down + rd16(world_party_place)));
    if ((rd16(world_view_mode) & 0x00FF) == VIEW_AIRSHIP) {
        wr16(world_airship_place, rd16(world_party_place));
    }
}
