/* The party on the map: what it wears, who leads it, and changing to another. */
#include "ff6.h"

enum {
    OBJECT_BYTES = 0x29,
    CHARACTERS = 16,
    CHARACTERS_END = CHARACTERS * OBJECT_BYTES,
    NOBODY = 0x07D9,        /* the spare object that stands for an empty place */
    /* An object's first flag byte, and the character flags at $1850 */
    IN_USE = 0x40,
    SHOWN = 0x80,
    PLACE_BITS = 0x18,      /* place in the party, 0 to 3, times 8 */
    PARTY_BITS = 0x07,
    PAST_LAST_PLACE = 0x20
};

/*
 * @routine C0:6CF3 FieldGatherWornEffects
 * WHAT IT DOES: Works out what the present party's equipment does on the map.
 * HOW: Clears the byte of effects at $11DF, then calls the equipment routine of the
 * battle bank for each character who is in use and in the present party.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 FieldGatherWornEffects(void)
{
    wr8(party_worn_effects, 0);
    u16 object = rd16(zero_word);
    wr8(field_scratch_1 + 1, 0);
    do {
        if (rd8(object_flags + object) & IN_USE) {
            u8 party = rd8(object_flags + object) & PARTY_BITS;
            if (party == rd8(party_number)) {
                (void)BattleDoorEquipmentStats(rd8(field_scratch_1 + 1));
            }
        }
        object = (u16)(object + OBJECT_BYTES);
        inc8(field_scratch_1 + 1);
    } while (object != CHARACTERS_END);
    return 0;
}

/*
 * @routine C0:6D26 FieldCheckPartySwitch
 * WHAT IT DOES: Changes to the next party when the player presses Y, in the places
 * where there is more than one party.
 * HOW: Goes on only if the event flag that allows it is set, no map is being
 * loaded, no object has been run into, no event is running (its pointer rests at
 * CA:0000) and the leader stands exactly on a square. $0762 remembers that the
 * button was seen up, so holding it changes the party once.
 * WAITS: no.
 * Entry: a, only its high byte counts. Exit: the high byte as given with the last
 * byte looked at, or what the change of party hands back.
 */
u16 FieldCheckPartySwitch(u16 a)
{
    enum { SWITCH_ALLOWED = 0x40, BUTTON_Y = 0x40, NO_EVENT_BANK = 0xCA };
    u8 high = HI(a);

    if ((rd8(event_flags + 57) & SWITCH_ALLOWED) == 0) {
        return W(high, 0);
    }
    u8 seen = rd8(map_wanted);
    if (seen != 0) {
        return W(high, seen);
    }
    seen = rd8(touch_state);
    if (seen != 0) {
        return W(high, seen);
    }
    if (rd16(event_pointer) != 0) {
        return W(high, 0);
    }
    seen = rd8(event_pointer + 2);
    if (seen != NO_EVENT_BANK) {
        return W(high, seen);
    }

    u16 leader = rd16(leader_object);
    seen = rd8(object_x_part + leader);
    if (seen != 0) {
        return W(high, seen);
    }
    seen = rd8(object_x + leader) & 0x0F;
    if (seen != 0) {
        return W(high, seen);
    }
    seen = rd8(object_y_part + leader);
    if (seen != 0) {
        return W(high, seen);
    }
    seen = rd8(object_y + leader) & 0x0F;
    if (seen != 0) {
        return W(high, seen);
    }

    if ((rd8(pad_high) & BUTTON_Y) == 0) {
        wr8(party_switch_ready, 1);
        return W(high, 1);
    }
    seen = rd8(party_switch_ready);
    if (seen == 0) {
        return W(high, 0);
    }
    wr8(party_switch_ready, 0);
    return FieldSwitchParty(W(high, seen));
}

/* Starts the new party on the level of the map it was left on. */
static u16 restore_level(void)
{
    u16 left = ObjectSavePlaces();
    u16 party = W(HI(left), rd8(party_number));
    u8 level = rd8(saved_party_levels + party) & 3;
    wr8(arrival_level, level);
    return W(HI(left), level);
}

