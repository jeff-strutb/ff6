/* What the party window's text shows of each member: name, points, gauges. */
#include "ff6.h"

/*
 * Codes 7 to 10 of the window text stand for the four lines of the party
 * window. The operand picks what to show of the member on that line. The
 * place in the rows is Y, A's high byte passes through everywhere, and after a
 * letter A's low byte is the attribute byte from $4E.
 */

enum { RECORD_HP = 7, RECORD_HP_MOST = 9, RECORD_MP = 11, RECORD_MP_MOST = 13 };

/* A letter in the way of the version: the Japanese one splits off voicing marks. */
static u16 put_letter(u8 letter, u16 y)
{
#if JP
    return BattleGfxPutKana(letter, y);
#else
    return BattleGfxPutLetter(letter, y);
#endif
}

/* What A is after a letter: its old high byte with the attributes. */
static u16 after_letter(u16 a)
{
    return W(HI(a), rd8(window_text_attributes));
}

/*
 * @routine C1:67B2 BattleGfxTextPartyLine1
 * WHAT IT DOES: Text code 7: something of the member on the first line.
 * HOW: Line 0 for the routine they share.
 * WAITS: no.
 * Entry: y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextPartyLine1(u16 y)
{
    return BattleGfxTextPartyLine(0, y);
}

/*
 * @routine C1:67B5 BattleGfxTextPartyLine2
 * WHAT IT DOES: Text code 8: something of the member on the second line.
 * HOW: Line 1 for the routine they share.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextPartyLine2(u16 a, u16 y)
{
    return BattleGfxTextPartyLine(W(HI(a), 1), y);
}

/*
 * @routine C1:67B9 BattleGfxTextPartyLine3
 * WHAT IT DOES: Text code 9: something of the member on the third line.
 * HOW: Line 2 for the routine they share.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextPartyLine3(u16 a, u16 y)
{
    return BattleGfxTextPartyLine(W(HI(a), 2), y);
}

/*
 * @routine C1:67BD BattleGfxTextPartyLine4
 * WHAT IT DOES: Text code 10: something of the member on the fourth line.
 * HOW: Line 3 for the routine they share.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextPartyLine4(u16 a, u16 y)
{
    return BattleGfxTextPartyLine(W(HI(a), 3), y);
}

/*
 * @routine C1:67BF BattleGfxTextPartyLine
 * WHAT IT DOES: Shows something of the member on a line, or blanks when nobody is there.
 * HOW: $64D6 says which member the line has. A member goes through a table of four; for
 * $FF the operand is stepped over and a table gives how many blanks take its place.
 * WAITS: no.
 * Entry: a, low byte the line, 0 to 3; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextPartyLine(u16 a, u16 y)
{
    enum { NOBODY = 0xFF };
    u8 member = rd8(party_window_order + a);
    u8 what;
    u16 index;

    if (member != NOBODY) {
        index = W(HI(a), member << 1);
        return BattleGfxTextPartyLineTable(index, index, y);
    }
    BattleGfxNextTextByte();
    what = rd8(AT(0x7E, rd16(battle_text_pointer)));
    y = BattleGfxTextPartyBlanks(W(HI(a), rd8(missing_member_blanks + W(HI(a), what))), y);
    return (struct r_a16_y16){ after_letter(a), y };
}

/*
 * @routine C1:67E8 BattleGfxTextMember1
 * WHAT IT DOES: Shows something of the first member.
 * HOW: Hands on the member's number and his display record at $2EAE.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMember1(u16 a, u16 y)
{
    return BattleGfxTextMember(W(HI(a), 0), 0x2EAE, y);
}

/*
 * @routine C1:67EF BattleGfxTextMember2
 * WHAT IT DOES: Shows something of the second member.
 * HOW: Hands on the member's number and his display record at $2ECE.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMember2(u16 a, u16 y)
{
    return BattleGfxTextMember(W(HI(a), 1), 0x2ECE, y);
}

/*
 * @routine C1:67F6 BattleGfxTextMember3
 * WHAT IT DOES: Shows something of the third member.
 * HOW: Hands on the member's number and his display record at $2EEE.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMember3(u16 a, u16 y)
{
    return BattleGfxTextMember(W(HI(a), 2), 0x2EEE, y);
}

/*
 * @routine C1:67FD BattleGfxTextMember4
 * WHAT IT DOES: Shows something of the fourth member.
 * HOW: Hands on the member's number and his display record at $2F0E.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMember4(u16 a, u16 y)
{
    return BattleGfxTextMember(W(HI(a), 3), 0x2F0E, y);
}

/*
 * @routine C1:6802 BattleGfxTextMember
 * WHAT IT DOES: Shows what the operand asks for of one member.
 * HOW: Keeps the member in $18 and his record's address in $10 to $12, then jumps through
 * a table: 0 name, 1 hit points, 2 time gauge or most hit points, 3 magic points, 4 most
 * magic points, 5 the Morph gauge, 6 the gauge that $61A6 fills.
 * WAITS: no.
 * Entry: a, low byte the member; x, his record; y, place in the rows. Exit: a as left;
 * y moved on.
 */
