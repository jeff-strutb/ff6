/* Event commands that make up, swap and place the parties. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 41,
    OBJECTS_END = 16 * OBJECT_SIZE,
    UNUSED_OBJECT = 49 * OBJECT_SIZE
};

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/* Whether a character is there and in the party whose number is at `party_at`. */
static bool in_party(u16 object, u32 party_at)
{
    u8 party;

    if (!(rd8(object_flags + object) & 0x40)) {
        return false;
    }
    party = rd8(object_flags + object) & 7;
    return party == rd8(party_at);
}

/*
 * @routine C0:9CE2 EventRefreshPartyObjects
 * WHAT IT DOES: Event command $45: asks for the party's objects to be put in order again.
 * HOW: Sets the request flag $0798; the script goes on once it has been dealt with.
 * WAITS: no; the script is held, not the program.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventRefreshPartyObjects(u16 a_in)
{
    wr8(object_list_stale, 1);
    return next_command(a_in, 1);
}

/*
 * @routine C0:9CEA EventSetActiveParty
 * WHAT IT DOES: Event command $46: chooses which party the player leads.
 * HOW: Stores the number and empties the four asked-for party places at $07FB.
 * WAITS: no.
 * Entry: the party in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventSetActiveParty(u16 a_in)
{
    wr8(party_number, rd8(event_parameters));
    wr16(party_objects, UNUSED_OBJECT);
    wr16(party_objects + 2, UNUSED_OBJECT);
    wr16(party_objects + 4, UNUSED_OBJECT);
    wr16(party_objects + 6, UNUSED_OBJECT);
    return next_command(a_in, 2);
}

/*
 * @routine C0:9D03 EventPartyFrontMemberLeads
 * WHAT IT DOES: Event command $47: the active party's front member becomes the one seen on the map.
 * HOW: One call finds the front member and moves the party onto the old leader's tile;
 * the other copies the sixteen characters' flags back to the saved ones.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventPartyFrontMemberLeads(void)
{
    (void)FieldGatherParty();
    return next_command(ObjectSaveCharacterFlags(), 1);
}

/*
 * @routine C0:9D1E EventGivePlayerControl
 * WHAT IT DOES: Event command $3A: the leader is moved by the player.
 * HOW: Movement kind 2, both now and for when the present script is over.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventGivePlayerControl(u16 a_in)
{
    u16 leader = rd16(leader_object);

    wr8(object_movement + leader, 2);
    wr8(object_movement_kept + leader, 2);
    return next_command(a_in, 1);
}

/*
 * @routine C0:9D2E EventTakePlayerControl
 * WHAT IT DOES: Event command $3B: the leader is moved by the script.
 * HOW: Movement kind 1; the kind kept for afterwards is left alone.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventTakePlayerControl(u16 a_in)
{
    u16 leader = rd16(leader_object);

    wr8(object_movement + leader, 1);
    return next_command(a_in, 1);
}

/*
 * @routine C0:9D3B EventAssignToParty
 * WHAT IT DOES: Event command $3F: puts a character in a party, or in none (party 0).
 * HOW: Takes the saved flags as they are, finds the first free place of that party,
 * writes party and place into the character's flags, stops the object and takes it out
 * of the shown party places, saves the flags and works the party's equipment out again.
 * WAITS: no.
 * Entry: the character and the party in the bytes after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventAssignToParty(void)
{
    u16 a = ObjectLoadCharacterFlags();
    u16 object;
    u8 character;
    u8 flags;

    a = EventFindFreePartyPlace(W(HI(a), rd8(event_parameters + 1)));
    wr8(field_scratch_1, LO(a) | rd8(event_parameters + 1));
    object = EventObjectOffset(a, 0).y;
    flags = rd8(object_flags + object) & 0xE0;
    flags |= rd8(field_scratch_1);
    wr8(object_flags + object, flags);
    wr8(field_scratch_1, flags);
    wr8(object_movement_kept + object, 0);
    ObjectLeavePartyPlace(object);
    character = rd8(event_parameters);
    flags = rd8(field_scratch_1);
    wr8(character_flags + character, flags);
    a = FieldGatherWornEffects();
    return next_command(a, 3);
}

/*
 * @routine C0:9D6D EventSetPartyPlaces
 * WHAT IT DOES: Event command $3C: names the up to four members to be shown for the party.
 * HOW: Empties the places at $07FB, then looks each member up until one has its top bit
 * set, and asks for the objects to be put in order. The first is always taken. Each
 * number is put in $EB for the lookup.
 * WAITS: no; the script is held until the request is dealt with, not the program.
 * Entry: four members in the bytes after the command, $FF for none. Exit: what the script's
 * next commands leave.
 */
u16 EventSetPartyPlaces(u16 a_in)
{
    static const u32 PLACES[4] = { party_objects, party_objects + 2, party_objects + 4, (party_objects + 6) };
    static const u32 LATER_MEMBERS[3] = { event_parameters + 1, event_parameters + 2, (event_parameters + 3) };
    u16 object;
    int i;

    wr16(party_objects + 2, UNUSED_OBJECT);
    wr16(party_objects + 4, UNUSED_OBJECT);
    wr16(party_objects + 6, UNUSED_OBJECT);
    object = EventObjectOffset(a_in, 0).y;
    wr16(PLACES[0], object);
    for (i = 0; i < 3; i++) {
        u8 member = rd8(LATER_MEMBERS[i]);

        if (member & 0x80) {
            break;
        }
        wr8(event_parameters, member);
        object = EventObjectOffset(a_in, 0).y;
        wr16(PLACES[i + 1], object);
    }
    wr8(object_list_stale, 1);
    return next_command(a_in, 5);
}

