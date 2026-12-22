/* Sums for the battle display: products, chance and single bits. */
#include "ff6.h"

/*
 * Multiplies by shifting and adding: `times` loses its lowest bit each round, `number`
 * (with its high word apart from it) doubles, and is added for every bit that was set.
 */
static void multiply(u32 times, u32 number, u32 number_high, u32 product, u32 product_high, int rounds)
{
    u16 bits, sum;
    bool c;

    for (; rounds != 0; rounds--) {
        bits = rd16(times);
        wr16(times, bits >> 1);
        if (bits & 1) {
            c = false;
            sum = rd16(product);
            sum = add16(sum, rd16(number), &c);
            wr16(product, sum);
            sum = rd16(product_high);
            sum = add16(sum, rd16(number_high), &c);
            wr16(product_high, sum);
        }
        bits = rd16(number);
        wr16(number, (u16)(bits << 1));
        sum = rd16(number_high);
        wr16(number_high, (u16)(sum << 1 | bits >> 15));
    }
}

/* Moves a byte in memory one bit right through the carry. */
static void rotate_right(u32 place, bool *c)
{
    u8 v = rd8(place);

    wr8(place, (u8)(v >> 1 | *c << 7));
    *c = v & 1;
}

/*
 * @routine C1:185B BattleGfxRandom
 * WHAT IT DOES: A random byte for the display, apart from the battle program's chance, so
 * that effects do not change how a battle goes.
 * HOW: The next entry of the 256 at C0:FD00, counted by $0072.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the byte. X is kept.
 */
u8 BattleGfxRandom(u16 a)
{
    u16 next = W(HI(a), rd8(battle_effect_random_index));

    inc8(battle_effect_random_index);
    return rd8(random_table + next);
}

/*
 * @routine C1:1867 BattleGfxMultiplyWordByByte
 * WHAT IT DOES: Multiplies a word by a byte.
 * HOW: Eight rounds of shift and add: $002C times $002E into the four bytes at $0030.
 * Both factors are used up; $0034 is the high word of the doubled one.
 * WAITS: no.
 * Entry: the factors in place. Exit: the product at $0030.
 */
void BattleGfxMultiplyWordByByte(void)
{
    wr16(battle_nmi_scratch_3, 0);
    wr16(battle_nmi_scratch_4, 0);
    wr16(battle_nmi_scratch_5, 0);
    multiply(battle_nmi_scratch_1, battle_nmi_scratch_2, battle_nmi_scratch_5, battle_nmi_scratch_3, battle_nmi_scratch_4, 8);
}

/*
 * @routine C1:1889 BattleGfxMultiplyWords
 * WHAT IT DOES: Multiplies two words. Nothing is known to call it.
 * HOW: As C1:1867 with 16 rounds.
 * WAITS: no.
 * Entry: the factors at $002C and $002E. Exit: the product in the four bytes at $0030.
 */
void BattleGfxMultiplyWords(void)
{
    wr16(battle_nmi_scratch_3, 0);
    wr16(battle_nmi_scratch_4, 0);
    wr16(battle_nmi_scratch_5, 0);
    multiply(battle_nmi_scratch_1, battle_nmi_scratch_2, battle_nmi_scratch_5, battle_nmi_scratch_3, battle_nmi_scratch_4, 16);
}

/*
 * @routine C1:18B0 BattleGfxMultiplyBytesByShifts
 * WHAT IT DOES: Multiplies two bytes without the multiplying hardware.
 * HOW: $002C times $002E into the word at $0030, from the top down: for each bit of $002E
 * the other factor is added to the product's high byte and the product moves one right.
 * $002E is used up; the caller's carry is left in its lowest bit.
 * WAITS: no.
 * Entry: the factors in place, and the carry. Exit: the product at $0030; the carry is the
 * last bit moved out of it, always 0 because eight bits are all it takes.
 */
