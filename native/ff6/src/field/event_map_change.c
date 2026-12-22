/* event_map_change.c: event commands that take the party to another map. */
#include "data/field_events_tables.h"
#include "data/field_map_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "world/world.h"

/*
 * @routine C0:AB5A EventRequestMap
 * WHAT IT DOES: Notes the map to go to, where on it the party stands, and how it is shown.
 * HOW: The operands are the map's number with the ENTER_ bits above it, the place, and how the map opens. One bit also
 * makes this map and place the ones to come back to later. MAP_PARENT goes back there, one step out of the door and
 * turned round, MAP_PARENT_SAME_TILE to the very tile. Onto a world the script can go on there: its next command is
 * noted for that.
 */
static EventTurn EventRequestMap(const u8 *operand)
{
    enum { MAP_NUMBER = 0x1FF, COMMAND_LENGTH = 6 };
    u16 map = script_word(operand) & MAP_NUMBER;
    u8 flags = operand[1] & (u8)~1;     /* its lowest bit is the map number's highest */
    MapPlace place = { operand[2], operand[3] };

    map_wanted = true;
    map_change.how = operand[4];
    if (flags & ENTER_NOTES_PARENT) {
        game.parent_map = map;
        game.parent_place = place;
    }
    game.map = map;
    game.map_flags = flags;
    if (map == MAP_PARENT || map == MAP_PARENT_SAME_TILE) {
        if (map == MAP_PARENT) {
            MapStepFromParentPlace();
        } else {
            game.return_facing = game.parent_facing;
            game.returned_to_parent = false;
        }
        game.map = game.parent_map;
        place = game.parent_place;
    }

    if (game.map < FIRST_FIELD_MAP) {
        game.world_place = place;
        map_change.script = event_place + COMMAND_LENGTH;
        map_change.script_is_worlds = false;
    } else {
        game.arrival = place;
        arrival_facing = (Facing)((flags & ENTER_FACING) >> ENTER_FACING_SHIFT);
        arrival_facing_kept = false;
        map_name_wanted = (flags & ENTER_NAME_SHOWN) != 0;
    }
    return EventPassCommand(COMMAND_LENGTH);
}

/*
 * @routine C0:AB47 EventChangeMapWithFade
 * WHAT IT DOES: Event command 0x6A: fades the screen out and goes to another map; the script is held until it is dark.
 */
EventTurn EventChangeMapWithFade(const u8 *operand)
{
    ObjectSavePlaces();
    FieldFadeOut();
    event_waits_for |= EVENT_WAITS_FOR_FADE;
    return EventRequestMap(operand);
}

/*
 * @routine C0:AB55 EventChangeMap
 * WHAT IT DOES: Event command 0x6B: goes to another map at once. A fade is stopped, so that it does not hold the change
 * back.
 */
EventTurn EventChangeMap(const u8 *operand)
{
    ObjectSavePlaces();
    field_fade_stop();
    return EventRequestMap(operand);
}
