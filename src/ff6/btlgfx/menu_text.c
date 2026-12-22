/* The text of the battle's windows: letters, new lines, numbers, blanks. */
#include "ff6.h"

/*
 * The text at $48 ends with 0. Bytes from $20 on are letters, those below are
 * codes, some with an operand behind them. A line of text is two rows of
 * tiles: the lower one ($4C) has the letters, the upper one ($4A) the voicing
 * marks of Japanese letters, else blanks. Y is the place in both rows.
 */

/* A letter in the way of the version: the Japanese one splits off voicing marks. */
static u16 put_letter(u8 letter, u16 y)
{
#if JP
    return BattleGfxPutKana(letter, y);
#else
    return BattleGfxPutLetter(letter, y);
#endif
}

/* The text byte at work. */
static u8 text_byte(void)
{
    return rd8(AT(0x7E, rd16(battle_text_pointer)));
}

/*
 * @routine C1:66AE BattleGfxDrawWindowText
 * WHAT IT DOES: Draws a text into the tile map of a battle window.
 * HOW: Takes the text's address, the window's place, its row length in tiles and the
 * tiles' attributes from $88D7 to $88DC. The row length is doubled where it is, to bytes,
 * and gives the second row. Then letters and codes in turn until a 0.
 * WAITS: no.
 * Entry: a, of which only the high byte counts: it goes on to the codes, 0 in use.
 * Exit: a, 0 with that high byte as the codes leave it.
 */
u16 BattleGfxDrawWindowText(u16 a)
{
    enum { FIRST_LETTER = 0x20 };
    u8 letter, low, high;
    u16 y;
    bool carry = false;
    struct r_a16_y16 pen;

    wr8(window_text_attributes, rd8(window_text_attributes_start));
    wr8(window_text_width, (u8)(rd8(window_text_width) << 1));
    wr16(battle_text_pointer, rd16(window_text_address));
    wr16(window_text_upper_row, rd16(window_text_map_place));
    low = rd8(window_text_upper_row);
    wr8(window_text_lower_row, add8(low, rd8(window_text_width), &carry));
    high = rd8(message_dimmed);
    wr8(window_text_lower_row + 1, add8(high, 0, &carry));

    y = rd16(zero_word);
    while ((letter = text_byte()) != 0) {
        if (letter >= FIRST_LETTER) {
            y = put_letter(letter, y);
        } else {
            pen = BattleGfxDoTextCode(W(HI(a), letter), y);
            a = pen.a;
            y = pen.y;
        }
        BattleGfxNextTextByte();
    }
    return W(HI(a), 0);
}

/*
 * @routine C1:66E9 BattleGfxNextTextByte
 * WHAT IT DOES: Moves the text pointer at $48 on by one.
 * HOW: Low byte, then the high one when the low one has gone round.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxNextTextByte(void)
{
    if (inc8(battle_text_pointer) == 0) {
        inc8(battle_text_pointer + 1);
    }
}

#if JP
/*
 * @routine_jp C1:66EF BattleGfxPutKana
 * WHAT IT DOES: Writes a letter that may carry a voicing mark.
 * HOW: Letters below $53 do and go to the routine for them.
 * WAITS: no.
 * Entry: a, the letter; y, place in the rows. Exit: y, the next place.
 */
u16 BattleGfxPutKana(u8 a, u16 y)
{
    enum { FIRST_PLAIN = 0x53 };

    if (a < FIRST_PLAIN) {
        return BattleGfxPutVoicedKana(a, y);
    }
    return BattleGfxPutLetter(a, y);
}
#endif

/*
 * @routine C1:66F0 BattleGfxPutLetter
 * WHAT IT DOES: Writes a letter with nothing over it.
 * HOW: The letter goes to the lower row, a blank to the upper one.
 * WAITS: no.
 * Entry: a, the letter; y, place in the rows. Exit: y, the next place.
 */
u16 BattleGfxPutLetter(u8 a, u16 y)
{
    wr8(AT(0x7E, rd16(window_text_lower_row)) + y, a);
    return BattleGfxPutLetterTop(0xFF, y);
}

/*
 * @routine C1:66F4 BattleGfxPutLetterTop
 * WHAT IT DOES: Finishes a letter: the tile over it and the attributes of both.
 * HOW: The lower row's attributes are written before the upper row's.
 * WAITS: no.
 * Entry: a, the tile for the upper row; y, place in the rows. Exit: y, the next place.
 */
u16 BattleGfxPutLetterTop(u8 a, u16 y)
{
    u8 attributes;

    wr8(AT(0x7E, rd16(window_text_upper_row)) + y, a);
    y++;
    attributes = rd8(window_text_attributes);
    wr8(AT(0x7E, rd16(window_text_lower_row)) + y, attributes);
    wr8(AT(0x7E, rd16(window_text_upper_row)) + y, attributes);
    y++;
    return y;
}

#if JP
/*
 * @routine_jp C1:6702 BattleGfxPutVoicedKana
 * WHAT IT DOES: Writes a letter below $53 as its plain form with a mark over it.
 * HOW: From $49 on the plain letter is $17 further and the mark tile $52; below it is $40
 * further and the mark tile $51.
 * WAITS: no.
 * Entry: a, the letter; y, place in the rows. Exit: y, the next place.
 */
