/* attack_power.c: how hard an attack is before its target's defence comes in. */
#include "battle/battle_rules.h"

u8 blow_spell;
u16 act_shown_detail;

/*
 * @routine C2:2C21 BattleTakeAttackerLevel
 * WHAT IT DOES: Takes the level an attack grows with: the attacker's, or that of the one it is borrowed from.
 */
void BattleTakeAttackerLevel(u8 attacker)
{
    attack.level = fighters[attack_lender != NOBODY ? attack_lender : attacker].level;
}

/*
 * @routine C2:2951 BattleTakeAttackerStrength
 * WHAT IT DOES: Takes the figure an attack grows with from the attacker, and his level: strength for a physical attack,
 * magic power for the rest. No spell of a weapon follows such an attack.
 */
void BattleTakeAttackerStrength(u8 attacker)
{
    const Fighter *fighter = &fighters[attacker];

    attack.stat = attack.flags_1 & ATTACK_PHYSICAL ? fighter->strength : fighter->magic;
    blow_spell = NOTHING;
    BattleTakeAttackerLevel(attacker);
}

/*
 * @routine C2:299F BattleLoadWeapon
 * WHAT IT DOES: Makes the attack a blow with what the attacker holds in one of his hands.
 * HOW: From the weapon come power, element, hit rate, effect, the spell it may cast, and whether the back row weakens
 * it or both hands may take it. The relic for it, or the one that lets him strike four times, makes the blow sure to
 * hit; the latter also takes all sides afresh each time and puts out the weapon's spell. A monster that is an imp hits
 * with power 1, unless it is one of those that stay strong.
 */
void BattleLoadWeapon(u8 attacker, bool other_hand)
{
    enum { MONSTERS_OWN_ATTACK = 0xEF };
    const Fighter *fighter = &fighters[attacker];
    const FighterHand *hand = &fighter->hands[other_hand];
    u8 abilities = weapon_abilities[attacker][other_hand];
    u16 weapon = weapon_held[attacker][other_hand];
    bool is_imp = (fighter->states & STATE_IMP) != 0;

    attack.stat = fighter->strength;
    BattleTakeAttackerLevel(attacker);
    if (fighter->skill_relics & RELIC_NEVER_MISSES) {
        attack.flags_3 |= ATTACK_NEVER_MISSES;
    }
    if (act_shown_number == MONSTERS_OWN_ATTACK && !is_imp) {
        announce_kind = ANNOUNCE_SPECIAL_ATTACK;
    }
    act_shown_number = (u8)(act_shown_number >> 1 | (other_hand ? SHOWN_SECOND : 0));

    attack.power = weapon_power[attacker][other_hand];
    act_switches.hits_hard = false;
    act_switches.back_row_weakens = !(abilities & WEAPON_FROM_BACK_ROW);
    act_switches.in_both_hands = (abilities & WEAPON_IN_BOTH_HANDS) != 0;
    attack.element = hand->element;
    attack.hit_rate = hand->hit_rate;
    blow_spell = hand->spell;
    attack.effect = hand->effect;
    act_shown_detail = weapon == NOTHING ? 0 : weapon + 1;
    act_switches.hurts_by_one = attacker < MEMBERS && weapon == ITEM_EXCALIPOOR;

    if (fighter->fight_relics & RELIC_FOUR_STRIKES) {
        attack.flags_3 |= ATTACK_NEVER_MISSES;
        act_aim_rules |= AIM_RULE_AFRESH;
        act_switches.is_blow = false;
        blow_spell = NOTHING;
    }
    if (attack.power != 0 && attacker >= MEMBERS && is_imp && !(fighter->nature & NATURE_STRONG_AS_IMP)) {
        attack.power = 1;
    }
}

/*
 * @routine C2:2B69 BattlePowerOfMagic
 * WHAT IT DOES: The strength of an attack that is not physical: four times its power, and power x magic power x level /
 * 32. At level 0, which stands for an attack nobody's strength is behind, it is the bare power.
 * HOW: 65535 is the most.
 */
void BattlePowerOfMagic(void)
{
    u32 strength = ((u32)attack.stat * attack.power * attack.level >> 5)
        + (u32)attack.power * (attack.level != 0 ? 4 : 1);

    attack.strength = strength > 0xFFFF ? 0xFFFF : (u16)strength;
}

/*
 * @routine C2:2B9D BattlePowerOfAttack
 * WHAT IT DOES: The strength of an attack, physical or not.
 * HOW: A physical one has (power + strength) x level x level / 256. A monster's power counts four times, and one weapon
 * in both hands 1.75 times. The party then gets half of that and the power on top; striking four times halves the sum,
 * and the relic for two weapons takes a quarter off. 65535 is the most.
 */
void BattlePowerOfAttack(u8 attacker)
{
    u32 power = attack.power;
    u32 strength;
    u8 relics;

    if (!(attack.flags_1 & ATTACK_PHYSICAL)) {
        BattlePowerOfMagic();
        return;
    }
    if (attacker >= MEMBERS) {
        power *= 4;
    }
    if (act_switches.in_both_hands) {
        power += (power + power / 2) / 2;
    }
    strength = (power + attack.stat) * attack.level * attack.level >> 8;
    if (attacker < MEMBERS) {
        relics = fighters[attacker].fight_relics;
        strength += (strength + attack.power * 2u) / 2;
        if (relics & RELIC_FOUR_STRIKES) {
            strength /= 2;
        }
        if (relics & RELIC_TWO_WEAPONS) {
            strength -= strength / 4;
        }
    }
    attack.strength = strength > 0xFFFF ? 0xFFFF : (u16)strength;
}
