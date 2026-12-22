/* Who fights for the party, and in which of the four places. */
#include "ff6.h"

enum { NOBODY = 0xFF, PLACES = 8, CHARACTERS = 16, CHARACTER_RECORD = 37 };

/* Later tiers of the last battle: the empty places are filled from the order the player gave. */
static void fill_from_order(void)
{
    enum { ORDER = 12 };

    for (int place = 0; place < PLACES; place += 2) {
        wr8(place_record + place, 0xFF);
        if (rd8(battler_character + place) != NOBODY) {
            continue;
        }
        for (int next = 0; next < ORDER; next++) {
            u8 who = rd8(menu_answer + next);

            if (who != NOBODY) {
                u16 record;

                wr8(menu_answer + next, NOBODY);
                record = BattleMultiplyBytes(W(who, CHARACTER_RECORD));
                wr8(battler_character + place, rd8(character_number + record));
                break;
            }
        }
    }
}

/* Any common battle: the members of the party that walks the map, each in the place his flags give. */
static void gather_party(void)
{
    for (int i = CHARACTERS - 1; i >= 0; i--) {
        u8 flags = rd8(character_flags + i);
        u8 place = (flags & 0x18) >> 2;

        wr8(states_to_set_2, flags);
        if ((flags & 7) != rd8(party_number)) {
            continue;
        }
        inc8(states_to_set_1);
        wr8(battler_character + place, BattleFindCharacterRecord((u8)i).a);
    }
    /* The special meeting: not with bit 3 of $1EDF, a sixth monster, or a full party. */
    if ((rd8(battler_joined_marks) & 0x08) || rd8(formation_record + 7) != 0xFF || rd8(states_to_set_1) >= 4) {
        clear8(battle_request_flags, 0x01);
    }
    if (rd8(battle_request_flags) & 0x01) {
        wr8(battle_guest_record, 0x0A);
        set8(battle_options, 0x80);
    }
}

/* The place of somebody already there, or else the first free one; negative for neither. */
static int place_for(u8 who)
{
    for (int place = PLACES - 2; place >= 0; place -= 2) {
        if (rd8(battler_character + place) == who) {
            return place;
        }
    }
    for (int place = 0; place < PLACES; place += 2) {
        if (rd8(battler_character + place) == NOBODY) {
            return place;
        }
    }
    return -1;
}

/* People the battle itself brings, from its 24 byte record: a byte of options, then 5 bytes for each. */
static void add_guests(void)
{
    enum { GUEST_RECORD = 24, GUESTS = 4, GUEST = 5 };
    u16 record = BattleMultiplyBytes(W(rd8(battle_guest_record), GUEST_RECORD));

    if (rd8(party_battle_records + record) & 0x80) {
        for (int place = PLACES - 2; place >= 0; place -= 2) {
            wr8(battler_character + place, NOBODY);
        }
    }
    for (int i = 0; i < GUESTS; i++, record = (u16)(record + GUEST)) {
        u8 who = rd8(party_battle_records + 4 + record);
        u8 script;
        int place;

        if (who == NOBODY) {
            continue;
        }
        place = place_for(who & 0x3F);
        if (place < 0) {
            continue;
        }
        set8(act_targets, rd8(battler_bit + place));
        wr16(battler_character + place, rd16(party_battle_records + 4 + record));
        script = rd8(party_battle_records + 6 + record);
        if (script != 0xFF) {
            BattleFindMonsterScripts(W(1, script), (u16)place);
        }
    }
}

/* What the battle needs from the saved record of the one in a place. */
static void seat_member(int place)
{
    u8 who = rd8(battler_character + place);
    u8 figure = (u8)(place << 4);

    if (who == NOBODY) {
        return;
    }
    if (!(who & 0x80)) {
        inc8(fighter_marks + place);
    }
    if (who & 0x40) {
        set8(party_as_enemies, rd8(battler_bit + place));
    }
    who &= 0x3F;
    wr8(battler_character + place, who);
    for (int i = CHARACTERS - 1; i >= 0; i--) {
        u8 row = rd8(character_flags + i) & 0x20;
        struct r_a8_y16 found;
        u16 record, word;
        u8 picture;

        wr8(states_to_set_2, row);
        found = BattleFindCharacterRecord((u8)i);
        if (found.a != who) {
            continue;
        }
        record = found.y;
        wr8(fighter_marks_2 + place, row);
        picture = rd8(place_record + place);
        wr8(place_record + place, (u8)i);
        if (picture == 0xFF) {
            picture = rd8(character_sprite + record);
        }
        wr8(party_display_records + figure, picture);
        wr8(party_display_records + 24 + figure, who);
        wr16(party_display_records + 1 + figure, rd16(character_name + record));
        wr16(party_display_records + 3 + figure, rd16(character_name + 2 + record));
        word = rd16(character_name + 4 + record);
        wr16(party_display_records + 5 + figure, word);
        /* From the fifteenth on there is no bit: the last two letters of the name go there instead. */
        if (who < 14) {
            word = (u16)(1u << who);
        }
        wr16(member_character_bit + place, word);
        wr16(member_record + place, record);
    }
}

/*
 * @routine C2:2F2F BattleLineUpParty
 * WHAT IT DOES: Puts the party in its four places and brings in each member's name, picture and row.
 * HOW: Four sources. In the later tiers of the last battle ($3EE0 is 0) those still standing stay and the
 * order at $0205 fills up. In the arena (battles from $23E) the one fighter is at $0208. Else it is the
 * party that walks the map. Last, a battle may bring its own people (top bit of $2F49), who replace or
 * join the party, may have a picture and a monster's script of their own, and are marked in $B8. A number
 * with the top bit is not there yet, one with bit 6 fights for the other side ($3A40). Characters are
 * looked up by number among the 16 records of 37 bytes at $1600. The character bit in $3A20 is only made
 * for the first fourteen; for the rest two letters of the name land there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleLineUpParty(void)
{
    enum { FIRST_ARENA_BATTLE = 0x023E };

    wr8(states_to_set_1, 0);
    wr8(act_targets, 0);
    if (rd8(not_last_battle) == 0) {
        fill_from_order();
    } else if (rd16(first_battle) >= FIRST_ARENA_BATTLE) {
        wr8(battler_character, rd8(colosseum_fighter));
        set8(act_targets, 0x01);
        dec8(colosseum_match);
    } else {
        gather_party();
    }
    if (rd8(battle_options) & 0x80) {
        add_guests();
    }
    for (int place = PLACES - 2; place >= 0; place -= 2) {
        seat_member(place);
    }
}

/*
 * @routine C2:30DC BattleFindCharacterRecord
 * WHAT IT DOES: Finds a character's saved record and says who is in it.
 * HOW: Its number times 37.
 * WAITS: no.
 * Entry: the record's number, 0 to 15. Exit: the character's number, and the offset from $1600 in Y.
 */
struct r_a8_y16 BattleFindCharacterRecord(u8 number)
{
    u16 record = BattleMultiplyBytes(W(number, CHARACTER_RECORD));

    return (struct r_a8_y16){ rd8(character_number + record), record };
}
