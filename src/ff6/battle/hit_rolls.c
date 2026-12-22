/* Two of the ways an attack can miss, and which guard was in its way. */
#include "ff6.h"

/*
 * @routine C2:239C BattleRollStaminaGuard
 * WHAT IT DOES: Rolls whether an attack that stamina can ward off misses: a deadly blow or the like.
 * HOW: The hit rate $11A8 is cut by the target's magic guard ($3B55, 255 for none) and set against a
 * random number under 100. An attack that gets past that still has the target's stamina to beat.
 * WAITS: no.
 * Entry: the target. Exit: true when it misses.
 */
bool BattleRollStaminaGuard(u8 target)
{
    u8 guard = rd8(magic_let_through + target);
    u8 rate = rd8(attack_hit_rate);
    u16 chance = BattleMultiplyBytes(W(guard, rate));
    u8 roll;

    wr8(battle_scratch_1, HI(chance));
    roll = LO(BattleRandomBelow(W(LO(chance), 100)));
    if (roll >= rd8(battle_scratch_1)) {
        BattleRollStaminaEnd();
        return true;
    }
    return BattleRollStamina(target);
}

/*
 * @routine C2:23B2 BattleRollStamina
 * WHAT IT DOES: Rolls whether the target's stamina saves him.
 * HOW: A random number from 0 to 127; stamina that is as high or higher wins.
 * WAITS: no.
 * Entry: the target. Exit: true when he is saved.
 */
bool BattleRollStamina(u8 target)
{
    u8 roll = BattleRandomByte() & 0x7F;
    bool saved;

    wr8(battle_scratch_1, roll);
    saved = rd8(fighter_stamina + target) >= roll;
    BattleRollStaminaEnd();
    return saved;
}

/*
 * @routine C2:23BE BattleRollStaminaEnd
 * WHAT IT DOES: Nothing: the common end of the two rolls before it.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleRollStaminaEnd(void)
{
}

/*
 * @routine C2:23BF BattlePickGuard
 * WHAT IT DOES: Picks which piece of gear, or which knack, is shown warding off the blow.
 * HOW: The target's bits for the kind of attack ($3CE4 physical, $3CE5 the rest) with the reasons found
 * already in $FE; one of the bits set is drawn. Bits 6 and 5 stand for the two pieces that may answer
 * the blow, so the place looked at is kept in $3A83 or $3A82. The number of the bit and one goes to the
 * display's table at $AA, one byte per target.
 * WAITS: no.
 * Entry: the target. Exit: the number of the bit and one, or 0 when there was nothing to show.
 */
u8 BattlePickGuard(u8 target)
{
    u8 place = target;
    u8 guards, shown;

    if (!(rd8(attack_flags_1) & 1)) {
        place = (u8)(target + 1);
    }
    guards = rd8(block_kinds + place);
    guards |= rd8(states_to_set_2);
    if (guards == 0) {
        return 0;
    }
    guards = LO(BattlePickOneBit(guards));
    if (guards & 0x40) {
        wr8(dog_shields, place);
    }
    if (guards & 0x20) {
        wr8(golem_shields, place);
    }
    shown = (u8)(BattleHighestBit(guards) + 1);
    wr8(act_record_blocks + (place >> 1), shown);
    return shown;
}
