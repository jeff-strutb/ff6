/*
 * event_object_commands.c: event commands for one object of the map, and the two
 * routines that tell which object and which character a command names.
 */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_objects.h"

/* Who has a place of the party the player leads; OBJECT_NOBODY when it is empty or its object is in another party. */
static u8 party_place_object(u8 place)
{
    u8 object = object_order[place];

    if (object == OBJECT_CAMERA || objects[object].state.party != game.party) {
        return OBJECT_NOBODY;
    }
    return object;
}

/*
 * @routine C0:9DF0 EventObjectOffset
 * WHAT IT DOES: Finds the object an event command names.
 */
u8 EventObjectOffset(u8 named)
{
    return named < NAMED_PARTY_PLACE ? named : party_place_object((u8)(named - NAMED_PARTY_PLACE));
}

/*
 * @routine C0:9DAD EventCharacterOffset
 * WHAT IT DOES: Finds the character an event command names.
 */
u8 EventCharacterOffset(u8 named)
{
    u8 object = EventObjectOffset(named);

    return object == OBJECT_NOBODY ? CHARACTER_NOBODY : object;
}

/*
 * @routine C0:9C0B EventStartPartyMemberScript
 * WHAT IT DOES: Event commands 0x31 to 0x34: the action list that follows is for the first to fourth member of the
 * party the player leads. For an empty place it goes to the spare object.
 */
EventTurn EventStartPartyMemberScript(const u8 *operand)
{
    return EventGiveObjectScript(EventObjectOffset(event_script[event_place]), operand);
}

/*
 * @routine C0:9C44 EventWaitForObject
 * WHAT IT DOES: Event command 0x35: holds the script until an object has done its action list.
 * HOW: Whoever stands in the list for a party's place counts. For an empty place there is nobody to wait for.
 */
EventTurn EventWaitForObject(const u8 *operand)
{
    u8 named = operand[0];

    if (named < NAMED_PARTY_PLACE) {
        event_wait_for_object(named);
    } else if (object_order[named - NAMED_PARTY_PLACE] != OBJECT_CAMERA) {
        event_wait_for_object(object_order[named - NAMED_PARTY_PLACE]);
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:9C6F EventObjectSolid
 * WHAT IT DOES: Event command 0x36: an object's scripts no longer walk it through others.
 */
EventTurn EventObjectSolid(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].movement.passes_others = false;
    return EventNextCommand(2);
}

/*
 * @routine C0:9C7F EventObjectPassThrough
 * WHAT IT DOES: Event command 0x78: an object's scripts walk it through whoever stands in the way.
 */
EventTurn EventObjectPassThrough(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].movement.passes_others = true;
    return EventNextCommand(2);
}

/*
 * @routine C0:9C8F EventObjectSetSprite
 * WHAT IT DOES: Event command 0x37: changes the pictures an object is drawn with, and for a character those he keeps.
 */
EventTurn EventObjectSetSprite(const u8 *operand)
{
    u8 object = EventObjectOffset(operand[0]);
    u8 character = EventCharacterOffset(operand[0]);

    objects[object].pictures = operand[1];
    if (character < CHARACTERS) {
        game.characters[character].sprite = operand[1];
    }
    return EventNextCommand(3);
}

/*
 * @routine C0:9CA9 EventObjectSetPalette
 * WHAT IT DOES: Event command 0x43: changes the palette an object is drawn with.
 */
EventTurn EventObjectSetPalette(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].palette = operand[1];
    return EventNextCommand(3);
}

/*
 * @routine C0:9CCA EventObjectSetVehicle
 * WHAT IT DOES: Event command 0x44: puts an object on a mount or in a machine, or takes it off.
 */
EventTurn EventObjectSetVehicle(const u8 *operand)
{
    enum { VEHICLE_SHIFT = 5, VEHICLES = 4, RIDER_SHOWN = 0x80 };
    ObjectLook *look = &objects[EventObjectOffset(operand[0])].look;

    look->vehicle = (Vehicle)((operand[1] >> VEHICLE_SHIFT) % VEHICLES);
    look->rider_shown = (operand[1] & RIDER_SHOWN) != 0;
    return EventNextCommand(3);
}

/*
 * @routine C0:9E3C EventObjectCreate
 * WHAT IT DOES: Event command 0x3D: brings an object into being on the map, not shown yet.
 * HOW: Gives it a place for its pictures. Nothing happens if it is there already.
 */
EventTurn EventObjectCreate(const u8 *operand)
{
    u8 number = EventObjectOffset(operand[0]);
    Object *object = &objects[number];

    if (!object->state.present) {
        object->state.shown = false;
        object->state.present = true;
        ObjectTakeSlot(object);
        if (number < CHARACTERS) {
            game.places[number].present = true;
        }
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:9E67 EventObjectDelete
 * WHAT IT DOES: Event command 0x3E: takes an object off the map altogether.
 * HOW: Takes it out of the places for pictures and out of the party's, and frees the tile it stood on. Nothing happens
 * if it is not there.
 */
EventTurn EventObjectDelete(const u8 *operand)
{
    u8 number = EventObjectOffset(operand[0]);
    Object *object = &objects[number];

    if (object->state.present) {
        object->state.shown = false;
        object->state.present = false;
        object->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
        ObjectGiveUpSlot(object);
        ObjectLeavePartyPlace(object);
        object_leave_tile(object);
        if (number < CHARACTERS) {
            game.places[number].shown = false;
            game.places[number].present = false;
        }
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:A2FA EventObjectShow
 * WHAT IT DOES: Event command 0x41: makes an object that exists visible, behind the map's front tiles.
 */
EventTurn EventObjectShow(const u8 *operand)
{
    enum { BEHIND_FRONT_TILES = 2 };
    u8 number = EventObjectOffset(operand[0]);
    Object *object = &objects[number];

    if (object->state.present && !object->state.shown) {
        object->state.shown = true;
        object->placed_by_script = true;
        object->upper_priority = BEHIND_FRONT_TILES;
        object->lower_priority = BEHIND_FRONT_TILES;
        if (number < CHARACTERS) {
            game.places[number].shown = true;
        }
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:A336 EventObjectHide
 * WHAT IT DOES: Event command 0x42: makes an object invisible, frees the tile it stood on and stops its movement.
 */
EventTurn EventObjectHide(const u8 *operand)
{
    u8 number = EventObjectOffset(operand[0]);
    Object *object = &objects[number];

    object->state.shown = false;
    object->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
    object_leave_tile(object);
    object->movement.mover = MOVED_BY_NOTHING;
    if (number < CHARACTERS) {
        game.places[number].shown = false;
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:A42A EventObjectSetScript
 * WHAT IT DOES: Event command 0x7A: changes the event that runs when the party deals with an object.
 */
EventTurn EventObjectSetScript(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].event = script_place(operand + 1);
    return EventNextCommand(5);
}

/*
 * @routine C0:A455 EventObjectTouchOn
 * WHAT IT DOES: Event command 0x7C: an object's event starts when a character touches it.
 */
EventTurn EventObjectTouchOn(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].movement.acts_on_touch = true;
    return EventNextCommand(2);
}

/*
 * @routine C0:A465 EventObjectTouchOff
 * WHAT IT DOES: Event command 0x7D: an object's event no longer starts by touch.
 */
EventTurn EventObjectTouchOff(const u8 *operand)
{
    objects[EventObjectOffset(operand[0])].movement.acts_on_touch = false;
    return EventNextCommand(2);
}
