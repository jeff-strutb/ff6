/* A character's own values and his equipment's, summed up for battle and for the menu. */
#include "ff6.h"

enum {
    CHARACTER_BYTES = 37,   /* one character's record from $1600 on */
    START_BYTES = 22,       /* one character's record at ED:7CA0 */
    ITEM_BYTES = 30,        /* one item's record at D8:5000 */
    WEAPON = 1,             /* the low three bits of an item's first byte */
    HANDS = 2,              /* the first two of the six places are the hands */
    MOST = 0xFF
};

/* Adds two bytes and stops at 255. */
static u8 add_capped(u8 a, u8 b)
{
    bool carry = false;
    u8 sum = add8(a, b, &carry);
    return carry ? MOST : sum;
}

/* What a nibble of an item's bonuses means: 0 to 7 as it stands, 8 and up that less 8, taken away. */
static u16 bonus_of(u16 nibble)
{
    if (nibble & 0x0008) {
        return (u16)((nibble ^ 0xFFF7) + 1);
    }
    return nibble;
}

/* The sum itself. */
static void sum_equipment(u8 number)
{
    u16 record, start, below, word;
    u8 value;

    for (int i = 0x3E; i >= 0; i--) {
        wr8(attack_aim + (u32)i, 0);
    }
    record = BattleMultiplyBytes(W((u8)(number + 1), CHARACTER_BYTES));
    value = rd8(character_records_from_1 + record);
    start = BattleMultiplyBytes(W(value, START_BYTES));

    value = rd8(start_attack + start);
    wr8(hand_attack, value);
    wr8(hand_attack + 1, value);
    wr16(worn_defence, rd16(start_defences + start));
    word = rd16(start_evasions + start);
    wr8(attack_hit_rate, LO(word));
    wr8(attack_states, HI(word));
    value = rd8(start_run_factor + start);
    wr8(worn_run_speed, ((value & 0x03) ^ 0x03) + 2);

    /* his four strengths, each in a word of its own */
    for (int i = 0; i < 4; i++) {
        wr8(attack_aim + 6u - (u32)i * 2, rd8(character_records_from_1 + 26 + record + (u32)i));
    }
    wr8(states_to_set_2, rd8(character_records_from_1 + 16 + record + 4));

    for (int place = 5; place >= 0; place--) {
        u8 item = rd8(character_records_from_1 + 32 + (u16)(record + place - 1));
        wr8(worn_items + (u32)place, item);
        BattleItemAdd(item, (u16)place);
    }

    /* the original's X, 16 bits wide, has come down to two below the record's start by now */
    below = (u16)(record - 2);
    wr8(states_to_set_2 + 1, rd8(character_records_from_1 + 18 + below) & 0x3F);
    value = BattlePointsRise(0x40);
    value |= rd8(states_to_set_2 + 1);
    wr8(character_records_from_1 + 18 + below, value);
    wr8(states_to_set_2 + 1, rd8(character_records_from_1 + 14 + below) & 0x3F);
    value = BattlePointsRise(0x08);
    value |= rd8(states_to_set_2 + 1);
    wr8(character_records_from_1 + 14 + below, value);

    for (int i = 0x0A; i >= 0; i -= 2) {
        value = rd8(attack_element + (u32)i);
        if (value != 0) {
            wr8(attack_aim + (u32)i, value & 0x80 ? 0 : MOST);
        }
    }

    BattleEquipmentHandsTable(rd16(hands_hold));

    if (rd8(relic_effects_magic) & 0x80) {
        word = rd16(attack_power) >> 1;
        wr16(attack_power, (u16)(word + rd16(attack_power)));
    }
}

/*
 * @routine C2:0E77 BattleEquipmentSum
 * WHAT IT DOES: Works out what a character is worth with everything he wears: his strengths,
 * attack, defence, evasion, elements, relic effects, all at $11A0 to $11DF. It also writes in his
 * record which rise of his most hit and magic points his equipment gives.
 * HOW: Clears the 63 bytes; takes the record of 37 bytes at $1600 and the starting values of 22
 * bytes at ED:7CA0 that belong to his kind; adds each of the six things he wears, from the last to
 * the first; turns the rises asked for at $11D5 into the top two bits of the most hit points
 * ($160C) and magic points ($1610); makes 0 of a strength below 0 and 255 of one past 255; lets one
 * of 13 routines settle how he holds his weapons ($11CE); and, with bit 7 of $11D7, adds half of
 * $11A6 to itself. Bank $7E is used and the caller's is put back. Entered with X and Y 16 bits wide
 * it saves and restores them at that width, and the rest is the same. The original cuts the
 * character's number to its low four bits, but loses that result at once by loading the bank, and
 * goes on with the whole byte.
 * WAITS: no.
 * Entry: A the character's number. Exit: nothing.
 */
