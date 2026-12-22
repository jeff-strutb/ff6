/* Where the enemies and the party's figures stand, and what the display knows of them. */
#include "ff6.h"

enum {
    ENEMIES_BYTES = 6 * 2,  /* six enemies, a word each */
    PARTY_BYTES = 4 * 2,
    MEMBER_SIZE = 0x20,     /* one party member's display record */
    PARTY_END = 4 * MEMBER_SIZE,
    NOBODY = 0xFF
};

static void add_to(u32 to, u16 v, u32 place)
{
    wr16(to, v + rd16(place));
}

/* An enemy's middle, feet and the corners cursors and numbers go by. */
static void place_enemy(u8 i)
{
    u16 height, feet, left;

    add_to(enemy_middle_x + i, (rd16(enemy_size_tiles + i) & 0x00FF) * 4, enemy_left_x + i);

    height = (rd16(enemy_size_tiles + 1 + i) & 0x00FF) * 8;
    wr16(battle_nmi_scratch_6, height);
    add_to(enemy_middle_y + i, height / 2, enemy_top_y + i);
    feet = rd16(battle_nmi_scratch_6);
    feet += rd16(enemy_top_y + i);
    feet -= 8;
    wr16(enemy_feet_y + i, feet);
    add_to(enemy_depth_line + i, feet, enemy_foot_offset + i);

    left = rd16(enemy_left_x + i) - 8;
    add_to(enemy_hand_x + i, left, enemy_hand_offset + i);
    add_to(enemy_hand_y + i, (rd16(enemy_size_tiles + 1 + i) & 0x00FF) * 4, enemy_top_y + i);
}

/* The same for a party member; `record` is his display record, `i` his word. */
static void place_member(u8 record, u8 i)
{
    u16 x, y;
    bool carry = false;

    x = rd16(member_x + record);
    x += rd16(member_leap_x + record);
    x += rd16(member_shift_x_b + record);
    wr16(battle_nmi_scratch_6, x);
    add_to(member_hand_x + i, x - 0x10, member_hand_offset + i);
    wr16(member_middle_x + i, rd16(battle_nmi_scratch_6) + 8);

    y = rd16(member_y + record);
    y += rd16(member_leap_y + record);
    y = add16(y, 8, &carry);
    wr16(member_hand_y + i, y);
    wr16(member_middle_y + i, y);
    /* The carry of the sum before goes in, so a figure just above the screen's top
       gets one line more. */
    wr16(member_feet_y + i, add16(y, 8, &carry));
}

/* Gives the sixth enemy place to a party member who fights as an enemy. */
static void place_member_as_enemy(u16 i)
{
    u16 x;

    if (rd8(battle_formation_kind) == 1) {
        x = rd16(member_hand_x + i) - 0x20;
    } else {
        x = rd16(member_hand_x + i) + 0x20;
    }
    wr16(enemy_hand_x + 10, x);
    wr16(enemy_hand_y + 10, rd16(member_hand_y + i));
    wr16(enemy_middle_x + 10, rd16(member_middle_x + i));
    wr16(enemy_middle_y + 10, rd16(member_middle_y + i));
    wr16(enemy_feet_y + 10, rd16(member_feet_y + i));
    wr16(enemy_left_x + 10, rd16(member_middle_x + i) - 0x0C);
    wr16(enemy_top_y + 10, rd16(member_middle_y + i) - 8);
    wr16(enemy_size_tiles + 10, 0x0032);
    wr16(enemy_hand_offset + 10, (rd16(battle_formation_kind) & 1) ^ 1);
}

/*
 * @routine C1:0659 BattleGfxUpdatePlaces
 * WHAT IT DOES: Works out, every frame, the points on the screen that belong to each
 * enemy and party member: the middle, the feet, and where a cursor beside them goes. It
 * also gathers which enemies can be seen.
 * HOW: Enemies from their corner and their size in tiles, party members from the three
 * parts of their place (home, walking, and a sway). A party member who is among the
 * bits $201D, $61AC and $2F47 share stands in as the sixth enemy: that place takes his
 * points, 32 dots to one side, and bit 5 of $0092. $0092 is the enemies that are there,
 * shown and not hidden.
 * WAITS: no.
 * Entry: nothing. Exit: the enemies seen, as in $0092.
 */
