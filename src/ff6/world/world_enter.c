/* The way into the world map: which map it is and what the party travels with. */
#include "ff6.h"

enum { MAP_NUMBER = 0x01FF, UNDERWATER_MAP = 2 };
enum { ON_FOOT = 0, ON_CHOCOBO = 2, TRAVEL_BITS = 0x03 };

/*
 * @routine EE:8399 WorldEnter
 * WHAT IT DOES: Starts the world map when the field program hands over to it.
 * HOW: Forgets the buttons and that a kept state is to be taken up. Map 2, the third world
 * map, has a program of its own. For the others the facing is put in order: $1F68 holds
 * it if its top bit is set, otherwise it comes from bits 12 and 13 of the map's word. Then
 * the airship if a flight's heading is waiting in $11F2 (top bit set), or what $11FA
 * says: 0 on foot, 2 on a chocobo, 1 and 3 the airship.
 * WAITS: as the world map does; it returns when the party leaves it.
 * Entry: nothing. Exit: nothing.
 */
void WorldEnter(void)
{
    u8 facing, travel;

    clear8(world_flags, 0x02);
    wr16(world_pad_held, 0);
    wr16(world_buttons_held, 0);
    wr16(world_buttons_new, 0);
    wr16(world_buttons_repeating, 0);
    wr16(world_buttons_before, 0);
    wr16(menu_sprite_place, 0);
    if ((rd16(map_number_with_flags) & MAP_NUMBER) == UNDERWATER_MAP) {
        WorldSeaFloorSetUp();
        return;
    }

    facing = rd8(return_facing);
    if (facing & 0x80) {
        facing &= 0x7F;
    } else {
        facing = rd8(map_number_with_flags + 1) >> 4 & 0x03;
    }
    wr8(return_facing, facing);

    if (rd8(world_start_heading + 1) & 0x80) {
        WorldLoadAirship();
        return;
    }
    travel = rd8(world_transport) & TRAVEL_BITS;
    if (travel == ON_FOOT) {
        WorldLoadWalking();
        return;
    }
    if (travel == ON_CHOCOBO) {
        WorldLoadChocobo();
        return;
    }
    WorldLoadAirship();
}

/*
 * @routine EE:83F6 WorldEnterAgain
 * WHAT IT DOES: Starts the world map anew from within, when its own program wants everything
 * loaded again.
 * HOW: The choice of WorldEnter alone: map 2 has its own program, otherwise $11FA says how
 * the party travels.
 * WAITS: as the world map does; it returns when the party leaves it.
 * Entry: nothing. Exit: nothing.
 */
void WorldEnterAgain(void)
{
    u8 travel;

    if ((rd16(map_number_with_flags) & MAP_NUMBER) == UNDERWATER_MAP) {
        WorldSeaFloorSetUp();
        return;
    }
    travel = rd8(world_transport) & TRAVEL_BITS;
    if (travel == ON_FOOT) {
        WorldLoadWalking();
        return;
    }
    if (travel == ON_CHOCOBO) {
        WorldLoadChocobo();
        return;
    }
    WorldLoadAirship();
}
