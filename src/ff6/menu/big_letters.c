/* The proportional letters of the large window texts: joined bit by bit into a strip of tiles. */
#include "ff6.h"

/*
 * A strip is built at $7E:A271, two bit planes, each column of tiles 32 bytes: two tiles, one above
 * the other. A letter is 11 rows of 16 dots. The pen, in dots from the strip's left, is at $8D, and
 * $ED is added to the place in the strip. $EB is added to the letter's place in the font.
 */
enum { LETTER_ROWS = 11, LETTER_BYTES = 2 * LETTER_ROWS, STRIP_MOST = 0x700 };

#if JP
/*
 * @routine_jp C3:B20C MenuLetterSecondSet
 * WHAT IT DOES: Turns to the second set of extra letters for the letter that follows its mark, $1D.
 * HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
 * WAITS: no.
 * Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
 */
struct r_a8_x16 MenuLetterSecondSet(u16 mark_at)
{
    wr16(menu_scratch_address_2, 0x2940);
    return MenuLetterAfterMark(mark_at);
}

/*
 * @routine_jp C3:B213 MenuLetterThirdSet
 * WHAT IT DOES: Turns to the third set of extra letters for the letter that follows its mark, $1E.
 * HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
 * WAITS: no.
 * Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
 */
struct r_a8_x16 MenuLetterThirdSet(u16 mark_at)
{
    wr16(menu_scratch_address_2, 0x3F40);
    return MenuLetterAfterMark(mark_at);
}

/*
 * @routine_jp C3:B21A MenuLetterFourthSet
 * WHAT IT DOES: Turns to the fourth set of extra letters for the letter that follows its mark, $1F.
 * HOW: The set's distance into the font goes to $EB, then the shared end reads the letter.
 * WAITS: no.
 * Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
 */
struct r_a8_x16 MenuLetterFourthSet(u16 mark_at)
{
    wr16(menu_scratch_address_2, 0x5540);
    return MenuLetterAfterMark(mark_at);
}

/*
 * @routine_jp C3:B221 MenuLetterAfterMark
 * WHAT IT DOES: Reads the letter that stands after a set's mark.
 * HOW: One place on in the text at $7E:9EC9.
 * WAITS: no.
 * Entry: X is the mark's place in the text. Exit: A is the letter, X its place.
 */
struct r_a8_x16 MenuLetterAfterMark(u16 mark_at)
{
    u16 letter_at = (u16)(mark_at + 1);
    u8 letter = rd8(menu_letter_text + letter_at);

    MenuLetterSetEnd();
    return (struct r_a8_x16){ letter, letter_at };
}
#endif

/*
 * @routine C3:A8B0 MenuLetterSetEnd
 * WHAT IT DOES: Nothing: the shared return of the routines that choose a letter's set.
 * HOW: A lone return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLetterSetEnd(void)
{
}

/* One byte of a letter's row goes into the first plane, and into the second plane a row lower and a
   dot to the right as its shadow. The dot before the byte, for the shadow, is bit 0 of the high half. */
static void join_letter_byte(u32 dots_at, u32 shadow_at, u16 dots)
{
    u8 row = (u8)(LO(dots) | rd8(dots_at));
    u8 shadow;

    wr8(dots_at, row);
    shadow = LO(W(HI(dots), row) >> 1);
    wr8(shadow_at, shadow | rd8(shadow_at));
}

/*
 * @routine C3:A8B1 MenuLetterJoin
 * WHAT IT DOES: Joins one letter, with its shadow, onto the strip and moves the pen on by its width.
 * HOW: Each of the 11 rows is put in the middle of the four bytes at $E7, moved sideways to the pen's
 * dot within its tile, and its three bytes that count are joined into three neighbouring columns of
 * tiles, right to left. The shadow is taken from the joined row, so it also falls from the dots of the
 * letter before. The US version takes the width from a table that begins $20 letters later than the
 * letter's number here; in the Japanese version all letters have the width at $B6.
 * WAITS: no.
 * Entry: A is the letter. Exit: true if the pen passed 255.
 */
