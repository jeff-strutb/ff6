/*
 * Letters of battle messages, drawn dot by dot into a picture of one line of text, 256 dots
 * wide and 16 high, which then goes to video memory as tiles of four colours.
 */
#include "ff6.h"

enum {
    LETTER_BYTES = 22,      /* eleven lines of two bytes in the font at C4:90C0 */
    LETTER_LINES = 11,
    PICTURE_SIZE = 0x400,
    FIRST_LETTER = VER(0x80, 0x20)
};

/*
 * @routine C1:5DB8 BattleGfxMessageClearPicture
 * WHAT IT DOES: Wipes the picture of a line of message text.
 * HOW: Clears 1,024 bytes from $E33F on, in four quarters at once.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxMessageClearPicture(void)
{
    for (u16 i = 0; i != PICTURE_SIZE / 4; i += 2) {
        wr16(message_picture + i, 0);
        wr16(message_picture + 256 + i, 0);
        wr16(message_picture + 512 + i, 0);
        wr16(message_picture + 768 + i, 0);
    }
    return 0;
}

#if JP
/*
 * @routine_jp C1:60C7 BattleGfxMessageKanjiPageOne
 * WHAT IT DOES: Message code $1C of the Japanese version: writes one of 256 more letters,
 * by the number in the next byte.
 * HOW: These letters start $1340 bytes into the font, after the 224 usual ones.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageKanjiPageOne(void)
{
    return BattleGfxMessageKanji(0x1340, 0);
}

/*
 * @routine_jp C1:60CE BattleGfxMessageKanjiPageTwo
 * WHAT IT DOES: Message code $1D of the Japanese version: writes one of the next 256
 * letters, by the number in the next byte.
 * HOW: These letters start $2940 bytes into the font.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageKanjiPageTwo(void)
{
    return BattleGfxMessageKanji(0x2940, 0);
}

/*
 * @routine_jp C1:60D5 BattleGfxMessageKanjiPageThree
 * WHAT IT DOES: Message code $1E of the Japanese version: writes one of the next 256
 * letters, by the number in the next byte.
 * HOW: These letters start $3F40 bytes into the font.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageKanjiPageThree(void)
{
    return BattleGfxMessageKanji(0x3F40, 0);
}

/*
 * @routine_jp C1:60DC BattleGfxMessageKanjiPageFour
 * WHAT IT DOES: Message code $1F of the Japanese version: writes one of the last 256
 * letters, by the number in the next byte.
 * HOW: These letters start $5540 bytes into the font.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: nothing. Exit: the last value looked at.
 */
u16 BattleGfxMessageKanjiPageFour(void)
{
    return BattleGfxMessageKanji(0x5540, 0);
}

/*
 * @routine_jp C1:60E1 BattleGfxMessageKanji
 * WHAT IT DOES: Writes the letter that the next byte of the message names, from one page
 * of the font.
 * HOW: The byte times 22 plus the start of the page is the letter's place in the font.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the page's offset in the font; the caller's X, kept for it.
 * Exit: the last value looked at.
 */
u16 BattleGfxMessageKanji(u16 page, u16 kept)
{
    u16 a, place;

    wr16(display_scratch_7, page);
    BattleGfxNextTextByte();
    wr8(display_scratch_10, rd8(rd24(battle_text_pointer)));
    wr8(display_scratch_11, LETTER_BYTES);
    a = BattleGfxMultiplyBytes();
    place = rd16(display_scratch_12);
    place += rd16(display_scratch_7);
    wr16(display_scratch_12, place);
    return BattleGfxMessageDrawLetter(a, kept);
}
#endif

#if !JP
/*
 * @routine C1:610E BattleGfxMessagePutLetter
 * WHAT IT DOES: Writes one letter of a message.
 * HOW: Keeps the letter at $ECF0, by which its width is found later, and goes on into the
 * common part. The Japanese version has no such door, all its letters being equally wide.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the letter. Exit: the last value looked at.
 */
u16 BattleGfxMessagePutLetter(u8 letter)
{
    wr8(message_letter, letter);
    return BattleGfxMessageFindLetter(letter);
}
#endif

/*
 * @routine C1:6111 BattleGfxMessageFindLetter
 * WHAT IT DOES: Finds a letter in the font and draws it.
 * HOW: Letters start at $80 (at $20 in the Japanese version) and are 22 bytes each; the
 * multiplier gives the place, which goes to $0026.
 * WAITS: for the vertical blank, where letters are shown one by one.
 * Entry: the letter. Exit: the last value looked at.
 */
u16 BattleGfxMessageFindLetter(u8 letter)
{
    wr8(display_scratch_10, letter - FIRST_LETTER);
    wr8(display_scratch_11, LETTER_BYTES);
    return BattleGfxMessageDrawLetter(BattleGfxMultiplyBytes(), 0);
}

/* Dots that a line loses at its right end go into $0012 from the top down. */
static void push_dot(u16 line)
{
    wr16(display_scratch_2, (line & 1) << 15 | rd16(display_scratch_2) >> 1);
}

/* One line of a letter, moved to where the pen stands within its eight dots. A letter is
   twelve dots wide at the right end of its 16: a pen in the right half moves it right by 0
   to 3, a pen in the left half moves it left by 4 to 1. */
static u16 letter_line(u16 from, bool right_half)
{
    u16 line;

    if (right_half) {
        u16 moves;

        wr16(display_scratch_2, 0);
        moves = rd16(display_scratch_6);
        wr16(display_scratch_5, moves);
        line = rd16(battle_letters + from);
        if (moves != 0) {
            do {
                push_dot(line);
                line >>= 1;
            } while (dec16(display_scratch_5) != 0);
        }
    } else {
        wr16(display_scratch_5, rd16(display_scratch_6));
        wr16(display_scratch_2, 0);
        line = rd16(battle_letters + from);
        do {
            line <<= 1;
        } while (dec16(display_scratch_5) != 0);
    }
    return line;
}

