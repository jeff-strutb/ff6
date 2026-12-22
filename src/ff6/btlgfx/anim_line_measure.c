/* Sums the animation scripts ask for: the way along a line, a scaled sine, and two
   changes to the tables that shift the picture line by line. */
#include "ff6.h"

/* One direction of a line: which way it goes and how far. Hands back the length, or the
   place itself if there is no way to go. */
static u8 measure(u32 from, u32 to, u32 direction, u32 length)
{
    u8 start = rd8(from);
    u8 end = rd8(to);
    u8 way;

    if (start == end) {
        return start;
    }
    if (start > end) {
        dec8(direction);
        start = rd8(from);
        end = rd8(to);
        way = (u8)(start - end);
    } else {
        inc8(direction);
        end = rd8(to);
        start = rd8(from);
        way = (u8)(end - start);
    }
    wr8(length, way);
    return way;
}

/*
 * @routine C2:DCC8 BattleGfxMeasureWay
 * WHAT IT DOES: Finds which way a line goes and how long it is, across and down.
 * HOW: For each of the two, the direction is 1, 0 or $FF and the length is the
 * difference without a sign.
 * WAITS: no.
 * Entry: the start at $614C and $614D, the end at $614E and $614F. Exit: directions at
 * $6150 and $6151, lengths at $6152 and $6153; the low byte handed back is the length
 * down, or the start's line if that is 0.
 */
u16 BattleGfxMeasureWay(void)
{
    wr16(line_directions, 0);
    wr16(line_lengths, 0);
    (void)measure(line_start, line_end, line_directions, line_lengths);
    return measure(line_start + 1, line_end + 1, line_directions + 1, line_lengths + 1);
}

/* A signed byte's size times the size at $24, over 256, with the sign put back. */
static u8 scale_sine(u8 sine)
{
    bool negative = (sine & 0x80) != 0;
    u8 idle = negative ? 0xFF : 0x00;
    u8 product;

    wr8(WRMPYA, sine ^ idle);
    wr8(WRMPYB, rd8(display_scratch_11));
    wr8(multiplier_delay, idle);
    wr8(multiplier_delay, idle);
    product = rd8(RDMPYH);
    if (negative) {
        return (u8)((product ^ 0xFF) + 1);
    }
    return product;
}

/*
 * @routine C2:DD1D BattleGfxScaledSine
 * WHAT IT DOES: The sine of an angle times a size.
 * HOW: The table of signed bytes at C2:FE6D gives the sine, and the high byte of the
 * hardware's product is the answer. Of a negative sine the complement is multiplied and
 * the product negated. Two stores to $67 give the multiplier its time. Entered with a
 * 16-bit index it does the same, but A's high byte counts in the angle, and anything but 0
 * there reads past the table.
 * WAITS: no.
 * Entry: the angle, 256 to a turn; $24 the size. Exit: the signed product, about half the
 * size at the most.
 */
u8 BattleGfxScaledSine(u8 angle)
{
    return scale_sine(rd8(sine_table + angle));
}

u8 BattleGfxScaledSine_x16(u16 angle)
{
    return scale_sine(rd8(sine_table + angle));
}

/*
 * @routine C2:DD53 BattleGfxLevelLayerBLines
 * WHAT IT DOES: Gives the first 32 lines of the second layer the same shift down.
 * HOW: The shift is $7B24 less $7B2B; the lines are four bytes apart from $4AF7 on.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxLevelLayerBLines(void)
{
    u16 middle = rd16(layer3_middle_y);
    u16 shift = (u16)(middle - rd16(layer3_map_y));

    for (u8 line = 0; line != 0x80; line += 4) {
        wr16(scroll_table_c + 2 + line, shift);
    }
    return 0;
}

/*
 * @routine C2:DD71 BattleGfxSlantLines
 * WHAT IT DOES: Meant to shift each line of the table at $63B0 by a growing amount.
 * HOW: Two bugs. The sum kept at $22 is one byte wide, so the $23 that is added to the
 * lines never grows. And the loop ends only when its 16-bit index comes round to 0:
 * every fourth byte from $7E:63B0 to $7F:63AF gets $23 added to it.
 * WAITS: no.
 * Entry: $23 what is added, $26 the step of the sum. Exit: the low byte of the sum.
 */
u16 BattleGfxSlantLines(void)
{
    u16 at = 0;
    u8 sum;

    wr8(display_scratch_10, 0);
    do {
        u8 shift = rd8(layer1_line_shifts + at);

        shift += rd8(display_scratch_10 + 1);
        wr8(layer1_line_shifts + at, shift);
        sum = rd8(display_scratch_10);
        sum += rd8(display_scratch_12);
        wr8(display_scratch_10, sum);
        at += 4;
    } while (at != 0);
    return sum;
}