bool MenuLetterJoin(u8 letter)
{
    u16 row_at, tile_at;
    u8 pen, width;
    bool passed = false;

    wr8(WRMPYA, letter);
    wr8(WRMPYB, LETTER_BYTES);
    wr8(menu_scratch_entry, LETTER_ROWS);
    row_at = rd16(RDMPYL);
    row_at = (u16)(row_at + rd16(menu_scratch_address_2));
    tile_at = (u16)((rd8(menu_letter_pen) & 0xF8) << 2);
    tile_at = (u16)(tile_at + rd16(menu_scratch_bank_2));
    do {
        u16 dots = rd16(battle_letters + row_at);

        wr16(menu_scratch_address_1, 0);
        wr16(menu_scratch_bank_1, 0);
        wr16(menu_scratch_address_1 + 1, dots);
        MenuLetterShift();
        join_letter_byte(menu_letter_strip + 72 + tile_at, menu_letter_strip + 75 + tile_at, rd16(menu_scratch_address_1));
        join_letter_byte(menu_letter_strip + 40 + tile_at, menu_letter_strip + 43 + tile_at, rd16(menu_scratch_address_1 + 1));
        join_letter_byte(menu_letter_strip + 8 + tile_at, menu_letter_strip + 11 + tile_at, HI(rd16(menu_scratch_address_1 + 1)));
        tile_at = (u16)(tile_at + 2);
        row_at = (u16)(row_at + 2);
    } while (dec8(menu_scratch_entry) != 0);
    pen = rd8(menu_letter_pen);
#if JP
    width = rd8(menu_letter_width);
#else
    width = rd8(letter_widths + (u8)(letter + 0x20));
#endif
    pen = add8(pen, width, &passed);
    wr8(menu_letter_pen, pen);
    return passed;
}

/*
 * @routine C3:A94F MenuLetterShift
 * WHAT IT DOES: Moves a letter's row sideways to the pen's dot within its tile.
 * HOW: The pen's low three bits choose one of eight entries: four dots to the left for 0, down to
 * three to the right for 7. The row begins in the middle of the four bytes, half a tile in.
 * WAITS: no.
 * Entry: the row at $E8, with $E7 and $EA clear. Exit: the row moved, at $E7 to $EA.
 */
void MenuLetterShift(void)
{
    MenuLetterShiftTable((u16)((rd8(menu_letter_pen) & 7) << 1));
}

/* The four bytes at $E7 one dot to the left. */
static void row_left(void)
{
    u16 low = rd16(menu_scratch_address_1);
    u16 high;

    wr16(menu_scratch_address_1, (u16)(low << 1));
    high = rd16(menu_scratch_bank_1);
    wr16(menu_scratch_bank_1, (u16)(high << 1 | low >> 15));
}

/* The four bytes at $E7 one dot to the right. */
static void row_right(void)
{
    u16 high = rd16(menu_scratch_bank_1);
    u16 low;

    wr16(menu_scratch_bank_1, (u16)(high >> 1));
    low = rd16(menu_scratch_address_1);
    wr16(menu_scratch_address_1, (u16)(low >> 1 | (high & 1) << 15));
}

/*
 * @routine C3:A96F MenuLetterLeftFour
 * WHAT IT DOES: Moves the letter's row four dots to the left.
 * HOW: One dot, then on into the next three.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterLeftFour(void)
{
    row_left();
    MenuLetterLeftThree();
}

/*
 * @routine C3:A973 MenuLetterLeftThree
 * WHAT IT DOES: Moves the letter's row three dots to the left.
 * HOW: One dot, then on into the next two.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterLeftThree(void)
{
    row_left();
    MenuLetterLeftTwo();
}

/*
 * @routine C3:A977 MenuLetterLeftTwo
 * WHAT IT DOES: Moves the letter's row two dots to the left.
 * HOW: One dot, then on into the next.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterLeftTwo(void)
{
    row_left();
    MenuLetterLeftOne();
}

/*
 * @routine C3:A97B MenuLetterLeftOne
 * WHAT IT DOES: Moves the letter's row one dot to the left.
 * HOW: A 32-bit shift in two halves.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterLeftOne(void)
{
    row_left();
    MenuLetterStay();
}

/*
 * @routine C3:A97F MenuLetterStay
 * WHAT IT DOES: Leaves the letter's row where it is.
 * HOW: A lone return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLetterStay(void)
{
}

/*
 * @routine C3:A980 MenuLetterRightFour
 * WHAT IT DOES: Moves the letter's row four dots to the right.
 * HOW: One dot, then on into the next three. It is a ninth entry of the table, which three bits
 * cannot choose.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterRightFour(void)
{
    row_right();
    MenuLetterRightThree();
}

/*
 * @routine C3:A984 MenuLetterRightThree
 * WHAT IT DOES: Moves the letter's row three dots to the right.
 * HOW: One dot, then on into the next two.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterRightThree(void)
{
    row_right();
    MenuLetterRightTwo();
}

/*
 * @routine C3:A988 MenuLetterRightTwo
 * WHAT IT DOES: Moves the letter's row two dots to the right.
 * HOW: One dot, then on into the next.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterRightTwo(void)
{
    row_right();
    MenuLetterRightOne();
}

/*
 * @routine C3:A98C MenuLetterRightOne
 * WHAT IT DOES: Moves the letter's row one dot to the right.
 * HOW: A 32-bit shift in two halves.
 * WAITS: no.
 * Entry: the row at $E7 to $EA. Exit: the row moved.
 */
