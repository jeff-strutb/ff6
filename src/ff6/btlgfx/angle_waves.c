/* Angles that things swing by, and sine times a size. A full turn is 256 steps. */
#include "ff6.h"

/*
 * Sixteen things can swing at a time. Each has an angle for sideways and one
 * a quarter turn ($40) ahead for up and down, and a size for each of the two.
 */

/*
 * @routine C1:6B44 BattleGfxClearSwings
 * WHAT IT DOES: Puts all sixteen swings at rest.
 * HOW: Sideways angle 0, the other $40, both sizes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearSwings(void)
{
    enum { SWINGS = 16, QUARTER_TURN = 0x40 };
    u16 i;

    for (i = rd16(zero_word); i != SWINGS; i++) {
        wr8(swing_angle_across + i, 0);
        wr8(swing_size_across + i, 0);
        wr8(swing_size_down + i, 0);
        wr8(swing_angle_down + i, QUARTER_TURN);
    }
}

/*
 * @routine C1:6B5C BattleGfxTurnSwing
 * WHAT IT DOES: Turns both angles of a swing on by a step.
 * HOW: Adds it to each, going round at 256. Nothing calls it.
 * WAITS: no.
 * Entry: a, the step; y, which swing. Exit: nothing.
 */
void BattleGfxTurnSwing(u8 a, u16 y)
{
    wr8(swing_angle_across + y, (u8)(rd8(swing_angle_across + y) + a));
    wr8(swing_angle_down + y, (u8)(rd8(swing_angle_down + y) + a));
}

/*
 * @routine C1:6B6D BattleGfxWidenSwing
 * WHAT IT DOES: Makes a swing wider in both directions.
 * HOW: Adds to both sizes, going round at 256. Nothing calls it.
 * WAITS: no.
 * Entry: a, how much; y, which swing. Exit: nothing.
 */
void BattleGfxWidenSwing(u8 a, u16 y)
{
    wr8(swing_size_across + y, (u8)(rd8(swing_size_across + y) + a));
    wr8(swing_size_down + y, (u8)(rd8(swing_size_down + y) + a));
}

/*
 * @routine C1:6B7E BattleGfxSwingAcross
 * WHAT IT DOES: How far a swing is out sideways just now.
 * HOW: Sine of its angle times twice its size. Nothing calls it.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into the index; y, which swing. Exit: nothing here; the
 * original leaves the way, signed, in A, but nobody is there to use it.
 */
void BattleGfxSwingAcross(u16 a, u16 y)
{
    wr8(display_scratch_11, (u8)(rd8(swing_size_across + y) << 1));
    (void)BattleGfxSineTimesByte(W(HI(a), rd8(swing_angle_across + y)));
}

/*
 * @routine C1:6B8A BattleGfxSwingDown
 * WHAT IT DOES: How far a swing is out up or down just now.
 * HOW: Sine of its second angle times twice its second size. Nothing calls it.
 * WAITS: no.
 * Entry: a, high byte (0 in use) goes into the index; y, which swing. Exit: nothing here; the
 * original leaves the way, signed, in A, but nobody is there to use it.
 */
void BattleGfxSwingDown(u16 a, u16 y)
{
    wr8(display_scratch_11, (u8)(rd8(swing_size_down + y) << 1));
    (void)BattleGfxSineTimesByte(W(HI(a), rd8(swing_angle_down + y)));
}

/*
 * @routine C1:6B96 BattleGfxSineTimesByte
 * WHAT IT DOES: Sine of an angle times a size, as a signed byte of up to half the size.
 * HOW: A table of signed bytes, the multiplier, and the high byte of the product. A
 * negative sine is multiplied as its complement and the result turned round. Two writes to
 * $67 pass the time that the multiplier takes.
 * WAITS: no.
 * Entry: a, the angle (all 16 bits are the index); $24, the size. Exit: a, the way; n, its
 * top bit.
 */
struct r_a8_n BattleGfxSineTimesByte(u16 a)
{
    u8 sine = rd8(sine_table + a);
    u8 way;

