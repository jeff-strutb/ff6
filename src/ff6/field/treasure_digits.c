/* The amount of money found in a chest, as digits for the message window. */
#include "ff6.h"

/*
 * @routine C0:02E5 FieldMoneyToDigits
 * WHAT IT DOES: Turns the amount of money just found into eight decimal digits for the message
 * that tells of it.
 * HOW: For each power of ten from ten million down to one, takes it away from the 24-bit number
 * at $22 until that borrows, counting, and puts the last one back. The powers stand as eight
 * low words, then eight high words. The number is used up.
 * WAITS: no.
 * Entry: the amount at $22 to $24. Exit: the digits at $0754, highest first; the last digit.
 */
u16 FieldMoneyToDigits(void)
{
    enum { DIGITS = 8 };
    u16 power = rd16(zero_word);     /* always 0; counts in words */
    u8 digit;

    do {
        u16 low, high, unit;
        bool carry;

        digit = 0;
        wr8(field_scratch_6 + 1, 0);
        for (;;) {
            carry = true;
            low = rd16(field_scratch_5);
            unit = rd16(powers_of_ten_low + power);
            wr16(field_scratch_5, sub16(low, unit, &carry));
            high = rd16(field_scratch_6);
            unit = rd16(powers_of_ten_high + power);
            wr16(field_scratch_6, sub16(high, unit, &carry));
            if (!carry) {
                break;
            }
            digit++;
        }

        carry = false;
        low = rd16(field_scratch_5);
        unit = rd16(powers_of_ten_low + power);
        wr16(field_scratch_5, add16(low, unit, &carry));
        high = rd16(field_scratch_6);
        unit = rd16(powers_of_ten_high + power);
        wr16(field_scratch_6, add16(high, unit, &carry));

        wr8(money_digits + (LO(power) >> 1), digit);
        power = (u16)(power + 2);
    } while (power != DIGITS * 2);
    return digit;
}