/* The same line one dot further right, for the shadow. */
static u16 shadow_line(void)
{
    u16 line = rd16(display_scratch_10);

    push_dot(line);
    line >>= 1;
    wr16(display_scratch_10, line);
    return line;
}

/* A bright line: both planes, which is colour 3, and its shadow, colour 1, one line down.
   The three columns are 32 bytes apart. */
static void draw_bright(u16 at, u16 line, bool right_half)
{
    set8(message_picture + 40 + at, LO(line));
    set8(message_picture + 41 + at, rd8(display_scratch_10));
    set8(message_picture + 8 + at, HI(line));
    set8(message_picture + 9 + at, rd8(display_scratch_10 + 1));
    if (right_half) {
        set8(message_picture + 72 + at, rd8(display_scratch_2 + 1));
        set8(message_picture + 73 + at, rd8(display_scratch_2 + 1));
    }
    line = shadow_line();
    set8(message_picture + 42 + at, LO(line));
    set8(message_picture + 10 + at, HI(line));
    /* A line moved left has nothing over here: the original looks at the wrong byte then,
       and both are 0. */
    set8(message_picture + 74 + at, rd8(right_half ? (display_scratch_2 + 1) : display_scratch_2));
}

/* Dots of a dimmed letter: set in the second plane, taken out of the first, colour 2. The
   dots in `spared` keep their first plane. */
static void dim_dots(u32 second, u32 first, u8 dots, u8 spared)
{
    dots |= rd8(second);
    wr8(second, dots);
    dots &= rd8(first);
    dots = (dots ^ 0xFF) | spared;
    dots &= rd8(first);
    wr8(first, dots);
}

/* A dimmed line and its shadow. $0028 is what lies left of the pen, the letter before. */
static void draw_dimmed(u16 at, u16 line, bool right_half)
{
    dim_dots(message_picture + 41 + at, message_picture + 40 + at, LO(line), 0);
    dim_dots(message_picture + 9 + at, message_picture + 8 + at, HI(line), rd8(display_scratch_13));
    if (right_half) {
        dim_dots(message_picture + 73 + at, message_picture + 72 + at, rd8(display_scratch_2 + 1), 0);
    }
    line = shadow_line();
    set8(message_picture + 42 + at, LO(line));
    set8(message_picture + 10 + at, HI(line));
    set8(message_picture + 74 + at, rd8(display_scratch_2 + 1));
}

/*
 * @routine C1:611F BattleGfxMessageDrawLetter
 * WHAT IT DOES: Draws a letter into the message's picture at the pen, with a shadow at its
 * lower right, moves the pen on by the letter's width, and shows it unless the message is
 * to appear all at once.
 * HOW: The pen at $007A gives the column of eight dots and how far the letter's lines are
 * moved within it. Eleven lines go in from line 4 of the picture down. With $004B set the
 * letter is dimmed: colour 2 in place of 3. The dots left of the pen, from a table at
 * C1:624B, are spared then. Widths come from C4:8FC0; every Japanese letter is 13 wide.
 * WAITS: for the vertical blank, unless $62AC is set.
 * Entry: the high byte of A, always 0, goes into the place; $0026 the letter's place in the
 * font; the caller's X, which the original puts back at the end. Exit: the last value looked at.
 */
u16 BattleGfxMessageDrawLetter(u16 a, u16 kept)
{
    bool dimmed = rd8(message_dimmed) != 0;
    bool right_half;
    u16 at, from;
    u8 width, at_once;

    (void)kept;
    if (dimmed) {
        u16 dots = W(HI(a), rd8(message_pen) & 7);

        wr8(display_scratch_13, rd8(dots_left_of_pen + dots));
    }
    at = (u16)(W(HI(a), rd8(message_pen) & 0xF8) << 2);
    wr16(display_scratch_7, LETTER_LINES);
    right_half = (rd16(message_pen) & 4) != 0;
    if (right_half) {
        wr16(display_scratch_6, rd16(message_pen) & 3);
    } else {
        u16 which = (rd16(message_pen) & 3) << 1;

        wr16(display_scratch_6, rd16(letter_moves_left + which));
    }
    from = rd16(display_scratch_12);

    do {
        u16 line = letter_line(from, right_half);

        wr16(display_scratch_10, line);
        if (dimmed) {
            draw_dimmed(at, line, right_half);
        } else {
            draw_bright(at, line, right_half);
        }
        at += 2;
        from += 2;
    } while (dec16(display_scratch_7) != 0);

#if JP
    width = 13;
#else
    width = rd8(letter_widths + (u8)(rd8(message_letter) - 0x60));
#endif
    wr8(message_pen, width + rd8(message_pen));
    at_once = rd8(text_at_once);
    return at_once != 0 ? at_once : BattleGfxMessageShow();
}

/*
 * @routine C1:6398 BattleGfxMessageSendPicture
 * WHAT IT DOES: Sends the picture of a line of message text to video memory.
 * HOW: 1,024 bytes from $E33F to the place at $E9BF.
 * WAITS: for the vertical blank, until it is sent.
 * Entry: the high byte of A, given on. Exit: what the sending hands back.
 */
u16 BattleGfxMessageSendPicture(u16 a)
{
    wr16(display_scratch_1, PICTURE_SIZE);
    return BattleGfxSendInPieces(W(HI(a), 0x7E), PTR(message_picture), rd16(text_page_vram));
}