/*
 * @routine C0:6D77 FieldSwitchParty
 * WHAT IT DOES: Hands control to the next of the three parties that has anybody in
 * it, and has the map loaded again around its leader.
 * HOW: Notes the level the present party stands on, steps the party number round
 * 1, 2, 3, and looks among the 16 characters for the new party's member with the
 * lowest place; with none it steps on again. If that is the leader already nothing
 * more is done. Otherwise the new leader takes over the old one's way of being
 * moved, and the old one's drawn facing is made the one it stands in. If the new
 * leader is on this map, the map's scrolling starts from its square; if not, its own
 * map and square are the ones to load. The screen starts to fade out, and $84
 * asks for the load.
 * With all three parties empty the original goes round for ever.
 * WAITS: no.
 * Entry: a, only its high byte counts (high byte of the first index by party).
 * Exit: 0, or the new party's level if the leader changed.
 */
u16 FieldSwitchParty(u16 a)
{
    enum { PARTIES = 3, LOAD_WITH_THIS_PLACE = 0x80, FACING_KEPT = 0x80 };
    u8 high = HI(a);

    do {
        u16 party = W(high, rd8(party_number));
        wr8(saved_party_levels + party, rd8(party_level));
        u8 next = (u8)(rd8(party_number) + 1);
        if (next == PARTIES + 1) {
            next = 1;
        }
        wr8(party_number, next);

        wr8(field_scratch_1, PAST_LAST_PLACE);
        wr16(party_objects, NOBODY);
        u16 object = rd16(zero_word);
        do {
            if (rd8(object_flags + object) & IN_USE) {
                u8 of_party = rd8(object_flags + object) & PARTY_BITS;
                if (of_party == rd8(party_number)) {
                    u8 place = rd8(object_flags + object) & PLACE_BITS;
                    if (place < rd8(field_scratch_1)) {
                        wr8(field_scratch_1, place);
                        wr16(party_objects, object);
                    }
                }
            }
            object = (u16)(object + OBJECT_BYTES);
        } while (object != CHARACTERS_END);
        high = 0;
    } while (rd16(party_objects) == NOBODY);

    u16 leader = rd16(party_objects);
    if (leader == rd16(leader_object)) {
        return 0;
    }
    wr16(party_objects + 2, NOBODY);
    wr16(party_objects + 4, NOBODY);
    wr16(party_objects + 6, NOBODY);

    u16 old_leader = rd16(leader_object);
    u8 movement = rd8(object_movement + old_leader);
    wr8(object_movement + leader, movement);
    wr8(object_movement_kept + leader, movement);
    wr8(object_movement + old_leader, 0);
    wr8(object_movement_kept + old_leader, 0);
    wr8(field_scratch_1, (u8)(rd8(object_facing + old_leader) << 3));
    u8 flags = rd8(object_look + old_leader) & 0xE7;
    flags |= rd8(field_scratch_1);
    wr8(object_look + old_leader, flags);

    u16 map = rd16(object_map + leader);
    if (map == rd16(map_number)) {
        wr8(field_same_map, 1);
        wr8(map_open_flags, LOAD_WITH_THIS_PLACE);
        u8 column = rd8(object_tile_x + leader);
        wr8(arrival_tile_x, column);
        wr8(camera_start_x, column);
        u8 row = rd8(object_tile_y + leader);
        wr8(arrival_tile_y, row);
        wr8(camera_start_y, row);
        FieldFadeOut();
        wr8(map_wanted, 1);
        return restore_level();
    }

    wr8(map_open_flags, LOAD_WITH_THIS_PLACE);
    wr16(map_next, rd16(object_map + leader));
    wr8(arrival_tile_x, (u8)(rd16(object_x + leader) >> 4));
    wr8(arrival_tile_y, (u8)(rd16(object_y + leader) >> 4));
    FieldFadeOut();
    wr8(arrival_facing, FACING_KEPT);
    wr8(map_wanted, 1);
    return restore_level();
}

