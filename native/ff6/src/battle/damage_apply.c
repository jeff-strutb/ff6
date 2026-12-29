/* damage_apply.c: from an attack's strength to what one target takes: defence, elements, draining, and the sums. */
#include "battle/battle_rules.h"
#include "battle/kefka_judgment.h"

u8 elements_switched_off;
bool damage_varies;
BattlerSet valorous;

/* What an attack does to one target's points. */
typedef struct Damage {
    u16 points;
    bool heals;
} Damage;

/* The points an attack is after: magic points instead of hit points when it says so. */
static u16 points_now(u8 battler)
{
    return attack.flags_2 & ATTACK_ON_MP ? fighters[battler].mp : fighters[battler].hp;
}

static u16 points_most(u8 battler)
{
    return attack.flags_2 & ATTACK_ON_MP ? battlers[battler].mp_most : fighters[battler].hp_most;
}

/* A blow meets another defence than magic does. An attack on magic points counts as magic. */
static bool is_physical_on_hp(void)
{
    return (attack.flags_1 & ATTACK_PHYSICAL) && !(attack.flags_2 & ATTACK_ON_MP);
}

/*
 * @routine C2:0E32 BattleStatusGive
 * WHAT IT DOES: Enters states that a battler is to get from this attack.
 */
void BattleStatusGive(States states, u8 target)
{
    fighters[target].states_to_set |= states;
}

/*
 * @routine C2:0D3D BattleDamageScale
 * WHAT IT DOES: So many 256ths of the damage, and 1.
 */
static u16 BattleDamageScale(u16 damage, u8 parts)
{
    return BattleScaleBy256th(damage, parts) + 1;
}

/*
 * @routine C2:0C9E BattleDamageDefended
 * WHAT IT DOES: The damage that is left after chance, the target's defence, and his state.
 * HOW: Each step takes so many 256ths and adds 1: a random number from 224 to 255; then, unless the attack ignores
 * defence, 255 less the defence, where the golem or the dog has 192; then 170 for Safe against blows or Shell against
 * magic. A blow is halved for one who defends and halved again for one in the back row, magic for one who is morphed.
 * Members halve what they do to members, except by healing. Last comes the rise for each step that was counted.
 */
static u16 BattleDamageDefended(u8 attacker, u8 target)
{
    enum { GUARDS_DEFENCE = 192, STATE_LETS_THROUGH = 170 };
    const Fighter *fighter = &fighters[target];
    bool blow = is_physical_on_hp();
    u16 damage = attack.strength;

    if (!damage_varies) {
        return damage;
    }
    damage = BattleDamageScale(damage, BattleRandomByte() | 0xE0);
    if (!(attack.flags_1 & ATTACK_IGNORES_DEFENCE)) {
        u8 defence = blow ? fighter->defence : fighter->magic_defence;

        if (defence != 0xFF && (golem_shields != NOBODY || dog_shields != NOBODY)) {
            defence = GUARDS_DEFENCE;
        }
        damage = BattleDamageScale(damage, 255 - defence);
        if (fighter->states & (blow ? STATE_SAFE : STATE_SHELL)) {
            damage = BattleDamageScale(damage, STATE_LETS_THROUGH);
        }
        if (blow) {
            if (fighter_marks[target] & MARK_DEFENDS) {
                damage /= 2;
            }
            if (fighter_marks[target] & MARK_BACK_ROW) {
                damage /= 2;
            }
        } else if (fighter->states & STATE_MORPH) {
            damage /= 2;
        }
    }
    if (!(attack.flags_3 & ATTACK_HEALS) && target < MEMBERS && attacker < MEMBERS) {
        damage /= 2;
    }
    return BattleRaiseDamage(damage);
}

/*
 * @routine C2:0DCB BattleTakeSixteenths
 * WHAT IT DOES: A number of sixteenths of a value.
 */
u16 BattleTakeSixteenths(u16 value, u8 sixteenths)
{
    return (u16)((u32)value * sixteenths >> 4);
}

/*
 * @routine C2:0D87 BattleDamageFraction
 * WHAT IT DOES: The damage of an attack that takes a share of the target's hit or magic points.
 * HOW: Its power is the number of sixteenths, of what the target has less what he is already taking, or, for items and
 * attacks for the fallen, of the most he can have. It is at least 1.
 */
