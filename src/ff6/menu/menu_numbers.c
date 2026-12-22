/* Numbers turned into digits, and digits written into the menu's tile maps. */
#include "ff6.h"

enum { ZERO = VER(0xB4, 0x53), BLANK = 0xFF };

/*
 * @routine C3:0486 MenuDigitsLastThreeOfFive
 * WHAT IT DOES: Writes the last three of five digits.
 * HOW: Digits 2 to 4 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: nothing.
 */
void MenuDigitsLastThreeOfFive(u16 x)
{
    wr16(menu_scratch_byte_1, 5);
    (void)MenuDigits(x, 2);
}

/*
 * @routine C3:0490 MenuDigitsLastFourOfFive
 * WHAT IT DOES: Writes the last four of five digits.
 * HOW: Digits 1 to 4 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: carry set.
 */
bool MenuDigitsLastFourOfFive(u16 x)
{
    wr16(menu_scratch_byte_1, 5);
    return MenuDigits(x, 1);
}

/*
 * @routine C3:049A MenuDigitsFive
 * WHAT IT DOES: Writes all of five digits.
 * HOW: Digits 0 to 4 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: nothing.
 */
void MenuDigitsFive(u16 x)
{
    wr16(menu_scratch_byte_1, 5);
    (void)MenuDigits(x, rd16(zero_word));
}

/*
 * @routine C3:04A3 MenuDigitsEight
 * WHAT IT DOES: Writes all of eight digits.
 * HOW: Digits 0 to 7 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: nothing.
 */
void MenuDigitsEight(u16 x)
{
    wr16(menu_scratch_byte_1, 8);
    (void)MenuDigits(x, rd16(zero_word));
}

/*
 * @routine C3:04AC MenuDigitsLastSevenOfEight
 * WHAT IT DOES: Writes the last seven of eight digits, as for money.
 * HOW: Digits 1 to 7 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: nothing.
 */
void MenuDigitsLastSevenOfEight(u16 x)
{
    wr16(menu_scratch_byte_1, 8);
    (void)MenuDigits(x, 1);
}

/*
 * @routine C3:04B6 MenuDigitsLastTwoOfThree
 * WHAT IT DOES: Writes the last two of three digits, as for levels and counts of items.
 * HOW: Digits 1 and 2 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: carry set.
 */
bool MenuDigitsLastTwoOfThree(u16 x)
{
    wr16(menu_scratch_byte_1, 3);
    return MenuDigits(x, 1);
}

/*
 * @routine C3:04C0 MenuDigitsThree
 * WHAT IT DOES: Writes all of three digits.
 * HOW: Digits 0 to 2 of the text at $F7.
 * WAITS: no.
 * Entry: X is the place in the tile map. Exit: carry set.
 */
bool MenuDigitsThree(u16 x)
{
    wr16(menu_scratch_byte_1, 3);
    return MenuDigits(x, rd16(zero_word));
}

/*
 * @routine C3:04C7 MenuDigits
 * WHAT IT DOES: Writes digits into a tile map in bank $7E.
 * HOW: Each digit's tile number is followed by the attribute byte at $29.
 * WAITS: no.
 * Entry: X is the place in the map, Y the first digit of the text at $F7, $E0 the one to stop
 * at. Exit: carry set.
 */
bool MenuDigits(u16 x, u16 y)
{
    u16 digit = y;
    u16 at;

    wr16(menu_scratch_address_2, x);
    wr8(menu_scratch_bank_2, 0x7E);
    at = rd16(zero_word);
    do {
        u8 v = rd8(DP(menu_digits, digit));

        wr8(rd24(menu_scratch_address_2) + at, v);
        at++;
        v = rd8(menu_text_attribute);
        wr8(rd24(menu_scratch_address_2) + at, v);
        at++;
        digit++;
    } while (digit != rd16(menu_scratch_byte_1));
    return true;
}

/* Blanks up to `most` leading zeros of the text at $F7. Hands back the carry of the last
   compare with the zero: set if the tile was the zero or came after it. */
static bool blank_leading_zeros(u16 most)
{
    u16 at = rd16(zero_word);

    do {
        u8 tile = rd8(menu_digits + at);

        if (tile != ZERO) {
            return tile >= ZERO;
        }
        wr8(menu_digits + at, BLANK);
        at++;
        most--;
    } while (most != 0);
    return true;
}

/*
 * @routine C3:04E0 MenuNumberByte
 * WHAT IT DOES: Turns a byte into three digits with blanks for leading zeros.
 * HOW: The digits, then up to two zeros at the front are blanked.
 * WAITS: no.
 * Entry: A is the number. Exit: digits at $F7; carry from the last compare of a digit with the
 * zero, which is always set.
 */
bool MenuNumberByte(u8 a)
{
    MenuNumberByteZeros(a);
    return blank_leading_zeros(2);
}