u16 BattleGfxUpdatePlaces(void)
{
    u8 member = 0;
    u8 seen, as_enemy;
    u16 found;

    wr8(targets_first_set, 0);
    for (u8 i = 0; i != ENEMIES_BYTES; i += 2) {
        place_enemy(i);
    }
    for (u8 i = 0; i != PARTY_BYTES; i += 2, member += MEMBER_SIZE) {
        place_member(member, i);
    }

    wr8(members_targetable_c, rd8(members_turned_round) ^ 0xFF);
    as_enemy = rd8(members_in_battle);
    as_enemy &= rd8(members_targetable_a);
    as_enemy &= rd8(members_turned_round);
    if (as_enemy != 0) {
        found = BattleGfxNumberOfBit(as_enemy);
        place_member_as_enemy(W(HI(found), LO(found) << 1));
        wr8(member_as_enemy_bit, 0x20);
        set8(column_masks, 0x20);
    } else {
        wr8(member_as_enemy_bit, 0);
    }
    seen = rd8(enemies_in_battle);
    seen &= rd8(enemies_shown);
    seen &= rd8(btlgfx_enemies_seen);
    seen |= rd8(member_as_enemy_bit);
    wr8(enemies_seen, seen);
    return seen;
}

/*
 * @routine C1:0DF3 BattleGfxTakePartyState
 * WHAT IT DOES: Takes over what the battle program says of the four party members into
 * their display records.
 * HOW: Six words each, from lists at $2E78 on to records 32 bytes apart. While the
 * display holds the battle ($E9EF) and $628D is not set, only three bits of the fifth
 * word and nothing of the last come through, so that a figure does not change its state
 * in the middle of a scene. $61AD gets one bit for each member who lacks bit 5 of the
 * second byte of his last word.
 * WAITS: no.
 * Entry: nothing. Exit: the bits of $61AD.
 */
u16 BattleGfxTakePartyState(void)
{
    u16 record = 0;
    u8 lacking;

    wr16(display_scratch_1, 0xFFFF);
    wr16(display_scratch_2, 0xFFFF);
    if (rd8(after_win_begun) == 0 && rd8(battle_held) != 0) {
        wr16(display_scratch_2, 0);
        wr16(display_scratch_1, 0x0038);
    }
    for (u16 i = 0; i != PARTY_BYTES; i += 2, record += MEMBER_SIZE) {
        u16 state;

        wr16(party_display_records + 7 + record, rd16(panel_hp + i));
        wr16(party_display_records + 9 + record, rd16(panel_hp_most + i));
        wr16(party_display_records + 11 + record, rd16(panel_mp + i));
        wr16(party_display_records + 13 + record, rd16(panel_mp_most + i));
        state = rd16(panel_ailments + i);
        wr16(member_roulette_barred + record, state & rd16(display_scratch_1));
        state = rd16(panel_states + i);
        wr16(party_display_records + 17 + record, state & rd16(display_scratch_2));
    }

    wr8(display_scratch_1, 0);
    for (u16 i = 0; i != PARTY_BYTES; i += 2) {
        lacking = ((rd8(panel_states + 1 + i) & 0x20) ^ 0x20) >> 1;
        lacking |= rd8(display_scratch_1);
        wr8(display_scratch_1, lacking >> 1);
    }
    lacking = rd8(display_scratch_1);
    wr8(members_targetable_b, lacking);
    return lacking;
}

/*
 * @routine C1:0E67 BattleGfxRememberPartyState
 * WHAT IT DOES: Remembers each party member's state words, so that a later change shows.
 * HOW: Copies the last two words of the display record to the two after them.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxRememberPartyState(void)
{
    for (u16 record = 0; record != PARTY_END; record += MEMBER_SIZE) {
        wr16(party_display_records + 19 + record, rd16(member_roulette_barred + record));
        wr16(party_display_records + 21 + record, rd16(party_display_records + 17 + record));
    }
    return 0;
}

/* The lowest bit of a byte, which is shifted down over it. */
static u8 shift_out(u32 place)
{
    u8 v = rd8(place);

    wr8(place, v >> 1);
    return v & 1;
}