struct r_a16_y16 BattleGfxTextMember(u16 a, u16 x, u16 y)
{
    u16 index;

    wr8(display_scratch_5, LO(a));
    wr16(display_scratch_1, x);
    wr8(display_scratch_2, 0x7E);
    BattleGfxNextTextByte();
    index = W(HI(a), rd8(AT(0x7E, rd16(battle_text_pointer))) << 1);
    return BattleGfxTextMemberTable(index, index, y);
}

/*
 * @routine C1:6822 BattleGfxTextPartyBlanks
 * WHAT IT DOES: Writes blanks in place of something of a member who is not there.
 * HOW: Counts down in X.
 * WAITS: no.
 * Entry: a, how many (0 would be 65536); y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextPartyBlanks(u16 a, u16 y)
{
    u16 left = a;

    do {
        y = put_letter(0xFF, y);
        left--;
    } while (left != 0);
    return y;
}

/*
 * @routine C1:682C BattleGfxTextMemberName
 * WHAT IT DOES: Writes a member's name.
 * HOW: Six letters from the second byte of his record, counted in $14.
 * WAITS: no.
 * Entry: y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextMemberName(u16 y)
{
    enum { LETTERS = 6 };
    u16 record = rd16(display_scratch_1);

    wr8(display_scratch_3, LETTERS);
    do {
        y = put_letter(rd8(zero_word + 1 + record), y);
        record++;
    } while (dec8(display_scratch_3) != 0);
    return y;
}

/*
 * @routine C1:683E BattleGfxTextMemberHp
 * WHAT IT DOES: Writes a member's hit points.
 * HOW: Four digits of the word at 7 in his record.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMemberHp(u16 a, u16 y)
{
    struct r_a16_x16_y16 pen = BattleGfxTextFourDigits(W(HI(a), RECORD_HP), y);

    return (struct r_a16_y16){ pen.a, pen.y };
}

/*
 * @routine C1:6843 BattleGfxTextMemberGaugeB
 * WHAT IT DOES: Draws the member's gauge that $61A6 fills.
 * HOW: Reads his value and runs into the drawing of a gauge.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextMemberGaugeB(u16 a, u16 y)
{
    u16 member = W(HI(a), rd8(display_scratch_5));

    return BattleGfxTextGauge(W(HI(a), rd8(third_gauges + member)), y);
}

/*
 * @routine C1:684B BattleGfxTextMemberGaugeA
 * WHAT IT DOES: Draws the member's Morph gauge, which $61A2 fills.
 * HOW: Reads his value and runs into the drawing of a gauge.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextMemberGaugeA(u16 a, u16 y)
{
    u16 member = W(HI(a), rd8(display_scratch_5));

    return BattleGfxTextGauge(W(HI(a), rd8(shown_morph_gauge + member)), y);
}

/*
 * @routine C1:6851 BattleGfxTextGauge
 * WHAT IT DOES: Draws a gauge of six tiles: two ends and four between them.
 * HOW: An eighth of the value picks one of 32 rows of four tiles in a table, from empty
 * to full.
 * WAITS: no.
 * Entry: a, low byte how full, 0 to 255; y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextGauge(u16 a, u16 y)
{
    enum { LEFT_END = VER(0xF9, 0x19), RIGHT_END = VER(0xFA, 0x1A), MIDDLE_TILES = 4 };
    u16 at = W(HI(a), (LO(a) >> 1) & 0xFC);

    y = BattleGfxPutLetter(LEFT_END, y);
    wr8(display_scratch_6, MIDDLE_TILES);
    do {
        y = BattleGfxPutLetter(rd8(gauge_tiles + at), y);
        at++;
    } while (dec8(display_scratch_6) != 0);
    return BattleGfxPutLetter(RIGHT_END, y);
}

/*
 * @routine C1:686F BattleGfxTextMemberGaugeOrMostHp
 * WHAT IT DOES: Shows a member's time gauge, or, with gauges switched off, a stroke and
 * the most hit points he can have.
 * HOW: Bit 0 of $2021 is the setting. The gauge has colours of its own, one ($29) when it
 * is full and one ($35) before; the text's attributes are put back after it. The other
 * form is tile $CE, four digits and a blank, also six tiles.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMemberGaugeOrMostHp(u16 a, u16 y)
{
    enum { GAUGES_ON = 0x01, FULL = 0xFF, COLOURS_FULL = 0x29, COLOURS_FILLING = 0x35, STROKE = 0xCE };
    struct r_a16_x16_y16 pen;

    if (rd8(gauges_on) & GAUGES_ON) {
        u8 attributes = rd8(window_text_attributes);
        u16 member = W(HI(a), rd8(display_scratch_5));

        wr8(window_text_attributes, rd8(shown_wait_gauge + member) == FULL ? COLOURS_FULL : COLOURS_FILLING);
        y = BattleGfxTextGauge(W(HI(a), rd8(shown_wait_gauge + member)), y);
        wr8(window_text_attributes, attributes);
        return (struct r_a16_y16){ W(HI(a), attributes), y };
    }
    y = put_letter(STROKE, y);
    pen = BattleGfxTextFourDigits(W(HI(a), RECORD_HP_MOST), y);
    y = BattleGfxPutLetter(0xFF, pen.y);
    return (struct r_a16_y16){ after_letter(pen.a), y };
}

/*
 * @routine C1:68A4 BattleGfxTextMemberMp
 * WHAT IT DOES: Writes a member's magic points.
 * HOW: Three digits of the word at 11 in his record.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMemberMp(u16 a, u16 y)
{
    return BattleGfxTextThreeDigits(W(HI(a), RECORD_MP), y);
}

/*
 * @routine C1:6929 BattleGfxTextMemberMostMp
 * WHAT IT DOES: Writes the most magic points a member can have.
 * HOW: Three digits of the word at 13 in his record.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMemberMostMp(u16 a, u16 y)
{
    return BattleGfxTextThreeDigits(W(HI(a), RECORD_MP_MOST), y);
}

/* What A holds after leading zeros are blanked: how far the first digit that stays is
   from tile 0, or the blank when all three were zeros. To be asked before the blanking. */