/* Whether somebody of the party at $1A has this place (bits 3 and 4 of the flags). */
static bool place_is_taken(u8 place)
{
    u16 object = rd16(zero_word);

    do {
        if (in_party(object, field_scratch_1) && (rd8(object_flags + object) & 0x18) == place) {
            return true;
        }
        object += OBJECT_SIZE;
    } while (object != OBJECTS_END);
    return false;
}

/*
 * @routine C0:9EA2 EventFindFreePartyPlace
 * WHAT IT DOES: Finds the first place of a party that nobody has.
 * HOW: Goes through the sixteen characters once for each of the first three places;
 * if all are taken it is the fourth, looked at or not. Party 0 has no places.
 * WAITS: no.
 * Entry: the party's number. Exit: the place, 0 to 3, in bits 3 and 4.
 */
u16 EventFindFreePartyPlace(u16 party)
{
    u8 place;

    wr8(field_scratch_1, LO(party));
    if (LO(party) == 0) {
        return party;
    }
    for (place = 0; place < 0x18; place += 8) {
        if (!place_is_taken(place)) {
            break;
        }
    }
    return place;
}

/*
 * @routine C0:A36A EventSetPartyMap
 * WHAT IT DOES: Event command $79: says which map a party is on.
 * HOW: Writes the map number into the record of each of the party's characters.
 * WAITS: no.
 * Entry: the party, then the map in two bytes. Exit: what the script's next commands leave.
 */
u16 EventSetPartyMap(void)
{
    u16 object = rd16(zero_word);

    do {
        if (in_party(object, event_parameters)) {
            wr16(object_map + object, rd16(event_parameters + 1));
        }
        object += OBJECT_SIZE;
    } while (object != OBJECTS_END);
    return next_command(0, 4);
}

/*
 * @routine C0:A39A EventPlaceParty
 * WHAT IT DOES: Event command $7E: puts the active party on another tile of the same map.
 * HOW: Each member's old tile is freed if it was marked with that member, then the new
 * tile goes into the record as a tile and as a position in sixteenths of a tile. The
 * place is saved and a reload of the map is asked for ($58 and $84).
 * WAITS: no.
 * Entry: across and down in the bytes after the command. Exit: the script is left until the
 * next pass.
 */
u16 EventPlaceParty(void)
{
    u16 object;
    u8 tile;

    wr16(field_scratch_7, (u16)((rd16(event_parameters) & 0xFF) << 4));
    wr16(field_scratch_8, (u16)((rd16(event_parameters + 1) & 0xFF) << 4));
    object = rd16(zero_word);
    wr8(field_scratch_1 + 1, 0);
    do {
        if (in_party(object, party_number)) {
            u16 old_tile = rd16(object_tile_x + object);
            u8 marked_with = rd8(object_on_tile + old_tile);

            if (marked_with == rd8(field_scratch_1 + 1)) {
                wr8(object_on_tile + old_tile, 0xFF);
            }
            wr16(object_x + object, rd16(field_scratch_7));
            wr16(object_y + object, rd16(field_scratch_8));
            wr8(object_x_part + object, 0);
            wr8(object_y_part + object, 0);
            wr8(object_tile_x + object, rd8(event_parameters));
            wr8(object_tile_y + object, rd8(event_parameters + 1));
        }
        object += OBJECT_SIZE;
        /* Tiles are marked with twice the object's number. */
        inc8(field_scratch_1 + 1);
        inc8(field_scratch_1 + 1);
    } while (object != OBJECTS_END);

    wr8(field_same_map, 1);
    tile = rd8(event_parameters);
    wr8(arrival_tile_x, tile);
    wr8(camera_start_x, tile);
    tile = rd8(event_parameters + 1);
    wr8(arrival_tile_y, tile);
    wr8(camera_start_y, tile);
    wr8(map_wanted, 1);
    EventPassCommand(3);
    return rd8(event_pointer + 2);
}

/*
 * @routine C0:A441 EventRestoreParty
 * WHAT IT DOES: Event command $7B: makes the party in $055D the active one again.
 * HOW: The routine that swaps parties goes on to the next number, so the active party is
 * first set to one less. Nothing happens if it is the active one already.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventRestoreParty(u16 a_in)
{
    u16 a = a_in;
    u8 party = rd8(party_to_restore);

    if (party != rd8(party_number)) {
        party--;
        wr8(party_number, party);
        a = FieldSwitchParty(W(HI(a_in), party));
    }
    return next_command(a, 1);
}

/*
 * @routine C0:A570 EventRestorePartyOne
 * WHAT IT DOES: Event command $82: makes party 1 the one command $7B goes back to.
 * HOW: Writes 1 to $055D.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventRestorePartyOne(u16 a_in)
{
    wr8(party_to_restore, 1);
    return next_command(a_in, 1);
}