void BattleEquipmentSum(u8 a)
{
    sum_equipment(a);
}

void BattleEquipmentSum_x16(u8 a)
{
    sum_equipment(a);
}

/*
 * @routine C2:0F61 BattleHandsLeftBare
 * WHAT IT DOES: The hands hold a weapon in the second one alone: the first counts for nothing, and
 * there is no holding it in both hands.
 * HOW: Clears both hands' two-handed flag, then goes on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandsLeftBare(void)
{
    BattleHandsNotTogether();
    BattleHandFirstNone();
}

/*
 * @routine C2:0F64 BattleHandFirstNone
 * WHAT IT DOES: The first hand has no attack.
 * HOW: 0 at $11AC.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandFirstNone(void)
{
    wr8(hand_attack, 0);
    BattleHandsAsTheyAre();
}

/*
 * @routine C2:0F67 BattleHandsAsTheyAre
 * WHAT IT DOES: Nothing: what the hands hold needs no change.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandsAsTheyAre(void)
{
}

/*
 * @routine C2:0F68 BattleHandsRightBare
 * WHAT IT DOES: The hands hold a weapon in the first one alone: the second counts for nothing, and
 * there is no holding it in both hands.
 * HOW: Clears both hands' two-handed flag, then goes on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandsRightBare(void)
{
    BattleHandsNotTogether();
    BattleHandSecondNone();
}

/*
 * @routine C2:0F6B BattleHandSecondNone
 * WHAT IT DOES: The second hand has no attack.
 * HOW: 0 at $11AD.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandSecondNone(void)
{
    wr8(hand_attack + 1, 0);
}

/*
 * @routine C2:0F6F BattleHandsBothArmed
 * WHAT IT DOES: Both hands hold weapons, which is marked, and neither can be held in both hands.
 * HOW: Flag $10 at $11CF, then goes on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandsBothArmed(void)
{
    set8(hands_hold + 1, 0x10);
    BattleHandsNotTogether();
}

/*
 * @routine C2:0F74 BattleHandsNotTogether
 * WHAT IT DOES: No weapon is held in both hands.
 * HOW: Flag $40 of $11DA and of $11DB off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleHandsNotTogether(void)
{
    clear8(worn_weapon_effects, 0x40);
    clear8(worn_weapon_effects + 1, 0x40);
}

/*
 * @routine C2:0F7D BattlePointsRise
 * WHAT IT DOES: Which rise of the most hit or magic points the relics give.
 * HOW: Three neighbouring flags of $11D5, looked at from the middle one: it gives $80, the one
 * below $40, the one above $C0, none 0.
 * WAITS: no.
 * Entry: A the middle flag. Exit: A the rise.
 */
u8 BattlePointsRise(u8 a)
{
    u8 flag = a;

    if (flag & rd8(relic_effects_figures)) {
        return 0x80;
    }
    flag >>= 1;
    if (flag & rd8(relic_effects_figures)) {
        return 0x40;
    }
    flag = (u8)(flag << 2);
    if (flag & rd8(relic_effects_figures)) {
        return 0xC0;
    }
    return 0;
}

/*
 * The part of an item's record that a weapon in a hand has of its own. What
 * the hands hold is told by a bit at $11CE: 2 a weapon in the second hand, 4
 * in the first; 8 and 16 the same for a bare hand.
 */
static void add_weapon(u16 record, u8 hand, u8 power)
{
    if (hand == 0) {
        wr8(states_to_set_2 + 1, (u8)(rd8(states_to_set_2 + 1) << 1));
    }
    if (rd8(worn_items + hand) == 0xFF) {
        wr8(states_to_set_2 + 1, (u8)(rd8(states_to_set_2 + 1) << 1));
        wr8(states_to_set_2 + 1, (u8)(rd8(states_to_set_2 + 1) << 1));
    }
    set8(hands_hold, rd8(states_to_set_2 + 1));
    wr8(spell_target_hp_most + hand, rd8(item_data + 22 + record));
    wr8(attack_strength + hand, rd8(item_data + 15 + record));
    wr8(hand_attack + hand, add_capped(power, rd8(hand_attack + hand)));
    wr8(attack_stat + hand, rd8(item_data + 21 + record));
    wr8(hand_weapon_spell + hand, rd8(item_data + 18 + record));
    wr8(worn_weapon_effects + hand, rd8(item_data + 19 + record));
}