static u8 left_by_blanking(u8 blank)
{
    u16 place;
    u8 digit;

    for (place = 0; place != 3; place++) {
        digit = rd8(DP(number_digit_tiles, place));
        digit = (u8)(digit - rd8(number_zero_tile));
        if (digit != 0) {
            return digit;
        }
    }
    return blank;
}

/* The four digits of a word of the member's record, as tiles at $69. */
static u16 digits_of_record(u16 offset)
{
    enum { DIGIT_0 = VER(0xB4, 0x53) };
    u16 number = rd16(rd24(display_scratch_1) + offset);

    wr8(number_zero_tile, DIGIT_0);
    return BattleGfxNumberDigits(number);
}

/*
 * @routine C1:692E BattleGfxDigitsBlank
 * WHAT IT DOES: Makes the four digit tiles of a word of a member's record, leading zeros
 * as blanks.
 * HOW: The digits go to $69 to $6C, tile of 0 in $68; blanks are $FF.
 * WAITS: no.
 * Entry: a, offset in the record at $10. Exit: a, of no use; x, 0.
 */
struct r_a16_x16 BattleGfxDigitsBlank(u16 a)
{
    u16 made = digits_of_record(a);
    u8 left = left_by_blanking(0xFF);

    BattleGfxBlankLeadingZeros();
    return (struct r_a16_x16){ W(HI(made), left), rd16(zero_word) };
}