bool BattleGfxMultiplyBytesByShifts(bool c)
{
    u8 factor;
    int bit;

    wr16(battle_nmi_scratch_3, rd16(zero_word));    /* the word at $0000 is always 0 */
    for (bit = 0; bit != 8; bit++) {
        rotate_right(battle_nmi_scratch_2, &c);
        if (c) {
            c = false;
            factor = rd8(battle_nmi_scratch_1);
            wr8(battle_nmi_scratch_3 + 1, add8(factor, rd8(battle_nmi_scratch_3 + 1), &c));
        }
        rotate_right(battle_nmi_scratch_3 + 1, &c);
        rotate_right(battle_nmi_scratch_3, &c);
    }
    return c;
}

/*
 * @routine C1:18CA BattleGfxStartMultiply
 * WHAT IT DOES: Sets the hardware to multiply two bytes; the caller fetches the product.
 * HOW: The low byte of A first, then the high one, which starts it.
 * WAITS: no.
 * Entry: the two factors as one word. Exit: 0.
 */
u16 BattleGfxStartMultiply(u16 factors)
{
    wr8(WRMPYA, LO(factors));
    wr8(WRMPYB, HI(factors));
    return 0;
}

/*
 * @routine C1:18D5 BattleGfxMultiplyBytesFar
 * WHAT IT DOES: Multiplies two bytes, for callers in other banks.
 * HOW: Calls C1:18D9.
 * WAITS: no.
 * Entry: the factors at $0022 and $0024. Exit: 0; the product at $0026.
 */
u16 BattleGfxMultiplyBytesFar(void)
{
    return BattleGfxMultiplyBytes();
}

/*
 * @routine C1:18D9 BattleGfxMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes with the hardware.
 * HOW: $0022 times $0024 into the word at $0026. Three idle instructions give the
 * multiplier its eight cycles.
 * WAITS: no.
 * Entry: the factors in place. Exit: 0; the product at $0026.
 */
u16 BattleGfxMultiplyBytes(void)
{
    wr8(WRMPYA, rd8(display_scratch_10));
    wr8(WRMPYB, rd8(display_scratch_11));
    wr16(display_scratch_12, rd16(RDMPYL));
    return 0;
}

/*
 * @routine C1:18F4 BattleGfxMultiplyWordByByteLow
 * WHAT IT DOES: Multiplies a word by a byte, as C1:1867 does, in another set of places.
 * HOW: $0022 times $0024 into the four bytes at $0026, with $002A for the high word of the
 * doubled factor.
 * WAITS: no.
 * Entry: the factors in place. Exit: the product at $0026.
 */
void BattleGfxMultiplyWordByByteLow(void)
{
    wr16(display_scratch_12, 0);
    wr16(display_scratch_13, 0);
    wr16(display_scratch_14, 0);
    multiply(display_scratch_10, display_scratch_11, display_scratch_14, display_scratch_12, display_scratch_13, 8);
}

/*
 * @routine C1:1A09 BattleGfxBitOfNumber
 * WHAT IT DOES: Turns a number from 0 to 7 into its bit.
 * HOW: A table of eight.
 * WAITS: no.
 * Entry: the number. Exit: the bit; X is the number.
 */
struct r_a8_x16 BattleGfxBitOfNumber(u16 number)
{
    struct r_a8_x16 r;

    r.a = rd8(number_bits + number);
    r.x = number;
    return r;
}

/*
 * @routine C1:1A0F BattleGfxNumberOfBit
 * WHAT IT DOES: Finds the lowest bit that is set in a mask.
 * HOW: Shifts right until a bit falls out. A mask of 0 gives 0, the same as bit 0.
 * WAITS: no.
 * Entry: the mask in the low byte. Exit: the bit's number; the high byte of A is kept, but
 * is 0 for a mask of 0.
 */
u16 BattleGfxNumberOfBit(u16 a)
{
    u16 number = rd16(zero_word);    /* always 0 */
    u8 mask = LO(a);

    do {
        if (mask & 1) {
            return W(HI(a), number & 7);
        }
        mask >>= 1;
        number++;
    } while (number != 8);
    return 0;
}
