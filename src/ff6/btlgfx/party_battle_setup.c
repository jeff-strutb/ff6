/* The start of a battle: which party members are shown, where they stand, and the song. */
#include "ff6.h"

enum { NONE = 0xFF, MEMBERS_END = 0x80, MEMBER_SIZE = 0x20 };

/*
 * Some battles have a record of 24 bytes at D0:FD00: a byte of flags, the background, the
 * enemies seen at first, the song, then four entries of five bytes for the members. An
 * entry has the character's number with two flags, two bytes for other routines, and the
 * place across and the line where he stands, both halved.
 */

/* The place an entry of the record gives a member, if it gives one. The word for across
   takes in the high byte A has. Hands back A. */
static u16 give_place(u16 entry, u16 member, u8 high)
{
    u8 across = rd8(party_battle_records + 7 + entry);
    u16 line;

    if (across == NONE) {
        return W(high, NONE);
    }
    wr16(member_places_given + member, (u16)(W(high, across) << 1));
    line = (u16)(LO(rd16(party_battle_records + 8 + entry)) << 1);
    wr16(member_places_given + 2 + member, line);
    return line;
}

/* Sends the order at $1300 to the sound program, unless the battle leaves the song alone. */
static void send_song_order(void)
{
    if ((rd8(battle_request_flags) & 8) == 0) {
        SoundDoorRequest();
    }
}

/*
 * @routine C2:BD43 BattleGfxSetUpParty
 * WHAT IT DOES: Works out at the start of a battle who of the party is shown and where, and
 * starts the battle's song.
 * HOW: $6246 is emptied to $FFFF. When bit 7 of $2F49 is set, record $2F4A at D0:FD00 gives
 * background, enemies seen, song and members. Unless bit 7 of $2F4B is set the song starts:
 * the record's, or the one that bits 3 to 5 of $2F4B pick at C2:BF3B, $FF for none. $2EC7
 * becomes 1 for each member who has a place of his own. A member with the number $2F is not
 * shown. Until here $6192 has a bit for each member who is out of sight; it is turned round
 * at the end. Last come a sound order $82 and two settings of the player's: bit 6 of $1D4F,
 * and for each member his bit there if bit 7 of $1D54 is set.
 * WAITS: for the sound program.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSetUpParty(void)
{
    enum { NOBODY_SHOWN = 0x2F, RECORD_SIZE = 0x18, PLAY_SONG = 0x10, SOUND_ORDER_82 = 0x82 };
    u8 high = 0;
    u16 i;
    u16 member;
    u8 bit;

    wr8(battle_song_asked, NONE);
    wr8(members_turned_round, 0);
    wr8(members_seen, 0);
    for (i = 0; i != 0x10; i += 2) {
        wr16(member_places_given + i, 0xFFFF);
    }

    if (rd8(battle_options) & 0x80) {
        u16 product;
        u16 record;
        u8 background;
        u8 song;

        wr8(display_scratch_10, rd8(party_record_number));
        wr8(display_scratch_11, RECORD_SIZE);
        product = BattleGfxMultiplyBytesFar();
        record = rd16(display_scratch_12);
        background = rd8(party_battle_records + 1 + record);
        if (background != NONE) {
            wr8(battle_background_shown, background);
            wr8(battle_background_shown + 1, 0);
        }
        wr8(btlgfx_enemies_seen, rd8(party_battle_records + 2 + record));
        song = rd8(party_battle_records + 3 + record);
        wr8(battle_song_asked, song);
        high = HI(BattleGfxPlacePartyByRecord(W(HI(product), song), record));
    }

    if ((rd8(battle_song_options) & 0x80) == 0) {
        u8 song;

        inc8(sound_command_busy);
        wr8(sound_command, PLAY_SONG);
        wr8(sound_operand_2, 0xFF);
        song = rd8(battle_song_asked);
        if (song == NONE) {
            song = rd8(battle_songs + W(high, (rd8(battle_song_options) & 0x38) >> 3));
        }
        if (song != NONE) {
            wr8(sound_operand_1, song);
            send_song_order();
        }
        wr8(sound_command_busy, 0);
    }

    i = 0;
    for (member = 0; member != MEMBERS_END; member += MEMBER_SIZE) {
        wr16(member_has_own_place + member, 0);
        if (rd16(member_places_given + i) != 0xFFFF) {
            inc16(member_has_own_place + member);
        }
        i += 4;
    }

    bit = 1;
    wr8(display_scratch_1, bit);
    for (member = 0; member != MEMBERS_END; member += MEMBER_SIZE) {
        if (rd8(member_character + member) == NOBODY_SHOWN) {
            wr8(members_seen, rd8(members_seen) | bit);
        }
        bit = (u8)(bit << 1);
        wr8(display_scratch_1, bit);
    }
    wr8(members_seen, rd8(members_seen) ^ 0xFF);

    inc8(sound_command_busy);
    wr8(sound_command, SOUND_ORDER_82);
    wr8(sound_operand_1, 0);
    wr8(sound_operand_2, 0xFF);
    send_song_order();
    wr8(sound_command_busy, 0);

    wr8(config_1d4f_bit6, rd8(second_pad_members) & 0x40);
    if (rd8(config_other) & 0x80) {
        wr8(display_scratch_1, rd8(second_pad_members));
        for (i = 0; i != 4; i++) {
            u8 bits = rd8(display_scratch_1);

            wr8(member_menu_sound + i, bits & 1);
            wr8(display_scratch_1, bits >> 1);
        }
    } else {
        wr16(member_menu_sound, 0);
        wr16(member_menu_sound + 2, 0);
    }
}

/*
 * @routine C2:BE6E BattleGfxPlacePartyByRecord
 * WHAT IT DOES: Places the party's members as a battle's record says, and notes who is
 * turned round and who is out of sight.
 * HOW: The four entries are for characters, looked for by number at $2EC6, and end at a
 * number of $FF. With bit 7 of the record's first byte they are for the four places of the
 * party in order. Bit 6 of the number makes the member the one turned round ($2F47, the last
 * one wins), bit 7 puts him out of sight ($6192). A line from $80 on leaves a 1 in the high
 * byte of A; in the second way the next member's place across, and in both ways the
 * caller's choice of a song, would go wrong by it.
 * WAITS: no.
 * Entry: a, of which only the high byte is handed on; x, the record's offset. Exit: A as it
 * is left; the high byte matters.
 */