/*
 * @routine C1:6946 BattleGfxDigitsBlankSpecial
 * WHAT IT DOES: The same with another tile for leading zeros, for the magic points.
 * HOW: The tile is $C8 (US) or $67 (JP).
 * WAITS: no.
 * Entry: a, offset in the record at $10. Exit: a, of no use; x, 0.
 */
struct r_a16_x16 BattleGfxDigitsBlankSpecial(u16 a)
{
    u16 made = digits_of_record(a);
    u8 left = left_by_blanking(VER(0xC8, 0x67));

    BattleGfxReplaceLeadingZeros();
    return (struct r_a16_x16){ W(HI(made), left), rd16(zero_word) };
}

/*
 * @routine C1:695E BattleGfxReplaceLeadingZeros
 * WHAT IT DOES: Puts tile $C8 (US) or $67 (JP) in place of the leading zeros of a number.
 * HOW: Looks at the first three of the four digit tiles at $69 and stops at the first that
 * is not the tile of 0 in $68.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxReplaceLeadingZeros(void)
{
    enum { NO_DIGIT = VER(0xC8, 0x67) };
    u16 place = rd16(zero_word);
    u8 digit;

    do {
        digit = rd8(DP(number_digit_tiles, place));
        if (digit != rd8(number_zero_tile)) {
            return;
        }
        wr8(DP(number_digit_tiles, place), NO_DIGIT);
        place++;
    } while (place != 3);
}

/*
 * @routine C1:6972 BattleGfxTextFourDigits
 * WHAT IT DOES: Writes a word of a member's record with four digits.
 * HOW: Makes the digit tiles and writes them one by one.
 * WAITS: no.
 * Entry: a, offset in the record at $10; y, place in the rows. Exit: a as left; x, 4; y
 * moved on.
 */
struct r_a16_x16_y16 BattleGfxTextFourDigits(u16 a, u16 y)
{
    struct r_a16_x16 made = BattleGfxDigitsBlank(a);
    u16 place = made.x;

    do {
        y = put_letter(rd8(DP(number_digit_tiles, place)), y);
        place++;
    } while (place != 4);
    return (struct r_a16_x16_y16){ after_letter(made.a), place, y };
}

/*
 * @routine C1:6981 BattleGfxTextThreeDigits
 * WHAT IT DOES: Writes a word of a member's record with three digits.
 * HOW: Makes four digit tiles and writes the last three.
 * WAITS: no.
 * Entry: a, offset in the record at $10; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextThreeDigits(u16 a, u16 y)
{
    struct r_a16_x16 made = BattleGfxDigitsBlankSpecial(a);
    u16 place = made.x;

    do {
        y = put_letter(rd8(DP(number_digit_tiles + 1, place)), y);
        place++;
    } while (place != 3);
    return (struct r_a16_y16){ after_letter(made.a), y };
}
