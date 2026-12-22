/* battler_bits.c: sets of bits that stand for battlers, espers and the like: counting them, finding them, choosing. */
#include "battle/battle_commands.h"
#include "battle/battle_rules.h"

/*
 * @routine C2:51F0 BattleHighestBit
 * WHAT IT DOES: Which bit is the highest one set. Nothing set gives 0, as the lowest bit does.
 */
u8 BattleHighestBit(u16 bits)
{
    u8 number = 0;

    while ((bits >>= 1) != 0) {
        number++;
    }
    return number;
}

/*
 * @routine C2:51F9 BattleSlotOfBit
 * WHAT IT DOES: The last battler of a set, or NOBODY when it is empty.
 */
u8 BattleSlotOfBit(BattlerSet battlers_set)
{
    for (int battler = BATTLERS - 1; battler >= 0; battler--) {
        if (battlers_set & battler_bit((u8)battler)) {
            return (u8)battler;
        }
    }
    return NOBODY;
}

/*
 * @routine C2:520E BattleCountBits
 * WHAT IT DOES: Counts the bits that are set: how many battlers are meant, for one.
 */
u8 BattleCountBits(u16 bits)
{
    u8 count = 0;

    for (; bits != 0; bits >>= 1) {
        count += bits & 1;
    }
    return count;
}

/*
 * @routine C2:522A BattlePickOneBit
 * WHAT IT DOES: Picks one of the set bits by chance: one target of several. Nothing set gives nothing.
 */
u16 BattlePickOneBit(u16 bits)
{
    u8 count = BattleCountBits(bits);
    u8 skip;

    if (count == 0) {
        return 0;
    }
    skip = BattleRandomBelow(count);
    for (;; skip--) {
        u16 lowest = (u16)(bits & -bits);

        if (skip == 0) {
            return lowest;
        }
        bits ^= lowest;
    }
}

/*
 * @routine C2:5247 BattlePickByWeights
 * WHAT IT DOES: Picks one of up to four things by chance, some likelier than others: how the two sides stand when a
 * battle begins, or how Umaro attacks.
 * HOW: The weights of those that are allowed are laid end to end, the last choice first, and a random number falls on
 * one of them.
 */
u8 BattlePickByWeights(u8 allowed, u8 row)
{
    u8 sum = 0;
    u8 chance;
    u8 reached = 0;

    for (int choice = 3; choice >= 0; choice--) {
        if (allowed & 1 << choice) {
            sum += pick_weights[row][choice];
        }
    }
    chance = BattleRandomBelow(sum);
    for (int choice = 3; choice > 0; choice--) {
        if (allowed & 1 << choice) {
            reached += pick_weights[row][choice];
        }
        if (chance < reached) {
            return (u8)choice;
        }
    }
    return 0;
}
