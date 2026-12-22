/* Using or throwing an item: its record turned into an attack, and what each tool adds. */
#include "ff6.h"

/* Shifts the flags being gone through up by one and says whether the top one was on. */
static bool next_flag(void)
{
    u8 flags = rd8(states_to_set_2);

    wr8(states_to_set_2, (u8)(flags << 1));
    return (flags & 0x80) != 0;
}

/* What a used item does, from its 30 byte record at D8:5000. Hands back the last high byte read. */
static u8 use_item(u16 record)
{
    u8 effect;
    u16 states;

    clear8(attack_flags_1, 0x01);
    effect = rd8(item_data + 27 + record);
    if (!(effect & 0x80)) {
        wr8(attack_effect, (u8)((effect << 1) + 0x90));
    }
    wr16(attack_states, rd16(item_data + 21 + record));
    states = rd16(item_data + 23 + record);
    wr16(hand_attack, states);
    wr8(states_to_set_2, rd8(item_data + 19 + record));
    if (next_flag()) {
        set8(attack_flags_3, 0x80);
    }
    (void)next_flag();
    if (next_flag()) {
        set8(attack_flags_3, 0x04);
    }
    /* The mark for magic points is put back into the flags being shifted out, so it brings the next on. */
    if (next_flag()) {
        set8(attack_flags_2, 0x80);
        set8(states_to_set_2, 0x80);
    }
    if (next_flag()) {
        set8(attack_flags_3, 0x01);
    }
    (void)next_flag();
    if (next_flag()) {
        set8(attack_flags_1, 0x08);
    }
    if (rd8(attack_states) & 0x80) {
        set8(attack_flags_1, 0x0C);
    }
    return HI(states);
}

/*
 * @routine C2:2A37 BattleItemAsAttack
 * WHAT IT DOES: Makes an attack at $11A0 out of an item that is used, thrown or fired.
 * HOW: Power and element come from the item's record. Thrown, it is a physical blow with the thrower's
 * strength. Used, it is not physical, cures or lays on the states of its record, and its flags say whether
 * it works by shares, heals, or goes for magic points; its special effect goes to the upper part of the
 * effect numbers, from $90. Items $AE and $AF get one more state each. A tool (item type 0) can miss, by
 * the record's rate, and the eight from $A3 each have a routine of their own.
 * WAITS: no.
 * Entry: the item, who uses it, true when it is thrown. Exit: the item in the low half,
 * a left over byte in the high.
 */
u16 BattleItemAsAttack(u8 item, u8 user, bool thrown)
{
    enum { FIRST_TOOL = 0xA3 };
    u8 high;
    u16 record;

    for (int i = 0x0F; i >= 0; i--) {
        wr8(attack_aim + i, 0);
    }
    wr8(attack_flags_1, 0x21);
    wr8(attack_flags_2, 0x22);
    wr8(attack_flags_3, 0x20);
    if (thrown) {
        wr8(attack_stat, rd8(fighter_strength + user));
        BattleTakeAttackerLevel(user);
    }
    record = BattleItemRecordOffset(item);
    high = HI(record);
    wr8(attack_power, rd8(item_data + 20 + record));
    wr8(attack_element, rd8(item_data + 15 + record));
    if (!thrown) {
        high = use_item(record);
    }
    if (item == 0xAE) {
        set8(attack_states, 0x10);
    } else if (item == 0xAF) {
        set8(attack_states + 1, 0x04);
    }
    if ((rd8(item_data + record) & 7) == 0) {
        clear8(attack_flags_1, 0x20);
        clear8(attack_flags_3, 0x20);
        wr8(attack_hit_rate, rd8(item_data + 21 + record));
        BattleToolEffectTable((u16)(((item - FIRST_TOOL) & 7) << 1));
        high = 0;
    }
    return W(high, item);
}

/*
 * @routine C2:2B2A BattleToolConfuse
 * WHAT IT DOES: The first tool, $A3: lays on state $20 of the second state byte.
 * HOW: Writes it into the attack.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolConfuse(void)
{
    wr8(attack_states + 1, 0x20);
    BattleToolPlain();
}

/*
 * @routine C2:2B2F BattleToolPlain
 * WHAT IT DOES: Tools $A4 and $A5: nothing to add.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolPlain(void)
{
}

/*
 * @routine C2:2B30 BattleToolSaw
 * WHAT IT DOES: Tool $A6: once in four times it kills at a stroke, else it cuts through defence.
 * HOW: The deadly stroke has picture 8, no power, the state of wounds, and is warded off by stamina.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolSaw(void)
{
    if ((BattleRandomByte_x16() & 3) == 0) {
        wr8(act_shown_number, 0x08);
        wr8(attack_power, 0);
        set8(attack_states, 0x80);
        wr8(attack_flags_3, 0x10);
        set8(attack_flags_1, 0x02);
    }
    BattleToolPierce();
}

/*
 * @routine C2:2B4D BattleToolPierce
 * WHAT IT DOES: Tool $A8, and the saw: the blow takes no notice of defence.
 * HOW: Bit 5 of $11A2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolPierce(void)
{
    set8(attack_flags_1, 0x20);
}

/*
 * @routine C2:2B53 BattleToolWeakness
 * WHAT IT DOES: Tool $A7: gives the attack special effect $AC.
 * HOW: Through the common end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolWeakness(void)
{
    BattleToolSetEffect(0xAC);
}

/*
 * @routine C2:2B57 BattleToolAnchor
 * WHAT IT DOES: Tool $A9: gives the attack special effect $AE.
 * HOW: Through the common end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolAnchor(void)
{
    BattleToolSetEffect(0xAE);
}

/*
 * @routine C2:2B59 BattleToolSetEffect
 * WHAT IT DOES: Sets the attack's special effect.
 * HOW: The number is an even one, as the effect tables' index.
 * WAITS: no.
 * Entry: the effect. Exit: nothing.
 */
void BattleToolSetEffect(u8 effect)
{
    wr8(attack_effect, effect);
}

/*
 * @routine C2:2B5D BattleToolSpread
 * WHAT IT DOES: Tool $AA: the blow is not made weaker by having many targets.
 * HOW: Bit 6 of $11A2.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleToolSpread(void)
{
    set8(attack_flags_1, 0x40);
}

/*
 * @routine C2:2B63 BattleItemRecordOffset
 * WHAT IT DOES: Finds an item's record.
 * HOW: Its number times 30, by the hardware multiplier.
 * WAITS: no.
 * Entry: the item. Exit: the offset from D8:5000.
 */
u16 BattleItemRecordOffset(u8 item)
{
    return BattleMultiplyBytes(W(item, 30));
}