static u16 BattleDamageFraction(u8 target)
{
    u16 points;
    u16 damage;

    if (act_shown_kind == COMMAND_ITEM || (attack.flags_1 & ATTACK_ON_FALLEN)) {
        points = points_most(target);
    } else {
        u16 taken = damage_waiting[target] != NO_NUMBER ? damage_waiting[target] : 0;

        points = points_now(target);
        points = points > taken ? points - taken : 0;
    }
    damage = BattleTakeSixteenths(points, attack.power);
    return damage != 0 ? damage : 1;
}

/* What the target's elements make of the damage: absorbs, is immune, resists or is weak, the first of these that fits.
   Elements switched off for the whole battle do nothing at all. */
static void apply_elements(Damage *damage, u8 target)
{
    const Fighter *fighter = &fighters[target];
    u8 element = attack.element & (u8)~elements_switched_off;

    if (attack.element == 0) {
        return;
    }
    if (element == 0) {
        damage->points = 0;
    } else if (element & fighter->absorbs) {
        damage->heals = !damage->heals;
    } else if (element & fighter->immune) {
        damage->points = 0;
    } else if (element & fighter->halves) {
        damage->points /= 2;
    } else if ((element & fighter->weak) && damage->points < 0x8000) {
        damage->points *= 2;
    }
}

/*
 * @routine C2:0E39 BattleDamageByHealth
 * WHAT IT DOES: The damage of a weapon that is the stronger the more hit points its bearer has, and which look the blow
 * has.
 * HOW: The share he has of his hit points, by the 256, times his level, is how many 64ths he does of the damage, and 1.
 * Above 500 and above 1000 the blow has another picture.
 */
static u16 BattleDamageByHealth(u16 damage, u8 attacker)
{
    enum { PICTURE_STRONG = 0x5B, PICTURE_STRONGEST = 0x5C };
    const Fighter *fighter = &fighters[attacker];
    u8 health = (u8)(fighter->hp / 256 + 1);
    u8 most = (u8)(fighter->hp_most / 256 + 1);
    u8 share = (u8)BattleDivide(health * fighter->level, most, NULL);
    u32 grown;

    grown = ((u32)damage * share >> 6) + 1;
    damage = grown > 0xFFFF ? 0xFFFF : (u16)grown;
    if (damage > 500) {
        act_shown_detail = damage > 1000 ? PICTURE_STRONGEST : PICTURE_STRONG;
        BattleShowAttackInstead();
    }
    return damage;
}

/*
 * @routine C2:0C76 BattleDamageAdd
 * WHAT IT DOES: Adds damage to what a battler takes, or healing to what he gets back, 9999 at most.
 */
static void BattleDamageAdd(Damage damage, u8 battler)
{
    enum { MOST = 9999 };
    u16 *waiting = damage.heals ? &healing_waiting[battler] : &damage_waiting[battler];
    u32 sum = damage.heals ? damage.points : BattleResolve(battler, damage.points);

    if (*waiting != NO_NUMBER) {
        sum += *waiting;
    }
    *waiting = sum > MOST ? MOST : (u16)sum;
}

/*
 * @routine C2:0DED BattleDrainLimit
 * WHAT IT DOES: Limits a drain to what the one drained has and, as a rule, to what the other can still take up.
 */
static void BattleDrainLimit(Damage *damage, u8 attacker, u8 target)
{
    u8 drained = damage->heals ? attacker : target;
    u8 drainer = damage->heals ? target : attacker;

    if (!damage_varies) {
        return;
    }
    if (points_now(drained) < damage->points) {
        damage->points = points_now(drained);
    }
    if (!act_switches.drains_past_full) {
        u16 room = points_most(drainer) - points_now(drainer);

        if (room < damage->points) {
            damage->points = room;
        }
    }
}

/*
 * @routine C2:0E21 BattleZombieTouch
 * WHAT IT DOES: A zombie's blow may poison the one it hits, or darken his eyes: one time in 16 each.
 */
static void BattleZombieTouch(u8 target)
{
    u8 roll = BattleRandomByte();

    if (roll < 0x10) {
        BattleStatusGive(STATE_POISON, target);
    } else if (roll < 0x20) {
        BattleStatusGive(STATE_DARK, target);
    }
}

/* The last word on a blow that lands, unless the golem or the dog stands before the target: with the poor sword it
   takes one point, and one struck while the spell Valor is on the striker takes three times as much, which ends the
   spell. */
static void settle_blow(Damage *damage, u8 attacker)
{
    enum { MOST = 9999 };

    if (!(attack.flags_1 & ATTACK_PHYSICAL) || damage->heals || golem_shields != NOBODY || dog_shields != NOBODY) {
        return;
    }
    if (damage->points == 0) {
        return;
    }
    if (act_switches.hurts_by_one) {
        damage->points = 1;
    }
    if (!(valorous & battler_bit(attacker))) {
        return;
    }
    valorous &= (BattlerSet)~battler_bit(attacker);
    if (!act_switches.hurts_by_one) {
        damage->points = damage->points > MOST / 3 ? MOST : damage->points * 3;
    }
}

