/* The order in which map objects are handled: the party in front, then the rest. */
#include "ff6.h"

enum {
    OBJECT_SIZE = 0x29,
    CHARACTER_OBJECTS_END = 16 * OBJECT_SIZE,
    CAMERA = 0x07B0,    /* the object the screen can follow in the party's place */
    NO_OBJECT = 0x07D9, /* the offset that stands for an empty place */
    PLACES = 4,
    CHARACTERS_TWICE = 16 * 2,
    OBJECTS_TWICE = 48 * 2,
    PRESENT = 0x40,
    PARTY = 0x07
};

/* The four places of the party that is shown, first one first. */
static const u32 party_place[PLACES] = { party_objects, party_objects + 2, party_objects + 4, (party_objects + 6) };

/* Empties a place and all behind it. */
static void empty_places_from(int place)
{
    for (; place < PLACES; place++) {
        wr16(party_place[place], NO_OBJECT);
    }
}

static bool has_party_place(u16 object)
{
    int place;

    for (place = 0; place < PLACES; place++) {
        if (rd16(party_place[place]) == object) {
            return true;
        }
    }
    return false;
}

static bool in_active_party(u16 object)
{
    u8 party = rd8(object_flags + object) & PARTY;

    return party == rd8(party_number);
}

/* Notes in the object which map it is on: the one shown now. */
static void put_on_this_map(u16 object)
{
    wr8(object_map + object, rd8(map_number));
    wr8(object_map + 1 + object, rd8(map_number + 1));
}

/* Adds the object with this doubled number to the list being written. */
static void list_object(u16 twice)
{
    wr8(WMDATA, rd8(object_offsets + twice));
    wr8(WMDATA, rd8(object_offsets + 1 + twice));
    inc8(field_scratch_1 + 1);
}

/*
 * @routine C0:70D8 ObjectLeavePartyPlace
 * WHAT IT DOES: Takes an object out of the four places of the shown party.
 * HOW: Looks for it from the first place on, and empties the place it has together with
 * every place behind it. An object without a place changes nothing.
 * WAITS: no.
 * Entry: the object's offset. Exit: nothing.
 */
void ObjectLeavePartyPlace(u16 object)
{
    int place;

    for (place = 0; place < PLACES; place++) {
        if (rd16(party_place[place]) == object) {
            empty_places_from(place);
            return;
        }
    }
}

/*
 * @routine C0:711D ObjectPartyToThisMap
 * WHAT IT DOES: Marks every present character of the active party as being on the current
 * map. Nothing calls it.
 * HOW: Goes through the sixteen character objects and copies the map word at $82 to
 * $088D of each that is present and has the active party's number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectPartyToThisMap(void)
{
    u16 object;

    for (object = rd16(zero_word); object != CHARACTER_OBJECTS_END; object = (u16)(object + OBJECT_SIZE)) {
        if ((rd8(object_flags + object) & PRESENT) && in_active_party(object)) {
            wr16(object_map + object, rd16(map_number));
        }
    }
}

/*
 * @routine C0:714A ObjectBuildOrder
 * WHAT IT DOES: Makes the list of objects that are handled from now on: the shown party in
 * its order, its other members, the camera, the remaining characters that are on this
 * map, and the map's own objects that are present.
 * HOW: Writes offsets to $0803 through the work RAM port and counts them in $1B. A party
 * place whose object is not present is emptied together with those behind it. Members of
 * the active party are noted as being on this map on the way. Characters of no party
 * are always taken, those of another party only if their map is this one. The count
 * doubled goes to $DD, and the wish for a new list at $0798 is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectBuildOrder(void)
{
    int place;
    u16 twice;

    wr16(WMADDL, PTR(leader_object));
    wr8(WMADDH, 0);
    wr8(field_scratch_1 + 1, 0);

    for (place = 0; place < PLACES; place++) {
        u16 object = rd16(party_place[place]);

        if (object == NO_OBJECT) {
            continue;
        }
        if (!(rd8(object_flags + object) & PRESENT)) {
            empty_places_from(place);
            break;
        }
        if (in_active_party(object)) {
            put_on_this_map(object);
            wr8(WMDATA, rd8(party_place[place]));
            wr8(WMDATA, rd8(party_place[place] + 1));
            inc8(field_scratch_1 + 1);
        }
    }

    for (twice = rd16(zero_word); twice != CHARACTERS_TWICE; twice = (u16)(twice + 2)) {
        u16 object = rd16(object_offsets + twice);

        if (has_party_place(object) || !(rd8(object_flags + object) & PRESENT)) {
            continue;
        }
        if (in_active_party(object)) {
            u8 half;

            put_on_this_map(object);
            half = rd8(object_offsets + twice);
            wr8(WMDATA, half);
            wr8(field_scratch_2, half);
            half = rd8(object_offsets + 1 + twice);
            wr8(WMDATA, half);
            wr8(field_scratch_2 + 1, half);
            inc8(field_scratch_1 + 1);
        }
    }

    wr8(WMDATA, LO(CAMERA));
    wr8(WMDATA, HI(CAMERA));
    inc8(field_scratch_1 + 1);

    for (twice = rd16(zero_word); twice != CHARACTERS_TWICE; twice = (u16)(twice + 2)) {
        u16 object = rd16(object_offsets + twice);
        u8 party;

        if (!(rd8(object_flags + object) & PRESENT)) {
            continue;
        }
        party = rd8(object_flags + object) & PARTY;
        if (party != 0) {
            u16 map;

            if (party == rd8(party_number)) {
                continue;
            }
            map = rd16(object_map + object);
            if (map != rd16(map_number)) {
                continue;
            }
        }
        list_object(twice);
    }

    for (twice = CHARACTERS_TWICE; twice != OBJECTS_TWICE; twice = (u16)(twice + 2)) {
        if (rd8(object_flags + rd16(object_offsets + twice)) & PRESENT) {
            list_object(twice);
        }
    }

    wr8(object_list_length, (u8)(rd8(field_scratch_1 + 1) << 1));
    wr8(object_list_stale, 0);
}