void MenuLetterRightOne(void)
{
    row_right();
}

/*
 * @routine C3:A991 MenuLetterStripAsk
 * WHAT IT DOES: Asks the vertical blank to send the strip of letters to video memory.
 * HOW: To $6800, from $7E:A271, $700 bytes, as the orders at $1B, $1D, $1F and $19; bit 0 of $45 is
 * cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLetterStripAsk(void)
{
    wr16(menu_send_second_to, 0x6800);
    wr16(menu_send_second_from, PTR(menu_letter_strip));
    wr16(menu_send_second_size, STRIP_MOST);
    wr8(menu_send_second_from + 2, BANK(menu_letter_strip));
    clear8(menu_mode_flags, 0x01);
}

/*
 * @routine C3:A9A9 MenuOwnedLettersSend
 * WHAT IT DOES: Draws the short word that the item list shows beside the count (US: "Owned:"), letter
 * by letter, into video memory from $6C00 on.
 * HOW: The word is copied from ROM to $7E:9EC9. Each letter gets a strip of its own, two tiles wide,
 * and is sent at once, $20 words further on each time. In the Japanese version a letter may have a
 * mark before it that chooses its set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOwnedLettersSend(void)
{
    enum { WORD_BYTES = VER(9, 17), LETTERS_TO = 0x6C00, LETTER_STEP = 0x20 };
    u16 at = rd16(zero_word);
    u8 letter;

    do {
        wr8(menu_letter_text + at, rd8(owned_word + at));
        at++;
    } while (at != WORD_BYTES);
    wr16(menu_scratch_word_1, LETTERS_TO);
    at = 0;
    while ((letter = rd8(menu_letter_text + at)) != 0) {
#if JP
        struct r_a8_x16 read = MenuLetterFind(letter, at);

        letter = read.a;
        at = read.x;
#else
        letter = MenuLetterNumber(letter);
#endif
        MenuLetterAlone(letter);
        at++;
        MenuSmallTextSendNow(rd16(menu_scratch_word_1));
        wr16(menu_scratch_word_1, (u16)(rd16(menu_scratch_word_1) + LETTER_STEP));
    }
    MenuAskAlsoReset();
}

/*
 * @routine C3:A9E5 MenuLetterAlone
 * WHAT IT DOES: Draws one letter into a clean strip.
 * HOW: Clears two columns of tiles, puts the pen to the left end and joins the letter.
 * WAITS: no.
 * Entry: A is the letter. Exit: nothing.
 */
void MenuLetterAlone(u8 letter)
{
    wr16(menu_scratch_word_2, 0x40);
    MenuLetterStripClear();
    wr8(menu_letter_pen, 0);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
    MenuLetterJoin(letter);
}

/*
 * @routine C3:B437 MenuLetterStripClear
 * WHAT IT DOES: Clears the strip of letters.
 * HOW: Words of 0 from $7E:A271 on. In the US version five steps of the menu that only the Japanese
 * one uses point here too.
 * WAITS: no.
 * Entry: $F3 is how many bytes, even and not 0. Exit: nothing.
 */
void MenuLetterStripClear(void)
{
    u16 at = 0;

    do {
        wr16(menu_letter_strip + at, 0);
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_word_2));
}
