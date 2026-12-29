/* party_battle_setup.c: the start of a battle: which members are to be seen, what places it gives them, the song. */
#include <string.h>

#include "battle/battle_script.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"
#include "sound/sound.h"
#include "system/game.h"

u8 members_seen, members_turned_round;
u8 member_menu_sound[MEMBERS];
GivenPlace member_places_given[MEMBERS];

/* What an entry of the battle's record says of the member it is for. */
static void set_guest(u8 member, const PartyGuest *guest)
{
    u8 bit = (u8)(1u << member);

    if (guest->character != NOTHING) {
        if (guest->as_enemy) {
            members_turned_round |= bit;
        }
        if (guest->comes_later) {
            members_seen &= (u8)~bit;
        }
    }
    if (guest->has_place) {
        member_places_given[member] = (GivenPlace){
            .given = true, .ground_x = (s16)guest->ground_x, .y = (s16)guest->y
        };
    }
}

/*
 * @routine C2:BE6E BattleGfxPlacePartyByRecord
 * WHAT IT DOES: Places the party's members as a battle's record says, and notes who is turned round and who is out of
 * sight.
 * HOW: The entries are for the characters they name, wherever those stand in the party; or, with replaces_party, for
 * its four places in order.
 */
static void BattleGfxPlacePartyByRecord(const PartyBattle *record)
{
    for (u8 n = 0; n < PARTY_BATTLE_GUESTS; n++) {
        const PartyGuest *guest = &record->guests[n];

        if (record->replaces_party) {
            set_guest(n, guest);
            continue;
        }
        if (guest->character == NOTHING) {
            return;
        }
        for (u8 member = 0; member < MEMBERS; member++) {
            if (member_looks[member].character == guest->character) {
                set_guest(member, guest);
                break;
            }
        }
    }
}

/*
 * @routine C2:BD43 BattleGfxSetUpParty
 * WHAT IT DOES: Works out at the start of a battle who of the party is to be seen and where, and starts the battle's
 * song.
 * HOW: A battle with a record of its own takes background, enemies to be seen, song and members from it. The song is
 * the record's, or the one the battle asks for by its number, if it asks for any. A guest without a figure is not
 * seen.
 */
void BattleGfxSetUpParty(void)
{
    enum { NO_FIGURE = 0x2F, SOUND_COMMAND_82 = 0x82 };
    const PartyBattle *record = &party_battles[battle_record.people];
    bool keeps_song = (battle_request.flags & BATTLE_KEEPS_SONG) != 0;
    u8 song = NOTHING;

    members_turned_round = 0;
    members_seen = 0xFF;
    memset(member_places_given, 0, sizeof member_places_given);
    if (battle_record.own_people) {
        if (record->background != NOTHING) {
            battle_background_shown = record->background;
        }
        monsters_in_reach = record->enemies_seen;
        song = record->song;
        BattleGfxPlacePartyByRecord(record);
    }
    for (u8 member = 0; member < MEMBERS; member++) {
        member_figures[member].has_own_place = member_places_given[member].given;
        if (member_looks[member].character == NO_FIGURE) {
            members_seen &= (u8)~(1u << member);
        }
    }

    if (song == NOTHING) {
        song = battle_songs[battle_record.song];
    }
    if (!keeps_song) {
        if (!battle_record.keeps_song && song != SOUND_NO_SONG) {
            SoundRequest(SOUND_SONG, song, SOUND_FULL, 0);
        }
        SoundRequest(SOUND_COMMAND_82, 0, SOUND_FULL, 0);
    }

    for (u8 member = 0; member < MEMBERS; member++) {
        member_menu_sound[member] = game.settings.two_pads ? game.settings.second_pad_members >> member & 1 : 0;
    }
}

void party_setup_start(void)
{
    members_seen = 0xFF;
    members_turned_round = 0;
    memset(member_menu_sound, 0, sizeof member_menu_sound);
    memset(member_places_given, 0, sizeof member_places_given);
}