/*
 * @routine C1:0E86 BattleGfxLoadFormation
 * WHAT IT DOES: Reads the battle's formation: where each of the six enemies stands, who
 * is there at the start, and the way the formation's pictures are laid out.
 * HOW: The formation's number at $11E0 times 15 is its entry at CF:6200. Its bytes: the
 * layout in the high half of the first, the enemies there in the second, the places as
 * two half bytes each (across and down in steps of 8 dots) from the ninth, and in the
 * last a bit for each enemy whose number is above 255. That bit is only taken out to
 * $002A here. Six more bits, from the first two bytes, go to $80F4.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadFormation(void)
{
    enum { ENTRY_SIZE = 15 };
    u16 entry, bits;

    wr16(display_scratch_10, ENTRY_SIZE);
    wr16(display_scratch_11, rd16(battle_formation));
    BattleGfxMultiplyWordByByteLow();
    entry = rd16(display_scratch_12);
    wr8(display_scratch_13, rd8(battle_formations + 14 + entry));
    bits = rd16(battle_formations + entry);
    wr16(display_scratch_1, (LO(bits) << 2 | HI(bits) >> 6) & 0x3F);
    wr8(formation_layout, rd8(battle_formations + entry) >> 4);
    wr8(formation_enemies, rd8(battle_formations + 1 + entry) & 0x3F);

    for (u16 i = 0; i != ENEMIES_BYTES; i += 2, entry++) {
        wr8(display_scratch_14, shift_out(display_scratch_13));
        wr8(enemy_left_x + i, (rd8(battle_formations + 8 + entry) & 0xF0) >> 1);
        wr8(enemy_left_x + 1 + i, 0);
        wr8(enemy_top_y + i, (rd8(battle_formations + 8 + entry) & 0x0F) << 3);
        wr8(enemy_top_y + 1 + i, 0);
        wr8(enemy_facing + 1 + i, shift_out(display_scratch_1));
    }
}

/*
 * @routine C1:0F1F BattleGfxListParty
 * WHAT IT DOES: Finds which of the four places in the party are filled, and in which
 * order the party window shows them.
 * HOW: $201D gets a bit for each filled place. $64D6 lists those whom neither $2F47 nor
 * a cleared bit of $6192 keeps out, in order, with $FF after the last. If the entry of
 * $2F4A in the 24 byte table at D0:FD00 has its lowest bit set the list is emptied:
 * nobody is shown.
 * WAITS: no.
 * Entry: A, always 0, is the first place of the list to fill. Exit: nothing.
 */
void BattleGfxListParty(u16 a)
{
    u16 listed = a;
    u16 record = 0;
    u8 shown;

    wr16(party_window_order, 0xFFFF);
    wr16(party_window_order + 2, 0xFFFF);
    wr8(display_scratch_1, 0);
    wr8(display_scratch_2, 0);
    wr8(display_scratch_3, rd8(members_turned_round) ^ 0xFF);
    shown = rd8(members_seen);
    wr8(display_scratch_3, shown & rd8(display_scratch_3));
    do {
        if (rd8(party_display_records + record) != NOBODY) {
            wr8(display_scratch_2, rd8(display_scratch_2) | 0x10);
            if ((rd8(display_scratch_3) & 1) != 0) {
                wr8(party_window_order + listed, rd8(display_scratch_1));
                listed++;
            }
        }
        (void)shift_out(display_scratch_3);
        (void)shift_out(display_scratch_2);
        inc8(display_scratch_1);
        record = W(HI(a), record + MEMBER_SIZE);
    } while (LO(record) != PARTY_END);

    wr8(members_in_battle, rd8(display_scratch_2));
    wr8(members_targetable_a, 0);
    wr8(members_targetable_b, 0);
    wr8(display_scratch_10, rd8(party_record_number));
    wr8(display_scratch_11, 0x18);
    (void)BattleGfxMultiplyBytes();
    if ((rd8(party_battle_records + rd16(display_scratch_12)) & 1) != 0) {
        wr16(party_window_order, 0xFFFF);
        wr16(party_window_order + 2, 0xFFFF);
    }
}

/*
 * @routine C1:0F8F BattleGfxReadCharacterFlags
 * WHAT IT DOES: Reads one flag from the starting data of each party member's character.
 * HOW: The character's number at $2EC6 picks an entry of 22 bytes; bit 4 of its last
 * byte goes to $6286.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxReadCharacterFlags(void)
{
    for (u16 member = 0; member != 4; member++) {
        wr8(display_scratch_10, rd8(member_character + member * MEMBER_SIZE));
        wr8(display_scratch_11, 0x16);
        (void)BattleGfxMultiplyBytes();
        wr8(hands_locked + member, rd8(start_run_factor + rd16(display_scratch_12)) & 0x10);
    }
}

/*
 * @routine C1:0FB6 BattleGfxClearPartyRecords
 * WHAT IT DOES: Clears the changing part of the four party members' display records, and
 * notes whether anybody has bit 3 of his state set.
 * HOW: Bytes 7 to 21 of each record. The bit, from any of the four, goes to $64BA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearPartyRecords(void)
{
    u8 any;

    for (u16 i = 7; i != 0x16; i++) {
        wr8(party_display_records + i, 0);
        wr8(party_display_records + 32 + i, 0);
        wr8(party_display_records + 64 + i, 0);
        wr8(party_display_records + 96 + i, 0);
    }
    any = rd8(panel_ailments);
    any |= rd8(panel_ailments + 2);
    any |= rd8(panel_ailments + 4);
    any |= rd8(panel_ailments + 6);
    wr8(party_in_armour, (any & 8) >> 3);
}
