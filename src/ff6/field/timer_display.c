/* The countdown shown on the map: its digits and their tiles. */
#include "ff6.h"

/* Starts the hardware division. The original then waits seven instructions
   that do nothing before it reads a result. */
static void divide(u16 number, u8 by)
{
    wr16(WRDIVL, number);
    wr8(WRDIVB, by);
}

/*
 * @routine C0:6A04 FieldTimerDraw
 * WHAT IT DOES: Shows the first timer as minutes and seconds at the lower right
 * of the screen, if the timer is one that is shown.
 * HOW: Bit 6 of the timer's flags says whether it is shown. The count is in frames;
 * the hardware divides it by 60, 10, 6 and 10 for the four digits, kept at $1A to
 * $1D from the tens of minutes down. Five sprites: four digits and the colon.
 * WAITS: no.
 * Entry: a, only its high byte counts (high byte of the index into the digit
 * tiles). Exit: nothing.
 */
void FieldTimerDraw(u16 a)
{
    enum { FRAMES_A_SECOND = 60, ROW = 0xCC, LOOK = 0x31, COLON_TILE = 0x84 };

    if ((rd8(timer_1_flags) & 0x40) == 0) {
        return;
    }

    divide(rd16(timer_1_frames), FRAMES_A_SECOND);
    divide(rd16(RDDIVL), 10);
    wr8(field_scratch_2 + 1, rd8(RDMPYL));
    divide(rd16(RDDIVL), 6);
    wr8(field_scratch_2, rd8(RDMPYL));
    divide(rd16(RDDIVL), 10);
    wr8(field_scratch_1 + 1, rd8(RDMPYL));
    wr8(field_scratch_1, rd8(RDDIVL));

    wr8(sprite_table + 13, ROW);
    wr8(sprite_table + 17, ROW);
    wr8(sprite_table + 21, ROW);
    wr8(sprite_table + 25, ROW);
    wr8(sprite_table + 29, ROW);

    /* Left to right: tens and ones of minutes, the colon, tens and ones of seconds. */
    wr8(sprite_table + 12, 0xC8);
    wr8(sprite_table + 16, 0xD0);
    wr8(sprite_table + 28, 0xD8);
    wr8(sprite_table + 20, 0xE0);
    wr8(sprite_table + 24, 0xE8);

    wr8(sprite_table + 15, LOOK);
    wr8(sprite_table + 19, LOOK);
    wr8(sprite_table + 23, LOOK);
    wr8(sprite_table + 27, LOOK);
    wr8(sprite_table + 31, LOOK);

    wr8(sprite_table + 30, COLON_TILE);
    u8 digit = rd8(field_scratch_1);
    wr8(sprite_table + 14, rd8(timer_digit_tiles + W(HI(a), digit)));
    digit = rd8(field_scratch_1 + 1);
    wr8(sprite_table + 18, rd8(timer_digit_tiles + W(HI(a), digit)));
    digit = rd8(field_scratch_2);
    wr8(sprite_table + 22, rd8(timer_digit_tiles + W(HI(a), digit)));
    digit = rd8(field_scratch_2 + 1);
    wr8(sprite_table + 26, rd8(timer_digit_tiles + W(HI(a), digit)));
}

/* Sends one letter of the small font, eight rows of two bit planes. The first
   plane is turned over wherever the second is set, which swaps two colours. */
static void send_letter(u32 letter)
{
    for (int row = 0; row < 16; row += 2) {
        u8 first = rd8(letter + row);
        first ^= rd8(letter + row + 1);
        wr8(VMDATAL, first);
        wr8(VMDATAH, rd8(letter + row + 1));
    }
}

static void send_blank(u16 words)
{
    do {
        wr8(VMDATAL, 0);
        wr8(VMDATAH, 0);
    } while (--words != 0);
}

/*
 * @routine C0:6ADB FieldTimerLoadDigits
 * WHAT IT DOES: Puts the tiles of the timer's digits and colon in video memory,
 * on maps whose flags ask for them.
 * HOW: Bit 7 of the map's flags at $0521 asks. The digits come from the small
 * font, whose letters have two bit planes; the other two are sent as zero, and
 * so is the next tile, as each digit is the upper left quarter of a 16 by 16
 * sprite. Digits 0 to 7 fill a row of 16 tiles, a blank row stands below, and
 * 8, 9 and the colon start the next. The last run of zeros ends 24 words short of
 * the end of the fourth quarter of that space.
 * WAITS: no; the screen has to be off.
 * Entry: nothing. Exit: nothing.
 */
void FieldTimerLoadDigits(void)
{
    enum { TILES_AT = 0x7600, LETTER_BYTES = 16, REST_OF_TWO_TILES = 24 };

    if ((rd8(map_flags) & 0x80) == 0) {
        return;
    }
    wr8(VMAIN, 0x80);
    wr16(VMADDL, TILES_AT);

    u16 letter = rd16(zero_word);
    do {
        send_letter(small_font_digits + letter);
        send_blank(REST_OF_TWO_TILES);
        letter = (u16)(letter + LETTER_BYTES);
    } while (letter != 8 * LETTER_BYTES);
    send_blank(0x100);
    do {
        send_letter(small_font_digits + letter);
        send_blank(REST_OF_TWO_TILES);
        letter = (u16)(letter + LETTER_BYTES);
    } while (letter != 10 * LETTER_BYTES);
    send_letter(small_font_colon);
    send_blank(0x1A0);
}
