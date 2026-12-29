/* party_lineup.c: who fights for the party, and in which of the four places. */
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/battle_script.h"
#include "battle/kefka_judgment.h"
#include "data/btlgfx_party_tables.h"
#include "menu/menu.h"

u8 members_of_battle;

enum { PICTURE_HIS_OWN = 0xFF };

/* Somebody in a place, before he is brought in. */
typedef struct Seat {
    u8 character;                       /* NOBODY for an empty place */
    u8 picture;                         /* set of pictures, or PICTURE_HIS_OWN */
    bool comes_later;
    bool as_enemy;
} Seat;

/* The last battle: whoever still stands from the stage before stays, and the rest come in the order the player gave. */
static void fill_from_order(Seat seats[MEMBERS])
{
    for (int place = 0; place < MEMBERS; place++) {
        if (seats[place].character != NOBODY) {
            continue;
        }
        for (int next = 0; next < LAST_BATTLE_FIGHTERS; next++) {
            u8 who = last_battle_order[next];

            if (who != NOTHING) {
                last_battle_order[next] = NOTHING;
                seats[place].character = game.characters[who].number;
                break;
            }
        }
    }
}

/* Any common battle: the members of the party that walks the map, each in his own place. */
static void gather_party(Seat seats[MEMBERS])
{
    enum { PEOPLE_WITH_GAU = 10, LAST_MONSTER = MONSTERS - 1 };
    int count = 0;

    for (int n = CHARACTERS - 1; n >= 0; n--) {
        if (game.places[n].party == game.party) {
            seats[game.places[n].slot].character = game.characters[n].number;
            count++;
        }
    }
    /* Gau cannot come when he is in the game's roster already, or there is no room for him. */
    if (event_flag(FLAG_ROSTER_LEVEL + CHARACTER_GAU) || formation_record.monsters[LAST_MONSTER] != EMPTY_PLACE
        || count >= MEMBERS) {
        battle_request.flags &= (u8)~BATTLE_GAU_MAY_COME;
    }
    if (battle_request.flags & BATTLE_GAU_MAY_COME) {
        battle_record.people = PEOPLE_WITH_GAU;
        battle_record.own_people = true;
    }
}

/* The place of somebody already there, or else the first free one; -1 for neither. */
static int place_for(const Seat seats[MEMBERS], u8 who)
{
    for (int place = MEMBERS - 1; place >= 0; place--) {
        if (seats[place].character == who) {
            return place;
        }
    }
    for (int place = 0; place < MEMBERS; place++) {
        if (seats[place].character == NOBODY) {
            return place;
        }
    }
    return -1;
}

/* People the battle itself brings. */
static void add_guests(Seat seats[MEMBERS])
{
    enum { NO_SCRIPT_OF_HIS = 0xFF, GUESTS_SCRIPTS = 0x100 };
    const PartyBattle *people = &party_battles[battle_record.people];

    if (people->replaces_party) {
        for (int place = 0; place < MEMBERS; place++) {
            seats[place].character = NOBODY;
        }
    }
    for (unsigned n = 0; n < COUNT(people->guests); n++) {
        int place;

        if (people->guests[n].character == NOTHING) {
            continue;
        }
        place = place_for(seats, people->guests[n].character);
        if (place < 0) {
            continue;
        }
        members_of_battle |= (u8)battler_bit((u8)place);
        seats[place] = (Seat){
            .character = people->guests[n].character, .picture = people->guests[n].picture,
            .comes_later = people->guests[n].comes_later, .as_enemy = people->guests[n].as_enemy
        };
        if (people->guests[n].script != NO_SCRIPT_OF_HIS) {
            BattleFindMonsterScripts((u16)(GUESTS_SCRIPTS + people->guests[n].script), (u8)place);
        }
    }
}

/* The place of a character in game.characters, or NOTHING. */
static u8 record_of(u8 who)
{
    for (u8 record = 0; record < CHARACTERS; record++) {
        if (game.characters[record].number == who) {
            return record;
        }
    }
    return NOTHING;
}

/* What the battle needs from the record of the one in a place. Who has no record cannot come. */
static void seat_member(const Seat *seat, u8 member)
{
    enum { CAN_WEAR = 14 };             /* the first fourteen characters have a bit among an item's wearers */
    u8 who = seat->character;
    u8 record = who == NOBODY ? NOTHING : record_of(who);
    Battler *battler = &battlers[member];
    MemberLook *look = &member_looks[member];
    const Character *character;

    battler->record = record;
    battler->character = record == NOTHING ? NOBODY : who;
    if (record == NOTHING) {
        return;
    }
    character = &game.characters[record];
    battler->wearer_bit = who < CAN_WEAR ? (u16)(1u << who) : 0;
    if (!seat->comes_later) {
        fighter_marks[member] |= MARK_HERE;
    }
    if (seat->as_enemy) {
        party_as_enemies |= battler_bit(member);
    }
    if (game.places[record].back_row) {
        fighter_marks[member] |= MARK_BACK_ROW;
    }
    look->picture = seat->picture == PICTURE_HIS_OWN ? character->sprite : seat->picture;
    look->character = who;
    for (int letter = 0; letter < NAME_LETTERS; letter++) {
        look->name[letter] = character->name[letter];
    }
}

/*
 * @routine C2:2F2F BattleLineUpParty
 * @routine C2:30DC BattleFindCharacterRecord
 * WHAT IT DOES: Puts the party in its four places and brings in each member's name, picture and row.
 * HOW: In the last battle those still standing stay and the order the player gave fills up, stage after stage. In the
 * colosseum there is the one fighter. Else it is the party that walks the map. Last, a battle may bring its own people,
 * who replace or join the party and may have a picture and a monster's script of their own; one of them may not be
 * there yet, or fight for the other side.
 */
void BattleLineUpParty(void)
{
    enum { COLOSSEUM_SHADOW = 0x23E, COLOSSEUM_RIVAL = 0x23F };     /* the bonus content's battles come after them */
    Seat seats[MEMBERS];

    for (int member = 0; member < MEMBERS; member++) {
        seats[member] = (Seat){ .character = battlers[member].character, .picture = PICTURE_HIS_OWN };
    }
    members_of_battle = 0;
    if (last_battle) {
        fill_from_order(seats);
    } else if (first_battle == COLOSSEUM_SHADOW || first_battle == COLOSSEUM_RIVAL) {
        seats[0].character = colosseum.fighter;
        members_of_battle = (u8)battler_bit(0);
        colosseum_match = true;
    } else if (BattleIsJudgment()) {
        for (int place = 0; place < MEMBERS; place++) {
            seats[place].character = BattleJudgmentFighter(place);
        }
    } else {
        gather_party(seats);
    }
    if (battle_record.own_people) {
        add_guests(seats);
    }
    for (int member = MEMBERS - 1; member >= 0; member--) {
        seat_member(&seats[member], (u8)member);
    }
}