    if (sine & 0x80) {
        wr8(WRMPYA, (u8)~sine);
        wr8(WRMPYB, rd8(display_scratch_11));
        wr8(multiplier_delay, 0xFF);
        wr8(multiplier_delay, 0xFF);
        way = (u8)-rd8(RDMPYH);
    } else {
        wr8(WRMPYA, sine);
        wr8(WRMPYB, rd8(display_scratch_11));
        wr8(multiplier_delay, 0);
        wr8(multiplier_delay, 0);
        way = rd8(RDMPYH);
    }
    return (struct r_a8_n){ way, (way & 0x80) != 0 };
}

/* Doubles the long number at $26. */
static void double_product(void)
{
    u16 low = rd16(display_scratch_12);
    u16 high;

    wr16(display_scratch_12, (u16)(low << 1));
    high = rd16(display_scratch_13);
    wr16(display_scratch_13, (u16)(high << 1 | low >> 15));
}

/*
 * @routine C1:6BCC BattleGfxMultiplyFraction
 * WHAT IT DOES: Twice the product of a word and a byte; with the word a fraction of $8000,
 * the whole part comes out in $28.
 * HOW: Two multiplications, the second begun while the first result is held, added up in
 * $26 to $29. The data bank is 0 meanwhile, for the registers.
 * WAITS: no.
 * Entry: $22, the word; $24, the byte. Exit: $26 to $29, the double product.
 */
void BattleGfxMultiplyFraction(void)
{
    u8 size = rd8(display_scratch_11);
    u8 upper;
    u16 product;

    wr8(WRMPYA, size);
    wr8(WRMPYB, rd8(display_scratch_10));
    upper = rd8(display_scratch_10 + 1);
    product = rd16(RDMPYL);
    wr8(WRMPYA, size);
    wr8(WRMPYB, upper);
    wr16(display_scratch_12, product);
    wr16(display_scratch_13, 0);
    product = rd16(RDMPYL);
    wr16(display_scratch_12 + 1, (u16)(product + rd16(display_scratch_12 + 1)));
    double_product();
}

/*
 * @routine C1:6BFF BattleGfxSineTimesByteForWaves
 * WHAT IT DOES: Sine of an angle times a size, as a signed word: the values of the wave
 * tables for scrolling.
 * HOW: As the routine below, but with the angle already doubled, the multiplier written
 * once for both products, and 8-bit indexes throughout.
 * WAITS: no.
 * Entry: $16, twice the angle; $24, the size. Exit: a, the way, signed; also $22 and $26 to
 * $29.
 */
u16 BattleGfxSineTimesByteForWaves(void)
{
    u16 angle = rd16(display_scratch_4) & 0x01FF;
    u16 sine = rd16(sine_words + angle);
    bool negative = (sine & 0x8000) != 0;
    u16 product;
    u16 way;

    if (negative) {
        sine = (u16)~sine;
    }
    wr8(WRMPYA, rd8(display_scratch_11));
    wr8(WRMPYB, LO(sine));
    wr16(display_scratch_10, sine);
    product = rd16(RDMPYL);
    wr8(WRMPYB, HI(sine));
    wr16(display_scratch_12, product);
    wr16(display_scratch_13, 0);
    product = rd16(RDMPYL);
    wr16(display_scratch_12 + 1, (u16)(product + rd16(display_scratch_12 + 1)));
    double_product();
    way = rd16(display_scratch_13);
    if (negative) {
        way = (u16)-way;
    }
    return way;
}

/*
 * @routine C1:6C64 BattleGfxSineTimes
 * WHAT IT DOES: Sine of an angle times a size, as a signed word in $28.
 * HOW: A table of 256 signed words, fractions of $8000. A negative one is multiplied as its
 * complement and the result turned round. The cosine is had by adding $40 to the angle.
 * WAITS: no.
 * Entry: the angle; $24, the size. Exit: 0; $28, the way.
 */
u16 BattleGfxSineTimes(u8 angle)
{
    u16 sine = rd16(sine_words + (angle << 1));

    if (sine & 0x8000) {
        wr16(display_scratch_10, (u16)~sine);
        BattleGfxMultiplyFraction();
        wr16(display_scratch_13, (u16)-rd16(display_scratch_13));
    } else {
        wr16(display_scratch_10, sine);
        BattleGfxMultiplyFraction();
    }
    return 0;
}
