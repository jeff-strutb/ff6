/* object_order.c: the order in which map objects are handled: the party in front, then the rest. */
#include "field/field_map.h"
#include "field/field_objects.h"

Object objects[OBJECTS];
u8 object_order[OBJECTS];
u8 object_order_length;
bool object_order_stale;
u8 party_objects[PARTY_PLACES];

/* Empties a place of the party and all behind it. */
static void empty_places_from(unsigned place)
{
    for (; place < PARTY_PLACES; place++) {
        party_objects[place] = OBJECT_NOBODY;
    }
}

static bool has_party_place(u8 number)
{
    for (unsigned place = 0; place < PARTY_PLACES; place++) {
        if (party_objects[place] == number) {
            return true;
        }
    }
    return false;
}

static bool in_active_party(const Object *object)
{
    return object->state.party == game.party;
}

static void put_in_order(u8 number)
{
    object_order[object_order_length++] = number;
}

/*
 * @routine C0:70D8 ObjectLeavePartyPlace
 * WHAT IT DOES: Takes an object out of the places of the shown party, and with it all who are behind it.
 */
void ObjectLeavePartyPlace(const Object *object)
{
    for (unsigned place = 0; place < PARTY_PLACES; place++) {
        if (party_objects[place] == object_number(object)) {
            empty_places_from(place);
            return;
        }
    }
}

/*
 * @routine C0:714A ObjectBuildOrder
 * WHAT IT DOES: Makes the list of objects that are handled from now on: the shown party in its order, its other
 * members, the camera, the remaining characters who are on this map, and the map's own objects that are present.
 * HOW: A place of the party whose object is not present is emptied together with those behind it. Members of the
 * active party are noted as being on this map. Characters of no party are always taken.
 */
void ObjectBuildOrder(void)
{
    object_order_length = 0;

    for (unsigned place = 0; place < PARTY_PLACES; place++) {
        Object *object = &objects[party_objects[place]];

        if (party_objects[place] == OBJECT_NOBODY) {
            continue;
        }
        if (!object->state.present) {
            empty_places_from(place);
            break;
        }
        if (in_active_party(object)) {
            object->map = map_number;
            put_in_order(party_objects[place]);
        }
    }
    for (u8 n = 0; n < CHARACTERS; n++) {
        if (!has_party_place(n) && objects[n].state.present && in_active_party(&objects[n])) {
            objects[n].map = map_number;
            put_in_order(n);
        }
    }
    put_in_order(OBJECT_CAMERA);
    for (u8 n = 0; n < CHARACTERS; n++) {
        const Object *object = &objects[n];

        if (object->state.present
            && (object->state.party == 0 || (!in_active_party(object) && object->map == map_number))) {
            put_in_order(n);
        }
    }
    for (u8 n = OBJECT_MAP_FIRST; n < OBJECT_CAMERA; n++) {
        if (objects[n].state.present) {
            put_in_order(n);
        }
    }
    object_order_stale = false;
}
