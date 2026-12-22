/* How hard an attack is before its target's defence comes in. */
#include "ff6.h"

/*
 * @routine C2:2951 BattleTakeAttackerStrength
 * WHAT IT DOES: Takes the figure an attack grows with from the attacker, and his level.
 * HOW: Doubled strength ($3B2C) for a physical attack, magic power ($3B41) for the rest. The weapon spell
 * byte $3A89 is cleared.
 * WAITS: no.
 * Entry: the attacker. Exit: nothing; $11AE and $11AF are set.
 */
void BattleTakeAttackerStrength(u8 attacker)
{
    bool physical = rd8(attack_flags_1) & 1;
    u8 figure = rd8(fighter_magic + attacker);

    if (physical) {
        figure = rd8(fighter_strength + attacker);
    }
    wr8(attack_stat, figure);
    wr8(blow_spell, 0);
    BattleTakeAttackerLevel(attacker);
}

/*
 * @routine C2:299F BattleLoadWeapon
 * WHAT IT DOES: Makes the attack a blow with what the attacker holds in one of his hands.
 * HOW: Every weapon table has the two hands' bytes side by side. The hand comes in with the carry, which
 * also becomes the top bit of $B6 (the rest of it moves down one) for the display. From the weapon come
 * power, element, hit rate, special effect, the spell it may cast and its marks. Bit 4 of $3C45, or the
 * bit that lets one strike four times, makes the blow sure to hit; the latter also puts out the weapon's
 * spell. A monster that is an imp hits with power 1, unless it is one of those with bit 6 of $3C95.
 * WAITS: no.
 * Entry: the attacker, true for his second hand. Exit: nothing.
 */
void BattleLoadWeapon(u8 attacker, bool other_hand)
{
    enum { IMP = 0x20, IMP_EFFECT = 6, BARE_HANDS = 0xEF };
    u8 hand, marks;

    wr8(attack_stat, rd8(fighter_strength + attacker));
    BattleTakeAttackerLevel(attacker);
    if (rd8(damage_relics + 1 + attacker) & 0x10) {
        set8(attack_flags_3, 0x20);
    }
    if (rd8(act_shown_number) == BARE_HANDS && !(rd8(fighter_states_1 + attacker) & IMP)) {
        wr8(announce_kind, IMP_EFFECT);
    }
    wr8(act_shown_number, (u8)(rd8(act_shown_number) >> 1 | (other_hand ? 0x80 : 0)));
    hand = (u8)(attacker + other_hand);

    wr8(attack_power, rd8(weapon_power + hand));
    set8(act_switches_2, 0x62);
    marks = rd8(weapon_abilities + hand);
    clear8(act_switches_2, (marks & 0x60) ^ 0x20);
    wr8(attack_element, rd8(weapon_element + hand));
    wr8(attack_hit_rate, rd8(weapon_hit_rate + hand));
    wr8(blow_spell, rd8(weapon_spell + hand));
    wr8(attack_effect, (rd8(weapon_effect + hand) & 0xF0) >> 3);
    wr8(act_shown_detail, (u8)(rd8(weapon_held + hand) + 1));

    if (rd8(fight_relics + attacker) & 1) {
        set8(attack_flags_3, 0x20);
        set8(act_aim_bits, 0x40);
        set8(act_switches, 0x02);
        wr8(blow_spell, 0);
    }
    if (rd8(attack_power) != 0 && attacker >= 8 && (rd8(fighter_states_1 + attacker) & IMP)
        && !(rd8(battler_nature + attacker) & 0x40)) {
        wr8(attack_power, 1);
    }
}

/*
 * @routine C2:2B69 BattlePowerOfMagic
 * WHAT IT DOES: The strength of an attack that is not physical.
 * HOW: Four times its power, and power x magic power x level / 32. At level 0, which stands for an attack
 * nobody's strength is behind, the power is not made fourfold and the rest is 0.
 * WAITS: no.
 * Entry: the attack at $11A0. Exit: nothing; the strength is in $11B0.
 */
void BattlePowerOfMagic(void)
{
    u8 level = rd8(attack_level);
    u16 power, strength;
    u8 magic;

    wr8(scaled_product, level);
    power = rd8(attack_power);
    wr16(attack_strength, level != 0 ? (u16)(power << 2) : power);
    magic = rd8(attack_stat);
    power = rd8(attack_power);
    BattleScaleBy256th(BattleMultiplyBytes(W(magic, power)));
    strength = BattleProductShift(4);
    strength = (u16)(strength + rd16(attack_strength));
    wr16(attack_strength, strength);
}

/*
 * @routine C2:2B9D BattlePowerOfAttack
 * WHAT IT DOES: The strength of an attack, physical or not.
 * HOW: A physical one has (power + strength) x level x level / 256, where a monster's power counts four
 * times and all power counts 1.75 times, but not when bit 6 of $B3 is set. The party then gets
 * half of that and the power on top; striking four times (bit 0 of $3C58) halves the sum, and bit 4 of
 * it, the mark for two weapons, takes a quarter off.
 * WAITS: no.
 * Entry: the attacker, the attack at $11A0. Exit: nothing; the strength is in $11B0.
 */
void BattlePowerOfAttack(u8 attacker)
{
    u8 level;
    u16 power, strength, gear;

    if (!(rd8(attack_flags_1) & 1)) {
        BattlePowerOfMagic();
        return;
    }
    level = rd8(attack_level);
    wr8(scaled_product, level);
    power = rd8(attack_power);
    if (attacker >= 8) {
        power <<= 2;
    }
    if (!(rd16(act_switches) & 0x4000)) {
        u16 half_more = (u16)((power >> 1) + power);

        power = (u16)((half_more >> 1) + power);
    }
    /* Twice through the 16 by 8 bit multiplication: the low 16 bits of the first product go in again. */
    BattleScaleBy256th((u16)(power + rd8(attack_stat)));
    wr8(scaled_product + 2, rd8(scaled_product));
    wr8(scaled_product, level);
    power = rd16(scaled_product + 1);
    strength = BattleScaleBy256th(W(LO(power), HI(power)));
    wr16(attack_strength, strength);
    if (attacker >= 8) {
        return;
    }

    power = rd16(attack_power) & 0x00FF;
    strength = rd16(attack_strength);
    strength = (u16)(((u16)(power * 2 + strength) >> 1) + strength);
    wr16(attack_strength, strength);
    gear = rd16(fight_relics + attacker);
    if (gear & 0x0001) {
        wr16(attack_strength, rd16(attack_strength) >> 1);
    }
    if (gear & 0x0010) {
        strength = rd16(attack_strength);
        wr16(attack_strength, (u16)(strength - (strength >> 2)));
    }
}

/*
 * @routine C2:2C21 BattleTakeAttackerLevel
 * WHAT IT DOES: Takes the level an attack grows with.
 * HOW: The attacker's, or that of the one in $3417 when an attack is borrowed from him.
 * WAITS: no.
 * Entry: the attacker. Exit: nothing; $11AF is set.
 */
void BattleTakeAttackerLevel(u8 attacker)
{
    u8 lender = rd8(attack_lender);

    if (!(lender & 0x80)) {
        attacker = lender;
    }
    wr8(attack_level, rd8(fighter_level + attacker));
}