/*
 * @routine C2:0C2D BattleDamageCount
 * WHAT IT DOES: Enters the damage for the target, and for a drain the other way round for the attacker. A weapon's blow
 * also wakes and clears the head of the one it hits, and frees him from Control; a zombie's may poison or darken.
 * HOW: None of that if the golem or the dog stands before the target, and sleep and muddle stay if the attack itself
 * gives them. When a drain goes the wrong way and hurts the attacker, the target is noted as the one who did it, but
 * only as a hint: nobody answers his own attack.
 */
static void BattleDamageCount(Damage damage, u8 attacker, u8 target)
{
    bool blow = (attack.flags_1 & ATTACK_PHYSICAL) != 0;
    Fighter *fighter = &fighters[target];

    if (blow && golem_shields == NOBODY && dog_shields == NOBODY) {
        if (fighters[attacker].states & STATE_ZOMBIE) {
            BattleZombieTouch(target);
        }
        fighter->states_to_clear |= fighter->states & (STATE_SLEEP | STATE_MUDDLE) & ~attack.states;
        fighter->ties.controlled_ends = fighter->ties.controlled_by != NOBODY;
    }
    if (attack.flags_3 & ATTACK_DRAINS) {
        BattleDrainLimit(&damage, attacker, target);
        if (damage.heals) {
            BattleRememberAttackerIfNone(target, attacker, false);
        }
        BattleDamageAdd((Damage){ .points = damage.points, .heals = !damage.heals }, attacker);
    }
    BattleDamageAdd(damage, target);
}

/*
 * @routine C2:0B83 BattleDamageToTarget
 * WHAT IT DOES: Works out what an attack does to one target and adds it to what he takes or gets back.
 * HOW: Nothing for an attack without power. One who is stone takes 0. An attack that the undead turn round acts
 * otherwise on them: on those who are so by nature nothing at all comes of it if it deals with death or zombies, and
 * it does not heal; and on them and on zombies a drain goes the other way.
 */
void BattleDamageToTarget(u8 attacker, u8 target)
{
    const Fighter *fighter = &fighters[target];
    Damage damage = { .points = 0, .heals = false };

    if (attack.power == 0) {
        return;
    }
    damage.points = attack.flags_3 & ATTACK_BY_FRACTION ? BattleDamageFraction(target)
        : BattleDamageDefended(attacker, target);

    if (fighter->states & STATE_PETRIFY) {
        damage.points = 0;
    } else {
        damage.heals = (attack.flags_3 & ATTACK_HEALS) != 0;
        if (attack.flags_1 & ATTACK_TURNED_BY_UNDEAD) {
            bool undead = (fighter->nature & NATURE_UNDEAD) != 0;

            if (undead) {
                if (attack.states & (STATE_WOUND | STATE_ZOMBIE)) {
                    return;
                }
                damage.heals = false;
            }
            if ((undead || (fighter->states & STATE_ZOMBIE)) && (attack.flags_3 & ATTACK_DRAINS)) {
                damage.heals = !damage.heals;
            }
        }
        apply_elements(&damage, target);
    }
    if (attack.effect == EFFECT_BY_HEALTH) {
        damage.points = BattleDamageByHealth(damage.points, attacker);
    }
    settle_blow(&damage, attacker);
    BattleDamageCount(damage, attacker, target);
}

/*
 * @routine C2:0D4A BattleDamageRelics
 * WHAT IT DOES: Adds what the attacker's relics give to the attack: a quarter more for a blow, a half or a quarter more
 * for magic, and nothing for healing. 65535 is the most.
 */
void BattleDamageRelics(u8 attacker)
{
    const Fighter *fighter = &fighters[attacker];
    u32 strength = attack.strength;

    if (attack.flags_3 & ATTACK_HEALS) {
        return;
    }
    if (is_physical_on_hp()) {
        if (fighter->damage_relics & RELIC_BLOWS_QUARTER_MORE) {
            strength += strength / 4;
        }
    } else if (fighter->damage_relics & RELIC_MAGIC_HALF_MORE) {
        strength += strength / 2;
    } else if (fighter->skill_relics & RELIC_MAGIC_QUARTER_MORE) {
        strength += strength / 4;
    }
    attack.strength = strength > 0xFFFF ? 0xFFFF : (u16)strength;
}