u16 BattleGfxPlacePartyByRecord(u16 a, u16 x)
{
    enum { ENTRY_SIZE = 5, BY_PLACE = 0x80, TURNED = 0x40, UNSEEN = 0x80 };
    u16 entry = x;
    u16 left = a;
    u16 member;
    u8 who;
    u8 bit;

    if ((rd8(party_battle_records + entry) & BY_PLACE) == 0) {
        wr8(display_scratch_1, 4);
        do {
            who = rd8(party_battle_records + 4 + entry);
            if (who == NONE) {
                return W(HI(left), NONE);
            }
            who &= 0x3F;
            wr8(display_scratch_2, who);
            wr8(display_scratch_3, 0);
            wr8(display_scratch_5, 1);
            left = MEMBERS_END;
            for (member = 0; member != MEMBERS_END; member += MEMBER_SIZE) {
                if (rd8(member_character + member) == who) {
                    bit = rd8(display_scratch_5);
                    if (rd8(party_battle_records + 4 + entry) & TURNED) {
                        wr8(members_turned_round, bit);
                    }
                    if (rd8(party_battle_records + 4 + entry) & UNSEEN) {
                        wr8(members_seen, bit | rd8(members_seen));
                    }
                    left = give_place(entry, (u8)(rd8(display_scratch_3) << 2), 0);
                    break;
                }
                wr8(display_scratch_5, (u8)(rd8(display_scratch_5) << 1));
                inc8(display_scratch_3);
            }
            entry += ENTRY_SIZE;
        } while (dec8(display_scratch_1) != 0);
        return left;
    }

    left = 0;
    wr8(display_scratch_1, 1);
    for (member = 0; member != 0x10; member += 4) {
        who = rd8(party_battle_records + 4 + entry);
        bit = rd8(display_scratch_1);
        if (who != NONE) {
            if (who & TURNED) {
                wr8(members_turned_round, bit);
            }
            if (rd8(party_battle_records + 4 + entry) & UNSEEN) {
                wr8(members_seen, bit | rd8(members_seen));
            }
        }
        left = give_place(entry, member, HI(left));
        wr8(display_scratch_1, (u8)(bit << 1));
        entry += ENTRY_SIZE;
    }
    return left;
}
