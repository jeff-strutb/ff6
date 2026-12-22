/* menu_numbers.c: numbers turned into digits, and digits written into the menu's maps. */
#include "menu/menu_core.h"

/*
 * @routine C3:04E0 MenuNumberByte
 * @routine C3:04F9 MenuNumberByteZeros
 * @routine C3:052E MenuNumberWord
 * @routine C3:0582 MenuNumberLong
 * WHAT IT DOES: Turns a number into its last `digits` digits, with blanks for leading zeros or with the zeros. The last
 * digit is never left blank; a number too long for its place keeps the zeros behind what is cut off.
 */
void MenuNumberLetters(u8 *letters, u32 value, u8 digits, bool zeros)
{
    for (unsigned at = digits; at-- > 0;) {
        bool leading = value == 0 && at != digits - 1u;

        letters[at] = leading && !zeros ? LETTER_EMPTY : (u8)(LETTER_ZERO + value % 10);
        value /= 10;
    }
}

/*
 * @routine C3:04C7 MenuDigits
 * @routine C3:0486 MenuDigitsLastThreeOfFive
 * @routine C3:0490 MenuDigitsLastFourOfFive
 * @routine C3:049A MenuDigitsFive
 * @routine C3:04A3 MenuDigitsEight
 * @routine C3:04AC MenuDigitsLastSevenOfEight
 * @routine C3:04B6 MenuDigitsLastTwoOfThree
 * @routine C3:04C0 MenuDigitsThree
 * WHAT IT DOES: Writes a number into a map.
 */
static void MenuDigits(MenuPlace place, u32 value, u8 digits, u8 colour, bool zeros)
{
    enum { MOST_DIGITS = 8 };
    u8 letters[MOST_DIGITS + 1] = { 0 };

    MenuNumberLetters(letters, value, digits, zeros);
    MenuText(place, letters, colour);
}

void MenuNumber(MenuPlace place, u32 value, u8 digits, u8 colour)
{
    MenuDigits(place, value, digits, colour, false);
}

void MenuNumberZeros(MenuPlace place, u32 value, u8 digits, u8 colour)
{
    MenuDigits(place, value, digits, colour, true);
}
