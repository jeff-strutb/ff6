/* battle_digits.c: numbers in battle: turning them into digit tiles. */
#include "btlgfx/btlgfx_acts.h"

/*
 * @routine C1:1A8F BattleGfxBlankLeadingZeros
 * WHAT IT DOES: Takes away the leading zeros of a four digit number. The last digit always stays.
 */
void BattleGfxBlankLeadingZeros(u8 zero_tile, u8 tiles[NUMBER_PLACES])
{
    for (int place = 0; place < NUMBER_PLACES - 1 && tiles[place] == zero_tile; place++) {
        tiles[place] = NO_DIGIT;
    }
}

static void digits(u32 number, u8 zero_tile, u8 *tiles, int places)
{
    while (places-- > 0) {
        tiles[places] = (u8)(zero_tile + number % 10);
        number /= 10;
    }
}

/*
 * @routine C1:1ABF BattleGfxLongNumberDigits
 * @routine C1:1AFC BattleGfxCountPowerOfTen
 * WHAT IT DOES: Turns a number of up to eight digits into digit tiles. Leading zeros stay.
 */
void BattleGfxLongNumberDigits(u32 number, u8 zero_tile, u8 tiles[LONG_NUMBER_PLACES])
{
    digits(number, zero_tile, tiles, LONG_NUMBER_PLACES);
}

/*
 * @routine C1:1B2B BattleGfxNumberDigits
 * WHAT IT DOES: Turns a number of up to four digits into digit tiles. Leading zeros stay; a greater number shows as
 * 9999.
 */
void BattleGfxNumberDigits(u16 number, u8 zero_tile, u8 tiles[NUMBER_PLACES])
{
    enum { MOST = 9999 };

    digits(number < MOST ? number : MOST, zero_tile, tiles, NUMBER_PLACES);
}
