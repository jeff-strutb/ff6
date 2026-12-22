/* Event commands that take the party to another map. */
#include "ff6.h"

enum { MAP_NUMBER = 0x01FF };

/*
 * @routine C0:AB47 EventChangeMapWithFade
 * WHAT IT DOES: Event command $6A: fades the screen out and goes to another map.
 * HOW: Saves where the characters stand, starts the fade, holds the script until it is
 * over, and asks for the map as command $6B does.
 * WAITS: no; the script is held, not the program.
 * Entry: the map word, the place and the options after the command. Exit: the script is
 * left until the next pass.
 */
u16 EventChangeMapWithFade(void)
{
    (void)ObjectSavePlaces();
    FieldFadeOut();
    set8(event_wait_for, 0x40);
    return EventRequestMap();
}

/*
 * @routine C0:AB55 EventChangeMap
 * WHAT IT DOES: Event command $6B: goes to another map at once.
 * HOW: Saves where the characters stand and stops any fade, so that the main loop does
 * not hold the change back.
 * WAITS: no.
 * Entry: the map word, the place and the options after the command. Exit: the script is
 * left until the next pass.
 */
u16 EventChangeMap(void)
{
    (void)ObjectSavePlaces();
    wr8(field_fade_step, 0);
    return EventRequestMap();
}

/*
 * @routine C0:AB5A EventRequestMap
 * WHAT IT DOES: Notes the map to go to, where on it the party stands, and how it is shown.
 * HOW: The word after the command has the map in its low nine bits. Bit 9 also makes this
 * map and place the ones to come back to later. Map $1FF goes back there, one step
 * out of the door and turned round, map $1FE goes back to the very tile. Maps 0 to 2 are
 * the worlds: the place goes to $1F60, and the script's next command is noted at $11FD so that
 * the script can go on there. For the rest the place goes to $1FC0, bits 12 and 13 of the
 * word are the way the leader faces and bit 11 asks for the map's name to be shown.
 * WAITS: no.
 * Entry: $EB the map word, $ED across, $EE down, $EF options. Exit: the script is left
 * until the next pass.
 */
u16 EventRequestMap(void)
{
    enum { FIRST_INDOOR_MAP = 3, BACK_AND_STEP_OUT = 0x1FF, BACK_TO_TILE = 0x1FE, COMMAND_LENGTH = 6 };
    u16 word;
    u16 map;
    bool to_world;

    wr8(map_wanted, 1);
    wr8(map_open_flags, rd8(event_parameters + 4));
    if (rd16(event_parameters) & 0x0200) {
        wr16(parent_map, rd16(event_parameters) & MAP_NUMBER);
        wr16(parent_map_place, rd16(event_parameters + 2));
    }
    word = rd16(event_parameters);
    wr16(map_next, word);
    map = word & MAP_NUMBER;

    if (map == BACK_AND_STEP_OUT || map == BACK_TO_TILE) {
        if (map == BACK_AND_STEP_OUT) {
            MapStepFromParentPlace();
        } else {
            wr8(return_facing, rd8(parent_map_facing));
        }
        word = rd16(event_parameters) & 0xFE00;
        word |= rd16(parent_map);
        wr16(map_next, word);
        to_world = (word & MAP_NUMBER) < FIRST_INDOOR_MAP;
        if (to_world) {
            wr16(world_party_place, rd16(parent_map_place));
        } else {
            wr16(arrival_tile_x, rd16(parent_map_place));
        }
    } else {
        to_world = map < FIRST_INDOOR_MAP;
        if (to_world) {
            wr16(world_party_place, rd16(event_parameters + 2));
        } else {
            wr8(arrival_tile_x, rd8(event_parameters + 2));
            wr8(arrival_tile_y, rd8(event_parameters + 3));
        }
    }

    if (to_world) {
        bool carry = false;

        wr16(map_change_event, add16(rd16(event_pointer), COMMAND_LENGTH, &carry));
        wr8(map_change_event + 2, add8(rd8(event_pointer + 2), 0, &carry));
    } else {
        wr8(arrival_facing, (rd8(event_parameters + 1) & 0x30) >> 4);
        wr8(map_name_wanted, rd8(event_parameters + 1) & 0x08);
    }
    EventPassCommand(COMMAND_LENGTH);
    return rd8(event_pointer + 2);
}
