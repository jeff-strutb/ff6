/* hit_rolls.c: two of the ways an attack can miss, and which guard was in its way. */
#include "battle/battle_rules.h"

u8 golem_shields;
u8 dog_shields;

/*
 * @routine C2:23B2 BattleRollStamina
 * WHAT IT DOES: Rolls whether the target's stamina saves him: it must reach a random number from 0 to 127.
 */
bool BattleRollStamina(u8 target)
{
    return fighters[target].stamina >= (BattleRandomByte() & 0x7F);
}

/*
 * @routine C2:239C BattleRollStaminaGuard
 * WHAT IT DOES: Rolls whether an attack that stamina can ward off misses: a deadly blow or the like.
 * HOW: The hit rate is cut by the target's magic guard and set against a random number under 100. An attack that gets
 * past that still has the target's stamina to beat.
 */
bool BattleRollStaminaGuard(u8 target)
{
    u16 chance = BattleScaleBy256th(attack.hit_rate, fighters[target].magic_let_through);

    return BattleRandomBelow(100) >= chance || BattleRollStamina(target);
}

/*
 * @routine C2:23BF BattlePickGuard
 * WHAT IT DOES: Picks which piece of gear, or which knack, is shown warding the attack off, by its number; 0 for none.
 * HOW: One of the target's guards against blows, or against all else, is drawn, with the golem or the dog among them
 * when one of those steps in. That one is noted as standing before him.
 */
u8 BattlePickGuard(u8 target, u8 more)
{
    u8 guards = fighters[target].guards[attack.flags_1 & ATTACK_PHYSICAL ? 0 : 1] | more;
    u8 shown;

    if (guards == 0) {
        return 0;
    }
    guards = (u8)BattlePickOneBit(guards);
    if (guards & GUARD_DOG) {
        dog_shields = target;
    }
    if (guards & GUARD_GOLEM) {
        golem_shields = target;
    }
    shown = BattleHighestBit(guards) + 1;
    act_record.blocks[target] = shown;
    return shown;
}
