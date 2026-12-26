/* party_switch.c: the party on the map: what it wears, who leads it, and changing to another. */
#include "battle/battle.h"
#include "field/field.h"
#include "field/field_frame.h"
#include "field/field_map.h"
#include "field/field_objects.h"
#include "input/pads.h"

static bool party_switch_ready;         /* $0762: the button that changes the party was seen up */

/*
 * @routine C0:6CF3 FieldGatherWornEffects
 * WHAT IT DOES: Works out what the present party's equipment does on the map: the battle's routine for one character
 * adds his part to worn.party_effects.
 */
void FieldGatherWornEffects(void)
{
    worn.party_effects = 0;
    for (u8 n = 0; n < CHARACTERS; n++) {
        if (objects[n].state.present && objects[n].state.party == game.party) {
            BattleDoorEquipmentStats(n);
        }
    }
}

/*
 * @routine C0:6D26 FieldCheckPartySwitch
 * WHAT IT DOES: Changes to the next party when the player presses Y, in the places where there is more than one
 * party.
 * HOW: Only while nothing else goes on and the leader stands on a whole tile. Holding the button changes the party
 * once.
 */
void FieldCheckPartySwitch(void)
{
    if (!event_flag(FLAG_PARTIES_CAN_SWITCH) || map_wanted || touch_state != TOUCH_NONE || event_running()
        || !object_on_whole_tile(leader_object())) {
        return;
    }
    if (!(buttons.held & BUTTON_Y)) {
        party_switch_ready = true;
    } else if (party_switch_ready) {
        party_switch_ready = false;
        FieldSwitchParty();
    }
}

/* The member of a party with the lowest place in it, OBJECT_NOBODY if it has none. */
static u8 first_of_party(u8 party)
{
    u8 first = OBJECT_NOBODY;

    for (u8 n = 0; n < CHARACTERS; n++) {
        const CharacterPlace *state = &objects[n].state;

        if (state->present && state->party == party
            && (first == OBJECT_NOBODY || state->slot < objects[first].state.slot)) {
            first = n;
        }
    }
    return first;
}

static void empty_places_behind_first(void)
{
    for (unsigned place = 1; place < PARTY_PLACES; place++) {
        party_objects[place] = OBJECT_NOBODY;
    }
}

/* The new leader is moved by what moved the old one, who is then moved by nothing. */
static void hand_over_movement(Object *leader, Object *old_leader)
{
    leader->movement = old_leader->movement;
    leader->movement_kept = old_leader->movement;
    old_leader->movement = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
    old_leader->movement_kept = (ObjectMovement){ .mover = MOVED_BY_NOTHING };
}

enum { PARTIES = 3 };                   /* numbered from 1 */

static u8 next_party(u8 party)
{
    return party >= PARTIES ? 1 : (u8)(party + 1);
}

/*
 * @routine C0:6D77 FieldSwitchParty
 * WHAT IT DOES: Hands control to the first of the three parties, from the wanted one on, that has anybody in it, and
 * has the map loaded again around its leader.
 * HOW: The floor the party left behind stands on is noted for it. If the new leader leads already, or no party has
 * anybody, nothing more is done. If he is on this map it is opened as it is, with the screen on him; if not, his own
 * map and tile are the ones to load. He goes on facing the way he does, on the floor he was left on.
 */
void FieldSwitchToParty(u8 wanted)
{
    Object *leader, *old_leader = leader_object();
    u8 first;

    game.party_levels[game.party] = party_level;
    for (unsigned tries = 1; tries < PARTIES && first_of_party(wanted) == OBJECT_NOBODY; tries++) {
        wanted = next_party(wanted);
    }
    first = first_of_party(wanted);
    if (first == OBJECT_NOBODY) {
        return;
    }
    game.party = wanted;
    party_objects[0] = first;
    leader = &objects[first];
    if (leader == old_leader) {
        return;
    }
    empty_places_behind_first();
    hand_over_movement(leader, old_leader);
    old_leader->look.facing_kept = old_leader->facing;

    map_change.how = OPEN_RUNS_SCRIPT;
    if (leader->map == map_number) {
        field_same_map = true;
        game.arrival = leader->tile;
        game.camera_place = leader->tile;
    } else {
        game.map = leader->map;
        game.map_flags = 0;
        game.arrival = (MapPlace){ (u8)(leader->x >> 12), (u8)(leader->y >> 12) };
        arrival_facing_kept = true;
    }
    FieldFadeOut();
    map_wanted = true;
    ObjectSavePlaces();
    arrival_level = game.party_levels[game.party] & FLOOR_EITHER;
}

const Object *field_next_leader(void)
{
    u8 party = next_party(game.party), first;

    while (party != game.party && first_of_party(party) == OBJECT_NOBODY) {
        party = next_party(party);
    }
    first = first_of_party(party);
    return party != game.party && first != OBJECT_NOBODY ? &objects[first] : NULL;
}

void FieldSwitchParty(void)
{
    FieldSwitchToParty(next_party(game.party));
}

/* Shows or hides an object, and with a character what the saved game has of him. */
static void set_shown(Object *object, bool shown)
{
    object->state.shown = shown;
    if (object_number(object) < CHARACTERS) {
        game.places[object_number(object)] = object->state;
    }
}

/*
 * @routine C0:6F67 FieldGatherParty
 * WHAT IT DOES: Puts every member of the present party on the leader's tile and makes the member with the lowest
 * place the one who is seen and moved.
 * HOW: If he is not the old leader he takes over how that one stood, looked and was moved, and the old one is
 * hidden. If the party has nobody, whoever was found last time is used.
 */
void FieldGatherParty(void)
{
    enum { WHOLE_DOTS = ~0xFF };
    Object *old_leader = leader_object();
    s32 x = old_leader->x & WHOLE_DOTS;
    s32 y = old_leader->y & WHOLE_DOTS;
    Object *leader;
    u8 first = OBJECT_NOBODY;

    for (u8 n = 0; n < CHARACTERS; n++) {
        Object *object = &objects[n];

        if (game.places[n].party != game.party) {
            continue;
        }
        object->x = x;
        object->y = y;
        object_leave_tile(object);
        if (first == OBJECT_NOBODY || game.places[n].slot < game.places[first].slot) {
            first = n;
        }
    }
    if (first != OBJECT_NOBODY) {
        party_objects[0] = first;
    }

    leader = &objects[party_objects[0]];
    leader->state.shown = true;
    if (leader != old_leader) {
        leader->tile = old_leader->tile;
        leader->upper_priority = old_leader->upper_priority;
        leader->lower_priority = old_leader->lower_priority;
        leader->look = old_leader->look;
        leader->direction = old_leader->direction;
        leader->facing = old_leader->facing;
        leader->pose = old_leader->pose;
        hand_over_movement(leader, old_leader);
        set_shown(old_leader, false);
        set_shown(leader, true);
    }
    empty_places_behind_first();
    object_order_stale = true;
}
