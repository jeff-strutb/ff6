/* Numbers in battle: turning them into digit tiles. */
#include "ff6.h"

enum { NO_TILE = 0xFF, LONG_NUMBER = 8 };

/*
 * @routine C1:1A8F BattleGfxBlankLeadingZeros
 * WHAT IT DOES: Takes away the leading zeros of a four digit number.
 * HOW: Digit tiles at $0069 that are the tile of 0 become $FF, up to the first that is
 * not. The last digit always stays.
 * WAITS: no.
 * Entry: the tiles in place, the tile of 0 at $0068. Exit: nothing.
 */
void BattleGfxBlankLeadingZeros(void)
{
    u16 digit = rd16(zero_word);    /* always 0 */
    u8 tile;

    do {
        tile = rd8(DP(number_digit_tiles, digit));
        if (tile != rd8(number_zero_tile)) {
            return;
        }
        wr8(DP(number_digit_tiles, digit), NO_TILE);
        digit++;
    } while (digit != 3);
}

/*
 * @routine C1:1ABF BattleGfxLongNumberDigits
 * WHAT IT DOES: Turns a number of up to eight digits into digit tiles.
 * HOW: Counts how often each power of ten from ten million down to ten goes into it, and
 * what is left over is the last digit. Leading zeros stay.
 * WAITS: no.
 * Entry: the number in the three bytes at $0010, the tile of 0 at $0068. Exit: eight tiles
 * at $0069.
 */
void BattleGfxLongNumberDigits(void)
{
    u16 digit, power;
    u8 tile;

    for (digit = 0; digit != LONG_NUMBER; digit++) {
        wr8(DP(number_digit_tiles, digit), 0);
    }
    for (digit = 0; digit != LONG_NUMBER - 1; digit++) {
        power = digit * 4;
        wr8(display_scratch_3, rd8(powers_of_ten + power));
        wr8(display_scratch_3 + 1, rd8(powers_of_ten + 1 + power));
        wr8(display_scratch_4, rd8(powers_of_ten + 2 + power));
        BattleGfxCountPowerOfTen();
        tile = rd8(display_scratch_5);
        tile += rd8(number_zero_tile);
        wr8(DP(number_digit_tiles, digit), tile);
    }
    tile = rd8(display_scratch_1);
    tile += rd8(number_zero_tile);
    wr8(number_digit_tiles + 7, tile);
}

/* One byte of a longer subtraction in memory. */
static void take_byte(u32 from, u32 amount, bool *c)
{
    u8 v = rd8(from);

    wr8(from, sub8(v, rd8(amount), c));
}

/* One byte of a longer sum in memory. */
static void give_byte(u32 to, u32 amount, bool *c)
{
    u8 v = rd8(to);

    wr8(to, add8(v, rd8(amount), c));
}

/*
 * @routine C1:1AFC BattleGfxCountPowerOfTen
 * WHAT IT DOES: Finds one digit of a number.
 * HOW: Takes the three bytes at $0014 from those at $0010 until it goes below 0, then
 * gives the last one back.
 * WAITS: no.
 * Entry: the number and the power of ten in place. Exit: how often it went at $0018, the
 * rest at $0010.
 */
void BattleGfxCountPowerOfTen(void)
{
    bool c;

    wr8(display_scratch_5, 0);
    do {
        c = true;
        take_byte(display_scratch_1, display_scratch_3, &c);
        take_byte(display_scratch_1 + 1, display_scratch_3 + 1, &c);
        take_byte(display_scratch_2, display_scratch_4, &c);
        inc8(display_scratch_5);
    } while (c);
    dec8(display_scratch_5);
    c = false;
    give_byte(display_scratch_1, display_scratch_3, &c);
    give_byte(display_scratch_1 + 1, display_scratch_3 + 1, &c);
    give_byte(display_scratch_2, display_scratch_4, &c);
}

/* Counts at `digit` how often `unit` goes into a number and gives back the rest. */
static u16 count_off(u16 number, u16 unit, u32 digit)
{
    while (number >= unit) {
        number -= unit;
        inc16(digit);
    }
    return number;
}

/* A counted digit as its tile. */
static u8 store_digit(u32 digit, u32 to)
{
    u8 tile = rd8(digit);

    tile += rd8(number_zero_tile);
    wr8(to, tile);
    return tile;
}

/*
 * @routine C1:1B2B BattleGfxNumberDigits
 * WHAT IT DOES: Turns a number of up to four digits into digit tiles.
 * HOW: Counts thousands, hundreds and tens at $0022, $0024 and $0026; the ones are left at
 * $0028. Leading zeros stay. From 10000 up the first tile is not a digit any more.
 * WAITS: no.
 * Entry: the number in X, the tile of 0 at $0068. Exit: four tiles at $0069; the last one
 * is handed back too.
 */
u16 BattleGfxNumberDigits(u16 number)
{
    wr16(display_scratch_10, 0);
    wr16(display_scratch_11, 0);
    wr16(display_scratch_12, 0);
    wr16(display_scratch_13, 0);
    number = count_off(number, 1000, display_scratch_10);
    number = count_off(number, 100, display_scratch_11);
    number = count_off(number, 10, display_scratch_12);
    wr16(display_scratch_13, number);
    (void)store_digit(display_scratch_10, number_digit_tiles);
    (void)store_digit(display_scratch_11, number_digit_tiles + 1);
    (void)store_digit(display_scratch_12, number_digit_tiles + 2);
    return store_digit(display_scratch_13, number_digit_tiles + 3);
}