/* The character number of an object, by the hardware's division; the flags are
   changed while it works. */
static void set_shown(u16 object, bool shown)
{
    wr16(WRDIVL, object);
    wr8(WRDIVB, OBJECT_BYTES);
    u8 flags = rd8(object_flags + object);
    flags = shown ? flags | SHOWN : flags & (u8)~SHOWN;
    wr8(object_flags + object, flags);
    u16 character = rd16(RDDIVL);
    wr8(character_flags + character, flags);
}

/* Gives one object the two priority bits of another in one attribute byte. */
static void copy_priority(u32 attributes, u16 to, u16 from)
{
    wr8(field_scratch_1, rd8(attributes + from) & 0x30);
    u8 kept = rd8(attributes + to) & 0xCF;
    kept |= rd8(field_scratch_1);
    wr8(attributes + to, kept);
}

/*
 * @routine C0:6F67 FieldGatherParty
 * WHAT IT DOES: Puts every member of the present party on the leader's square and
 * makes the member with the lowest place the one who is seen and moved.
 * HOW: Goes through the characters' flags at $1850. Each member gets the old
 * leader's place in pixels, and is taken out of the map of who stands where at the
 * square it had. If the new leader is not the old one, it takes over the old one's
 * square, priority, facing, pose and way of being moved; the old one is hidden. Both
 * flag bytes are also copied back to $1850, with the character number got by
 * dividing the object's offset. The other three places of the party are emptied,
 * and $0798 asks for the list of drawn objects to be made again.
 * If the party has nobody, whoever was found last time ($07FB) is used.
 * WAITS: no.
 * Entry: nothing. Exit: 1.
 */
u16 FieldGatherParty(void)
{
    u16 old_leader = rd16(leader_object);
    wr16(field_scratch_3, old_leader);
    wr16(field_scratch_7, rd16(object_x + old_leader));
    wr16(field_scratch_8, rd16(object_y + old_leader));
    wr8(field_scratch_1, PAST_LAST_PLACE);

    u16 object = rd16(zero_word);
    u16 character = object;
    do {
        u8 party = rd8(character_flags + character) & PARTY_BITS;
        if (party == rd8(party_number)) {
            wr16(object_x + object, rd16(field_scratch_7));
            wr16(object_y + object, rd16(field_scratch_8));
            wr16(field_scratch_4, rd16(object_tile_x + object));
            wr8(object_x_part + object, 0);
            wr8(object_y_part + object, 0);
            wr8(object_on_tile + rd16(field_scratch_4), 0xFF);
            u8 place = rd8(character_flags + character) & PLACE_BITS;
            if (place < rd8(field_scratch_1)) {
                wr8(field_scratch_1, place);
                wr16(party_objects, object);
            }
        }
        object = (u16)(object + OBJECT_BYTES);
        character++;
    } while (character != CHARACTERS);

    u16 leader = rd16(party_objects);
    set8(object_flags + leader, SHOWN);
    if (leader != rd16(field_scratch_3)) {
        old_leader = rd16(field_scratch_3);
        wr16(object_tile_x + leader, rd16(object_tile_x + old_leader));
        copy_priority(object_upper_attributes, leader, old_leader);
        copy_priority(object_lower_attributes, leader, old_leader);
        wr8(object_look + leader, rd8(object_look + old_leader));
        wr8(object_direction + leader, rd8(object_direction + old_leader));
        wr8(object_facing + leader, rd8(object_facing + old_leader));
        wr8(object_pose + leader, rd8(object_pose + old_leader));
        u8 movement = rd8(object_movement + old_leader);
        wr8(object_movement + leader, movement);
        wr8(object_movement_kept + leader, movement);
        wr8(object_movement + old_leader, 0);
        wr8(object_movement_kept + old_leader, 0);
        set_shown(old_leader, false);
        set_shown(leader, true);
    }

    wr16(party_objects + 2, NOBODY);
    wr16(party_objects + 4, NOBODY);
    wr16(party_objects + 6, NOBODY);
    wr8(object_list_stale, 1);
    return 1;
}
