/* Bits that stand for battlers, espers and the like: counting them, finding them, choosing. */
#include "ff6.h"

enum { LAST_SLOT = 0x12 };      /* ten battlers, two bytes apart: characters 0 to 6, monsters 8 to 18 */

/* Which bit is the highest one set; 0 when none is. */
static u8 highest_bit(u16 bits)
{
    u8 n = 0;

    while ((bits >>= 1) != 0) {
        n++;
    }
    return n;
}

/* How many bits are set. */
static u8 count_bits(u16 bits)
{
    u8 n = 0;

    for (; bits != 0; bits >>= 1) {
        n += bits & 1;
    }
    return n;
}

/*
 * @routine C2:51F0 BattleHighestBit
 * WHAT IT DOES: Which bit of a byte is the highest one set.
 * HOW: Counts shifts until nothing is left. Nothing set gives 0, as bit 0 does. With a 16-bit A
 * it looks through all sixteen.
 * WAITS: no.
 * Entry: the bits. Exit: the number of the bit, in X.
 */
u8 BattleHighestBit(u8 bits)
{
    return highest_bit(bits);
}

u8 BattleHighestBit_a16(u16 bits)
{
    return highest_bit(bits);
}

/*
 * @routine C2:51F9 BattleSlotOfBit
 * WHAT IT DOES: Whose bit this is: the last battler with a bit in the word.
 * HOW: Tries the battlers' own bits at battler_bit from the last monster down.
 * WAITS: no.
 * Entry: the bits. Exit: the battler's slot in Y, $FE when no bit is anybody's.
 */
u8 BattleSlotOfBit(u16 bits)
{
    int slot;

    for (slot = LAST_SLOT; slot >= 0; slot -= 2) {
        if (bits & rd16(battler_bit + slot)) {
            break;
        }
    }
    return (u8)slot;
}

/*
 * @routine C2:520E BattleCountBits
 * WHAT IT DOES: Counts the bits that are set, so how many battlers are meant.
 * HOW: Shifts them out one by one. With a 16-bit A it counts characters and monsters together.
 * WAITS: no.
 * Entry: the bits. Exit: how many, in X.
 */
u8 BattleCountBits(u8 bits)
{
    return count_bits(bits);
}

u8 BattleCountBits_a16(u16 bits)
{
    return count_bits(bits);
}

/*
 * @routine C2:5217 BattleBitInTable
 * WHAT IT DOES: Where the flag of a number lies in a table of bits.
 * HOW: The byte is the number divided by 8, with the carry as the number's ninth bit.
 * WAITS: no.
 * Entry: the number; its ninth bit. Exit: the bit; the byte's place in X.
 */
struct r_a8_x8 BattleBitInTable(u8 number, bool ninth)
{
    return (struct r_a8_x8){(u8)(1u << (number & 7)), (u8)(number >> 3 | (ninth ? 0x20 : 0))};
}

/*
 * @routine C2:522A BattlePickOneBit
 * WHAT IT DOES: Picks one of the set bits at random: one target of several.
 * HOW: Counts them, takes a random number below that and steps up to that bit. The bits stay at
 * battle_scratch_1.
 * WAITS: no.
 * Entry: the bits. Exit: the one picked, 0 when there is none.
 */
u16 BattlePickOneBit(u16 bits)
{
    u8 count, skip;
    u16 bit = 1;

    wr16(battle_scratch_1, bits);
    count = BattleCountBits_a16(bits);
    if (count == 0) {
        return 0;
    }
    skip = LO(BattleRandomBelow(count));
    for (;;) {
        if (bit & rd16(battle_scratch_1)) {
            if (skip == 0) {
                break;
            }
            skip--;
        }
        bit = (u16)(bit << 1);
    }
    return bit;
}

/*
 * @routine C2:5247 BattlePickByWeights
 * WHAT IT DOES: Picks one of up to four things by chance, some likelier than others: how a
 * battle begins, or how the monsters stand.
 * HOW: Four weights lie together at C2:5269, each less one. A thing whose bit is off weighs
 * nothing. The sums so far go to states_to_set_1, the first in the highest place, and a random number
 * below the last sum is held against them. With no bit on at all the search would run on past
 * the four; its callers always leave one.
 * WAITS: no.
 * Entry: the bits, from $80 for the first thing down to $10; where the four weights begin.
 * Exit: which was picked in X, 3 for the first down to 0 for the last; A's high byte is the
 * bits moved up by four.
 */
struct r_a16_x8 BattlePickByWeights(u8 allowed, u8 weights)
{
    u8 bits = allowed, sum = 0, chance, found = 4;
    u16 a;
    int i;

    for (i = 3; i >= 0; i--) {
        if (bits & 0x80) {
            sum = (u8)(sum + rd8(pick_weights + weights) + 1);
        }
        bits = (u8)(bits << 1);
        wr8(states_to_set_1 + i, sum);
        weights++;
    }
    a = BattleRandomBelow(W(bits, sum));
    chance = LO(a);
    do {
        found--;
    } while (chance >= rd8(DP(states_to_set_1, found)));
    return (struct r_a16_x8){a, found};
}