/*
 * @routine C3:04F9 MenuNumberByteZeros
 * WHAT IT DOES: Turns a byte into three digits, leading zeros and all.
 * HOW: Takes away 100, 10 and 1 as often as each goes. After each digit the original also writes
 * a useless sum to $F3: what was left minus the unit, plus the byte at $ED, where $E3, the unit,
 * was surely meant.
 * WAITS: no.
 * Entry: A is the number. Exit: digits at $F7.
 */
void MenuNumberByteZeros(u8 a)
{
    u16 at;

    wr8(menu_scratch_byte_1, a);
    wr8(menu_scratch_byte_5, 3);
    at = rd16(zero_word);
    do {
        u8 below;

        wr8(menu_scratch_byte_2, 0);
        wr8(menu_scratch_byte_4, rd8(menu_units_byte + at));
        for (;;) {
            u8 left = rd8(menu_scratch_byte_1);
            u8 unit = rd8(menu_scratch_byte_4);

            below = (u8)(left - unit);
            if (left < unit) {
                break;
            }
            wr8(menu_scratch_byte_1, below);
            (void)inc8(menu_scratch_byte_2);
        }
        wr8(menu_scratch_word_2, (u8)(below + rd8(menu_scratch_bank_2)));
        wr8(menu_digits + at, (u8)(rd8(menu_scratch_byte_2) + ZERO));
        at++;
    } while (dec8(menu_scratch_byte_5) != 0);
}

/*
 * @routine C3:052E MenuNumberWord
 * WHAT IT DOES: Turns a word into five digits with blanks for leading zeros.
 * HOW: Takes away 10000, 1000, 100, 10 and 1 as often as each goes, counting at $EB; up to four
 * zeros at the front are blanked.
 * WAITS: no.
 * Entry: the number at $F3, which is used up. Exit: digits at $F7.
 */
void MenuNumberWord(void)
{
    u16 at, unit_at;

    wr8(menu_scratch_byte_1, 5);
    at = rd16(zero_word);
    unit_at = at;
    do {
        u16 left;

        wr16(menu_scratch_bank_2, rd16(menu_units_word + unit_at));
        unit_at = (u16)(unit_at + 2);
        wr16(menu_scratch_address_2, 0);
        for (;;) {
            u16 now = rd16(menu_scratch_word_2);
            u16 unit = rd16(menu_scratch_bank_2);

            left = (u16)(now - unit);
            if (now < unit) {
                break;
            }
            wr16(menu_scratch_word_2, left);
            (void)inc16(menu_scratch_address_2);
        }
        left = (u16)(left + rd16(menu_scratch_bank_2));
        wr16(menu_scratch_word_2, left);
        wr8(menu_digits + at, (u8)(rd8(menu_scratch_address_2) + ZERO));
        at++;
    } while (dec8(menu_scratch_byte_1) != 0);
    (void)blank_leading_zeros(4);
}

/*
 * @routine C3:0582 MenuNumberLong
 * WHAT IT DOES: Turns a 24-bit number into eight digits with blanks for leading zeros: money
 * and experience.
 * HOW: Takes away the powers of ten from 10000000 down, whose low words are at C3:05DE and high
 * words at C3:05EE, as often as each goes; up to seven zeros at the front are blanked.
 * WAITS: no.
 * Entry: the number at $F1 to $F3, which is used up. Exit: digits at $F7.
 */
void MenuNumberLong(void)
{
    u16 at, unit_at, now, unit;
    bool c;

    wr8(menu_scratch_word_2 + 1, 0);
    wr8(menu_scratch_byte_1, 8);
    at = rd16(zero_word);
    unit_at = at;
    do {
        wr16(menu_scratch_address_2, 0);
        for (;;) {
            c = true;
            now = rd16(menu_scratch_word_1);
            unit = rd16(menu_units_long_low + unit_at);
            wr16(menu_scratch_word_1, sub16(now, unit, &c));
            now = rd16(menu_scratch_word_2);
            unit = rd16(menu_units_long_high + unit_at);
            wr16(menu_scratch_word_2, sub16(now, unit, &c));
            if (!c) {
                break;
            }
            (void)inc16(menu_scratch_address_2);
        }
        /* Once too often: put it back. */
        c = false;
        now = rd16(menu_scratch_word_1);
        unit = rd16(menu_units_long_low + unit_at);
        wr16(menu_scratch_word_1, add16(now, unit, &c));
        now = rd16(menu_scratch_word_2);
        unit = rd16(menu_units_long_high + unit_at);
        wr16(menu_scratch_word_2, add16(now, unit, &c));
        wr8(menu_digits + at, (u8)(rd8(menu_scratch_address_2) + ZERO));
        at++;
        unit_at = (u16)(unit_at + 2);
    } while (dec8(menu_scratch_byte_1) != 0);
    (void)blank_leading_zeros(7);
}
