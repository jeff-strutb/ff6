/* event_party_commands.c: event commands that make up, swap and place the parties. */
#include "data/field_events_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"

u8 party_to_restore;

static bool in_party(const Object *character, u8 party)
{
    return character->state.present && character->state.party == party;
}

/*
 * @routine C0:9CE2 EventRefreshPartyObjects
 * WHAT IT DOES: Event command 0x45: asks for the party's objects to be put in order again; the script goes on once that
 * is done.
 */
EventTurn EventRefreshPartyObjects(const u8 *operand)
{
    (void)operand;
    object_order_stale = true;
    return EventNextCommand(1);
}

static void empty_party_places(unsigned first)
{
    for (unsigned place = first; place < PARTY_PLACES; place++) {
        party_objects[place] = OBJECT_NOBODY;
    }
}

/*
 * @routine C0:9CEA EventSetActiveParty
 * WHAT IT DOES: Event command 0x46: chooses which party the player leads, and empties the places it is shown by.
 */
EventTurn EventSetActiveParty(const u8 *operand)
{
    game.party = operand[0];
    empty_party_places(0);
    return EventNextCommand(2);
}

/*
 * @routine C0:9D03 EventPartyFrontMemberLeads
 * WHAT IT DOES: Event command 0x47: the front member of the party becomes the one seen on the map.
 */
EventTurn EventPartyFrontMemberLeads(const u8 *operand)
{
    (void)operand;
    FieldGatherParty();
    ObjectSaveCharacterFlags();
    return EventNextCommand(1);
}

/*
 * @routine C0:9D1E EventGivePlayerControl
 * WHAT IT DOES: Event command 0x3A: the leader is moved by the player, now and when the present script is over.
 */
EventTurn EventGivePlayerControl(const u8 *operand)
{
    Object *leader = leader_object();

    (void)operand;
    leader->movement = (ObjectMovement){ .mover = MOVED_BY_PLAYER };
    leader->movement_kept = leader->movement;
    return EventNextCommand(1);
}

/*
 * @routine C0:9D2E EventTakePlayerControl
 * WHAT IT DOES: Event command 0x3B: the leader is moved by the script; what is kept for afterwards stays.
 */
EventTurn EventTakePlayerControl(const u8 *operand)
{
    (void)operand;
    leader_object()->movement = (ObjectMovement){ .mover = MOVED_BY_SCRIPT };
    return EventNextCommand(1);
}

/*
 * @routine C0:9EA2 EventFindFreePartyPlace
 * WHAT IT DOES: Finds the first place of a party that nobody has, for an object that is to join it.
 * HOW: Party 0 has no places. In a full party one who is in it already keeps his own; for a fifth it is the last.
 */
static u8 EventFindFreePartyPlace(u8 party, const Object *who)
{
    bool taken[PARTY_PLACES] = { false };
    u8 place = 0;

    if (party == 0) {
        return 0;
    }
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (in_party(&objects[n], party)) {
            taken[objects[n].state.slot] = true;
        }
    }
    while (place < PARTY_PLACES && taken[place]) {
        place++;
    }
    if (place == PARTY_PLACES) {
        return in_party(who, party) ? who->state.slot : PARTY_PLACES - 1;
    }
    return place;
}

/*
 * @routine C0:9D3B EventAssignToParty
 * WHAT IT DOES: Event command 0x3F: puts a character in a party, at its first free place, or in none (party 0).
 * HOW: Also stops the object, takes it out of the shown party's places and works out anew what the party wears.
 */
EventTurn EventAssignToParty(const u8 *operand)
{
    u8 party = operand[1];
    u8 number;
    Object *object;

    ObjectLoadCharacterFlags();
    number = EventObjectOffset(operand[0]);
    object = &objects[number];
    object->state.slot = EventFindFreePartyPlace(party, object);
    object->state.party = party;
    object->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
    ObjectLeavePartyPlace(object);
    if (number < CHARACTERS) {
        game.places[number] = object->state;
    }
    FieldGatherWornEffects();
    return EventNextCommand(3);
}

/*
 * @routine C0:9D6D EventSetPartyPlaces
 * WHAT IT DOES: Event command 0x3C: names the up to four members to be shown for the party.
 * HOW: The first is always taken; of the others the first empty one ends the list. The script goes on once the objects
 * have been put in order.
 */
EventTurn EventSetPartyPlaces(const u8 *operand)
{
    enum { EMPTY = 0x80 };

    empty_party_places(1);
    party_objects[0] = EventObjectOffset(operand[0]);
    for (unsigned place = 1; place < PARTY_PLACES && !(operand[place] & EMPTY); place++) {
        party_objects[place] = EventObjectOffset(operand[place]);
    }
    object_order_stale = true;
    return EventNextCommand(1 + PARTY_PLACES);
}

/*
 * @routine C0:A36A EventSetPartyMap
 * WHAT IT DOES: Event command 0x79: says which map a party is on.
 */
EventTurn EventSetPartyMap(const u8 *operand)
{
    for (unsigned n = 0; n < CHARACTERS; n++) {
        if (in_party(&objects[n], operand[0])) {
            objects[n].map = script_word(operand + 1);
        }
    }
    return EventNextCommand(4);
}

/*
 * @routine C0:A39A EventPlaceParty
 * WHAT IT DOES: Event command 0x7E: puts the party on another tile of the same map, which opens again there.
 * HOW: Each member's old tile is freed if it was marked with that member.
 */
EventTurn EventPlaceParty(const u8 *operand)
{
    MapPlace place = { operand[0], operand[1] };

    for (unsigned n = 0; n < CHARACTERS; n++) {
        Object *member = &objects[n];

        if (in_party(member, game.party)) {
            u8 *mark = &object_on_tile[member->tile.y][member->tile.x];

            if (*mark == n) {
                *mark = TILE_FREE;
            }
            object_put(member, place);
            member->tile = place;
        }
    }
    field_same_map = true;
    game.arrival = place;
    game.camera_place = place;
    map_wanted = true;
    return EventPassCommand(3);
}

/*
 * @routine C0:A441 EventRestoreParty
 * WHAT IT DOES: Event command 0x7B: the player leads the party again that he led before a touch changed it. Nothing
 * happens if it is the party already.
 */
EventTurn EventRestoreParty(const u8 *operand)
{
    (void)operand;
    if (party_to_restore != 0 && party_to_restore != game.party) {
        FieldSwitchToParty(party_to_restore);
    }
    return EventNextCommand(1);
}

/*
 * @routine C0:A570 EventRestorePartyOne
 * WHAT IT DOES: Event command 0x82: makes party 1 the one that command 0x7B goes back to.
 */
EventTurn EventRestorePartyOne(const u8 *operand)
{
    (void)operand;
    party_to_restore = 1;
    return EventNextCommand(1);
}