/* The part that armour and relics have: elements and the two defences. */
static void add_armour(u16 record, u8 defence)
{
    u8 weak, resisted;

    set8(worn_states, rd8(item_data + 25 + record));
    resisted = rd8(item_data + 15 + record);
    weak = rd8(item_data + 24 + record);
    set16(worn_weak, W(resisted, weak));
    set16(worn_absorbs, rd16(item_data + 22 + record));
    wr8(worn_defence, add_capped(defence, rd8(worn_defence)));
    defence = rd8(item_data + 21 + record);
    wr8(worn_magic_defence, add_capped(defence, rd8(worn_magic_defence)));
}

/*
 * @routine C2:0F9A BattleItemAdd
 * WHAT IT DOES: Adds one thing a character wears to his sums.
 * HOW: The item's record has 30 bytes at D8:5000. Its flags join $11DF and $11D2 to $11D9; four
 * signed nibbles go to the four strengths; two more, by the table at C2:1105 (0, 10, ... 50, -10
 * ... -50), to evasion and magic evasion. The attack or defence counts only 1 when the wearer is an
 * imp and the item is not an imp's, or the other way round (flag $40 of the item's third byte,
 * status $20 at $FE). Then the weapon's or the armour's part. Flag 2 of $11D5 goes over to $11D7;
 * from the second item that has it on it stands in $11D5 too. The last byte is what the item blocks
 * with: with flags 4 and 8 the kind, one of four, is entered at $11D0 and $11D1. A weapon that is
 * worn elsewhere than in a hand adds only what all items have.
 * WAITS: no.
 * Entry: A the item, Y the place, 0 to 5, the hands first. Exit: nothing.
 */
void BattleItemAdd(u8 a, u16 y)
{
    u16 record = BattleMultiplyBytes(W(a, ITEM_BYTES));
    u16 bonuses;
    u8 strength, kind, status, value, bit;

    set8(party_worn_effects, rd8(item_data + 5 + record));
    set16(worn_states_barred, rd16(item_data + 6 + record));
    set16(worn_states_given, rd16(item_data + 8 + record));
    set16(relic_effects_commands, rd16(item_data + 10 + record));
    set16(relic_effects_equipment, rd16(item_data + 12 + record));

    bonuses = rd16(item_data + 16 + record);
    for (int i = 6; i >= 0; i -= 2) {
        u16 bonus = bonus_of(bonuses & 0x000F);
        wr16(attack_aim + (u32)i, (u16)(bonus + rd16(attack_aim + (u32)i)));
        bonuses >>= 4;
    }
    bonuses = rd16(item_data + 26 + record);
    value = LO(bonuses);
    bonuses = rd16(evasion_bonuses + (value & 0x0F) * 2u);
    wr16(attack_hit_rate, (u16)(bonuses + rd16(attack_hit_rate)));
    bonuses = rd16(evasion_bonuses + (value >> 4) * 2u);
    wr16(attack_states, (u16)(bonuses + rd16(attack_states)));

    strength = rd8(item_data + 20 + record);
    kind = rd8(item_data + 2 + record);
    status = rd8(states_to_set_2);
    if (!(kind & 0x40)) {
        status ^= 0x20;
    }
    if (!(status & 0x20)) {
        strength = 1;
    }
    wr8(states_to_set_1 + 1, strength);

    kind = rd8(item_data + record) & 0x07;
    if (kind != WEAPON) {
        add_armour(record, strength);
    } else {
        wr8(states_to_set_2 + 1, 2);
        if (LO(y) < HANDS) {
            add_weapon(record, LO(y), strength);
        }
    }

    value = rd8(relic_effects_figures);
    wr8(relic_effects_figures, value & 0xFD);
    if (value & 0x02) {
        value = rd8(relic_effects_magic);
        wr8(relic_effects_magic, value | 0x02);
        if (value & 0x02) {
            set8(relic_effects_figures, 0x02);
        }
    }

    value = rd8(item_data + 27 + record);
    wr8(worn_block_bytes + y, value);
    if (!(value & 0x0C)) {
        return;
    }
    bit = (u8)(1 << (value & 0x03));
    if (value & 0x04) {
        set8(worn_block_kinds, bit);
    }
    if (value & 0x08) {
        set8(worn_block_kinds + 1, bit);
    }
}