u16 BattleGfxPutVoicedKana(u8 a, u16 y)
{
    enum { FIRST_OF_SECOND_MARK = 0x49, MARK_FIRST = 0x51, MARK_SECOND = 0x52 };

    if (a >= FIRST_OF_SECOND_MARK) {
        wr8(AT(0x7E, rd16(window_text_lower_row)) + y, (u8)(a + 0x17));
        return BattleGfxPutLetterTop(MARK_SECOND, y);
    }
    wr8(AT(0x7E, rd16(window_text_lower_row)) + y, (u8)(a + 0x40));
    return BattleGfxPutLetterTop(MARK_FIRST, y);
}
#endif

/*
 * @routine C1:66FF BattleGfxDoTextCode
 * WHAT IT DOES: Does one of the text's codes.
 * HOW: Jumps through a table with twice the code as index.
 * WAITS: no.
 * Entry: a, low byte the code; y, place in the rows. Exit: both as the code leaves them.
 */
struct r_a16_y16 BattleGfxDoTextCode(u16 a, u16 y)
{
    u16 index = W(HI(a), LO(a) << 1);

    return BattleGfxTextCodeTable(index, index, y);
}

/*
 * @routine C1:6744 BattleGfxTextCodeNothing
 * WHAT IT DOES: Nothing: the codes that are not in use.
 * HOW: Returns. Three code tables share it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTextCodeNothing(void)
{
}

/*
 * @routine C1:6745 BattleGfxTextNewLine
 * WHAT IT DOES: Goes on to the next line of the window.
 * HOW: Both rows move two rows of tiles down and the place goes back to 0. The high byte
 * of A is taken into the sum; it is 0 in use.
 * WAITS: no.
 * Entry: a, high byte. Exit: a and y 0.
 */
struct r_a16_y16 BattleGfxTextNewLine(u16 a)
{
    u16 row_bytes = W(HI(a), rd8(window_text_width));

    wr16(window_text_upper_row, (u16)((row_bytes << 1) + rd16(window_text_upper_row)));
    wr16(window_text_lower_row, (u16)(row_bytes + rd16(window_text_upper_row)));
    return (struct r_a16_y16){ 0, 0 };
}

/*
 * @routine C1:675C BattleGfxTextTwoDigits
 * WHAT IT DOES: Writes the operand as a number of two digits; 0 shows as two blanks.
 * HOW: Tens by taking away ten at a time, counted in $10, ones left in $11. A leading
 * zero is a blank. Above 99 the first digit runs on into other tiles.
 * WAITS: no.
 * Entry: y, place in the rows. Exit: y moved on by two letters.
 */
u16 BattleGfxTextTwoDigits(u16 y)
{
    enum { DIGIT_0 = VER(0xB4, 0x53), NO_DIGIT = 0xFF - DIGIT_0 };
    u8 left, tens, ones;

    BattleGfxNextTextByte();
    wr8(display_scratch_1, 0);
    left = text_byte();
    while (left >= 10) {
        left = (u8)(left - 10);
        inc8(display_scratch_1);
    }
    wr8(display_scratch_1 + 1, left);

    tens = rd8(display_scratch_1);
    if (tens == 0) {
        tens = NO_DIGIT;
    }
    y = BattleGfxPutLetter((u8)(tens + DIGIT_0), y);

    ones = rd8(display_scratch_1 + 1);
    if ((ones | rd8(display_scratch_1)) == 0) {
        return BattleGfxPutLetter(0xFF, y);
    }
    return BattleGfxPutLetter((u8)(rd8(display_scratch_1 + 1) + DIGIT_0), y);
}

/*
 * @routine C1:6791 BattleGfxTextTile
 * WHAT IT DOES: Writes the operand as a tile as it is, also when it is a code's number.
 * HOW: Steps on, reads and writes it.
 * WAITS: no.
 * Entry: y, place in the rows. Exit: y, the next place.
 */
u16 BattleGfxTextTile(u16 y)
{
    BattleGfxNextTextByte();
    return BattleGfxPutLetter(text_byte(), y);
}

/*
 * @routine C1:6799 BattleGfxTextSetAttributes
 * WHAT IT DOES: Sets the attributes (the colours above all) of the letters that follow.
 * HOW: The operand goes to $4E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTextSetAttributes(void)
{
    BattleGfxNextTextByte();
    wr8(window_text_attributes, text_byte());
}

/*
 * @routine C1:67A1 BattleGfxTextBlanks
 * WHAT IT DOES: Writes as many blanks as the operand says.
 * HOW: Counted down in $10; 0 would be 256.
 * WAITS: no.
 * Entry: y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextBlanks(u16 y)
{
    BattleGfxNextTextByte();
    wr8(display_scratch_1, text_byte());
    do {
        y = BattleGfxPutLetter(0xFF, y);
    } while (dec8(display_scratch_1) != 0);
    return y;
}
