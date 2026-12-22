/*
 * The text of a row in a battle menu's list, turned into tiles. The text at $004F is
 * letters and codes and ends with 0; bytes below $20 are codes. Every letter takes one
 * tile in the lower line, and the tile over it in the upper line is blank, or in the
 * Japanese version the mark that some letters carry.
 */
#include "ff6.h"

enum {
    NO_NAME = 0xFF,
    BLANK = 0xFF,
    FIRST_CODE_PAST = 0x20,
    FIRST_ESPER = 0x36,     /* attack numbers: spells, espers, then the others */
    FIRST_OTHER_ATTACK = 0x51,
    ESPER_NAME_SIZE = 8,
    ATTACK_NAME_SIZE = 10,
    SPELL_NAME_SIZE = VER(7, 5),
    ITEM_NAME_SIZE = VER(13, 9),
    MAGITEK_NAME_SIZE = VER(10, 8),
    DIGIT_ZERO = VER(0xB4, 0x53),
    TO_BLANK = BLANK - DIGIT_ZERO   /* what makes a digit nought a blank */
};

/* What the text pointer is at. */
static u8 text_byte(void)
{
    return rd8(AT(0x7E, rd16(row_text_pointer)));
}

static void step_text(void)
{
    if (inc8(row_text_pointer) == 0) {
        inc8(row_text_pointer + 1);
    }
}

/* One letter as it is in the game's text; the Japanese version looks for a mark first. */
static struct r_a16_y16 put_letter(u16 a, u8 letter, u16 at)
{
#if JP
    return BattleGfxRowTextPutKana(W(HI(a), letter), at);
#else
    return BattleGfxRowTextPutTile(W(HI(a), letter), at);
#endif
}

/* As many letters of a name as $0040 says. */
static struct r_a16_y16 put_letters(u16 a, u32 from, u16 at)
{
    struct r_a16_y16 now = { a, at };

    do {
        now = put_letter(now.a, rd8(from), now.y);
        from++;
    } while (dec8(battle_nmi_scratch_11) != 0);
    return now;
}

/* Tens and ones by taking ten away again and again; the tens are counted at `count`. */
static u8 split_tens(u8 number, u32 count)
{
    while (number >= 10) {
        number -= 10;
        inc8(count);
    }
    return number;
}

/*
 * @routine C1:63A8 BattleGfxRowTextWrite
 * WHAT IT DOES: Turns the text of one row of a list into tiles.
 * HOW: The places come from $88DD on: the text, the tiles, how many tiles there are to a
 * line and the tiles' second byte, which goes into three words at $0055, $0057 and $0059
 * together with the blank and the two marks. The lower line is one line of tiles after the
 * upper. Then letters and codes in turn until a 0.
 * WAITS: no.
 * Entry: nothing.
 * Exit: 0.
 */
u16 BattleGfxRowTextWrite(void)
{
    u16 a;
    u8 look = rd8(list_row_attributes);
    u16 at;
    u8 c, line;
    bool carry = false;

    wr8(row_blank_tile + 1, look);
    wr8(row_mark_tile_first + 1, look);
    wr8(row_mark_tile_second + 1, look);
    line = rd8(list_row_width);
    wr8(list_row_width, line << 1);
    wr8(battle_nmi_scratch_1 + 1, 0);
    wr16(row_text_pointer, rd16(list_row_text_address));
    wr16(row_upper_tiles, rd16(list_row_map_place));
    line = rd8(row_upper_tiles);
    wr8(row_lower_tiles, add8(line, rd8(list_row_width), &carry));
    wr8(row_lower_tiles + 1, add8(rd8(row_upper_tiles + 1), 0, &carry));
    at = rd16(zero_word);
    a = W(look, 0);

    while ((c = text_byte()) != 0) {
        struct r_a16_y16 now;

        if (c < FIRST_CODE_PAST) {
            now = BattleGfxRowTextCode(W(HI(a), c), at);
        } else {
            now = put_letter(a, c, at);
        }
        a = now.a;
        at = now.y;
        step_text();
    }
    return 0;
}

/*
 * @routine C1:63F4 BattleGfxRowTextStep
 * WHAT IT DOES: Moves on to the next byte of a row's text.
 * HOW: Adds 1 to the pointer at $004F, a byte at a time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxRowTextStep(void)
{
    step_text();
}

#if JP
/*
 * @routine_jp C1:63D3 BattleGfxRowTextPutKana
 * WHAT IT DOES: Puts one letter of the Japanese text into the row, with its mark over it if
 * it has one.
 * HOW: Letters below $53 are those with a mark; all others go on into the plain routine.
 * WAITS: no.
 * Entry: the letter in the low byte, the tile's second byte in the high one, and the
 * offset in the row. Exit: the tile put above, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextPutKana(u16 letter, u16 at)
{
    if (LO(letter) < 0x53) {
        return BattleGfxRowTextPutMarked(letter, at);
    }
    return BattleGfxRowTextPutTile(letter, at);
}
#endif

/*
 * @routine C1:63FB BattleGfxRowTextPutTile
 * WHAT IT DOES: Puts one tile into the lower line of the row and a blank over it.
 * HOW: The word goes in as it is; the blank is the word at $0055.
 * WAITS: no.
 * Entry: the tile and its second byte, and the offset in the row.
 * Exit: the blank's word, whose high byte serves the next letter, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextPutTile(u16 tile, u16 at)
{
    u16 above;

    wr16(AT(0x7E, rd16(row_lower_tiles)) + at, tile);
    above = rd16(row_blank_tile);
    wr16(AT(0x7E, rd16(row_upper_tiles)) + at, above);
    return (struct r_a16_y16){ above, at + 2 };
}

#if JP
/*
 * @routine_jp C1:63E4 BattleGfxRowTextPutMarked
 * WHAT IT DOES: Puts a letter that carries a mark into the row, the plain letter below and
 * the mark above.
 * HOW: Letters from $49 on are 23 before their plain ones and take the mark at $0059, the
 * others are 64 before theirs and take the one at $0057.
 * WAITS: no.
 * Entry: the letter in the low byte, the tile's second byte in the high one, and the
 * offset in the row. Exit: the mark's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextPutMarked(u16 letter, u16 at)
{
    u8 plain;
    u16 mark;

    if (LO(letter) < 0x49) {
        plain = LO(letter) + 0x40;
        wr16(AT(0x7E, rd16(row_lower_tiles)) + at, W(HI(letter), plain));
        mark = rd16(row_mark_tile_first);
    } else {
        plain = LO(letter) + 0x17;
        wr16(AT(0x7E, rd16(row_lower_tiles)) + at, W(HI(letter), plain));
        mark = rd16(row_mark_tile_second);
    }
    wr16(AT(0x7E, rd16(row_upper_tiles)) + at, mark);
    return (struct r_a16_y16){ mark, at + 2 };
}
#endif

/*
 * @routine C1:6408 BattleGfxRowTextCode
 * WHAT IT DOES: Does what one of the codes in a row's text asks for.
 * HOW: The code, doubled at $002C, picks a routine; $002D is the index's high byte, 0.
 * WAITS: no.
 * Entry: the code in the low byte, the tiles' second byte in the high one, and the offset
 * in the row. Exit: what the code's routine hands back.
 */
struct r_a16_y16 BattleGfxRowTextCode(u16 code, u16 at)
{
    u8 twice;
    u16 index;

    wr8(battle_nmi_scratch_1, LO(code));
    twice = rd8(battle_nmi_scratch_1);
    wr8(battle_nmi_scratch_1, twice << 1);
    index = rd16(battle_nmi_scratch_1);
    return BattleGfxRowTextCodeTable(index, code, at);
}

/*
 * @routine C1:6447 BattleGfxRowTextNumberThree
 * WHAT IT DOES: Code $16: writes the next byte as a number of three places.
 * HOW: Hundreds and tens are counted at $0040 and $0041. A nought in front becomes a
 * blank; the ones are always written.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextNumberThree(u16 a, u16 at)
{
    struct r_a16_y16 now;
    u8 ones, digit, both;

    BattleGfxRowTextStep();
    wr8(battle_nmi_scratch_11, 0);
    wr8(battle_nmi_scratch_11 + 1, 0);
    ones = text_byte();
    while (ones >= 100) {
        ones -= 100;
        inc8(battle_nmi_scratch_11);
    }
    ones = split_tens(ones, battle_nmi_scratch_11 + 1);

    digit = rd8(battle_nmi_scratch_11);
    if (digit == 0) {
        digit = TO_BLANK;
    }
    now = BattleGfxRowTextPutTile(W(HI(a), digit + DIGIT_ZERO), at);
    both = rd8(battle_nmi_scratch_11 + 1);
    both |= rd8(battle_nmi_scratch_11);
    if (both == 0) {
        now = BattleGfxRowTextPutTile(W(HI(now.a), BLANK), now.y);
    } else {
        now = BattleGfxRowTextPutTile(W(HI(now.a), rd8(battle_nmi_scratch_11 + 1) + DIGIT_ZERO), now.y);
    }
    return BattleGfxRowTextDigit(W(HI(now.a), ones), now.y);
}

/*
 * @routine C1:648B BattleGfxRowTextDigit
 * WHAT IT DOES: Writes one digit.
 * HOW: The digits' tiles follow each other from $B4 on, in the Japanese version from $53.
 * WAITS: no.
 * Entry: the digit, the tiles' second byte in the high byte, and the offset in the row.
 * Exit: the blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextDigit(u16 digit, u16 at)
{
    return BattleGfxRowTextPutTile(W(HI(digit), LO(digit) + DIGIT_ZERO), at);
}

/*
 * @routine C1:6491 BattleGfxRowTextNumberTwo
 * WHAT IT DOES: Code 2: writes the next byte as a number of two places. For 0 it writes two
 * blanks.
 * HOW: Tens are counted at $0040, the ones kept at $0041.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextNumberTwo(u16 a, u16 at)
{
    struct r_a16_y16 now;
    u8 digit, both;

    BattleGfxRowTextStep();
    wr8(battle_nmi_scratch_11, 0);
    wr8(battle_nmi_scratch_11 + 1, split_tens(text_byte(), battle_nmi_scratch_11));
    digit = rd8(battle_nmi_scratch_11);
    if (digit == 0) {
        digit = TO_BLANK;
    }
    now = BattleGfxRowTextPutTile(W(HI(a), digit + DIGIT_ZERO), at);
    both = rd8(battle_nmi_scratch_11 + 1);
    both |= rd8(battle_nmi_scratch_11);
    if (both == 0) {
        return BattleGfxRowTextPutTile(W(HI(now.a), BLANK), now.y);
    }
    return BattleGfxRowTextPutTile(W(HI(now.a), rd8(battle_nmi_scratch_11 + 1) + DIGIT_ZERO), now.y);
}

/*
 * @routine C1:64C6 BattleGfxRowTextRawTile
 * WHAT IT DOES: Code 3: puts the next byte into the row as it is, for tiles whose numbers
 * would be taken for codes.
 * HOW: Steps the text on to it and puts it in.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextRawTile(u16 a, u16 at)
{
    BattleGfxRowTextStep();
    return BattleGfxRowTextPutTile(W(HI(a), text_byte()), at);
}

/*
 * @routine C1:64CE BattleGfxRowTextSetLook
 * WHAT IT DOES: Code 4: takes the next byte as the second byte of all tiles from here on,
 * which is how names that cannot be chosen turn grey.
 * HOW: Writes it into the blank's word and the two marks' and hands it back for the next
 * letter.
 * WAITS: no.
 * Entry: nothing.
 * Exit: the new second byte in the high byte.
 */
u16 BattleGfxRowTextSetLook(void)
{
    u8 look;

    BattleGfxRowTextStep();
    look = text_byte();
    wr8(row_blank_tile + 1, look);
    wr8(row_mark_tile_first + 1, look);
    wr8(row_mark_tile_second + 1, look);
    return W(look, 0);
}

/*
 * @routine C1:64DB BattleGfxRowTextBlanks
 * WHAT IT DOES: Code 5: writes as many blanks as the next byte says.
 * HOW: Counts them down at $0040; 0 would mean 256.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextBlanks(u16 a, u16 at)
{
    struct r_a16_y16 now = { a, at };

    BattleGfxRowTextStep();
    wr8(battle_nmi_scratch_11, text_byte());
    do {
        now = BattleGfxRowTextPutTile(W(HI(now.a), BLANK), now.y);
    } while (dec8(battle_nmi_scratch_11) != 0);
    return now;
}

/*
 * @routine C1:64EC BattleGfxRowTextMagitekName
 * WHAT IT DOES: Code 6: writes the name of the Magitek attack whose number is the next
 * byte.
 * HOW: Names of ten letters (eight in the Japanese version) at E6:F9AD. For $FF it writes
 * as many blanks.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextMagitekName(u16 a, u16 at)
{
    u8 number;

    BattleGfxRowTextStep();
    number = text_byte();
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), MAGITEK_NAME_SIZE), at);
    }
    wr8(battle_nmi_scratch_1, number);
    wr8(battle_nmi_scratch_2, MAGITEK_NAME_SIZE);
    wr8(battle_nmi_scratch_11, MAGITEK_NAME_SIZE);
    (void)BattleGfxMultiplyBytesByShifts(false);
    return put_letters(a, magitek_names + rd16(battle_nmi_scratch_3), at);
}

/*
 * @routine C1:6514 BattleGfxRowTextItemKind
 * WHAT IT DOES: In the US version code $12: writes the kind of the item whose number is the
 * next byte, "SWORD" and so on. In the Japanese version this is code $0E and writes the
 * item's name.
 * HOW: The first letter of an item's name is the little picture of its kind, $D8 and up,
 * and picks one of the seven letter words at D2:6F00. For no item, or one without a
 * picture, it writes seven blanks. The Japanese names are nine letters at D2:B300, and so
 * are the blanks. The colour is taken anew from $0056.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextItemKind(u16 a, u16 at)
{
#if JP
    u8 number;
    u16 name;

    BattleGfxRowTextStep();
    number = text_byte();
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), ITEM_NAME_SIZE), at);
    }
    wr8(battle_nmi_scratch_1, number);
    name = rd16(battle_nmi_scratch_1) << 3;
    name += rd16(battle_nmi_scratch_1);
    a = W(rd8(row_blank_tile + 1), 0);
    wr8(battle_nmi_scratch_11, ITEM_NAME_SIZE);
    return put_letters(a, item_names + name, at);
#else
    enum { KIND_SIZE = 7, FIRST_PICTURE = 0xD8 };
    u8 number, picture;
    u16 kind;

    BattleGfxRowTextStep();
    number = text_byte();
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), KIND_SIZE), at);
    }
    wr8(battle_nmi_scratch_1, number);
    wr8(battle_nmi_scratch_2, ITEM_NAME_SIZE);
    (void)BattleGfxMultiplyBytesByShifts(false);
    picture = rd8(item_names + rd16(battle_nmi_scratch_3));
    if (picture == BLANK) {
        return BattleGfxListBlanks(W(HI(a), KIND_SIZE), at);
    }
    wr8(battle_nmi_scratch_1, picture - FIRST_PICTURE);
    wr8(battle_nmi_scratch_2, KIND_SIZE);
    wr8(battle_nmi_scratch_11, KIND_SIZE);
    (void)BattleGfxMultiplyBytesByShifts(picture >= FIRST_PICTURE);
    kind = rd16(battle_nmi_scratch_3);
    a = W(rd8(row_blank_tile + 1), 0);
    return put_letters(a, item_kind_names + kind, at);
#endif
}

#if !JP
/*
 * @routine C1:6555 BattleGfxRowTextItemName
 * WHAT IT DOES: Code $0E of the US version: writes the name of the item whose number is the
 * next byte.
 * HOW: Names of 13 letters at D2:B300, the first being the little picture of the item's
 * kind. For $FF it writes as many blanks. The colour is taken anew from $0056.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextItemName(u16 a, u16 at)
{
    u8 number;
    u16 name;

    BattleGfxRowTextStep();
    number = text_byte();
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), ITEM_NAME_SIZE), at);
    }
    wr8(battle_nmi_scratch_1, number);
    wr8(battle_nmi_scratch_2, ITEM_NAME_SIZE);
    (void)BattleGfxMultiplyBytesByShifts(false);
    name = rd16(battle_nmi_scratch_3);
    a = W(rd8(row_blank_tile + 1), 0);
    wr8(battle_nmi_scratch_11, ITEM_NAME_SIZE);
    return put_letters(a, item_names + name, at);
}
#endif

/*
 * @routine C1:6582 BattleGfxRowTextAttackNameWide
 * WHAT IT DOES: Code $11 of the US version: writes the name of the attack whose number is
 * the next byte, a spell's or a gap filled up to ten letters. In the Japanese version no
 * code leads here; the routine fills up to nine.
 * HOW: The US version calls the routine for attack names and adds three blanks after the
 * short names. The Japanese one does it all itself: espers of eight letters from E6:F6E1
 * and one blank, or other names of five letters and four blanks, in the colour at $0056.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextAttackNameWide(u16 a, u16 at)
{
#if JP
    enum { SHORT_BLANKS = 4 };
    struct r_a16_y16 now;
    u8 number;
    u16 name;

    BattleGfxRowTextStep();
    number = text_byte();
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), 9), at);
    }
    if (number >= FIRST_ESPER) {
        wr8(battle_nmi_scratch_1, number - FIRST_ESPER);
        name = (rd16(battle_nmi_scratch_1) & 0x00FF) << 3;
        a = W(rd8(row_blank_tile + 1), 0);
        wr8(battle_nmi_scratch_11, ESPER_NAME_SIZE);
        now = put_letters(a, esper_names + name, at);
        return put_letter(now.a, BLANK, now.y);
    }
    wr16(battle_nmi_scratch_2, number);
    name = number << 2;
    name += rd16(battle_nmi_scratch_2);
    a = W(rd8(row_blank_tile + 1), 0);
    wr8(battle_nmi_scratch_11, SPELL_NAME_SIZE);
    now = put_letters(a, lore_names + name, at);
    for (u8 i = 0; i < SHORT_BLANKS; i++) {
        now = put_letter(now.a, BLANK, now.y);
    }
    return now;
#else
    enum { SHORT_BLANKS = 3 };
    struct r_a16_y16 now = BattleGfxRowTextAttackName(a, at);
    u8 number = text_byte();

    if (number != NO_NAME && number >= FIRST_ESPER) {
        return (struct r_a16_y16){ W(HI(now.a), number), now.y };
    }
    return BattleGfxListBlanks(W(HI(now.a), SHORT_BLANKS), now.y);
#endif
}

/*
 * @routine C1:6595 BattleGfxRowTextAttackName
 * WHAT IT DOES: Code $0F: writes the name of the attack whose number is the next byte.
 * HOW: Three tables: spells of seven letters (five in the Japanese version), from $36 on
 * espers of eight, and in the US version from $51 on names of ten. For $FF it writes the
 * blanks of a spell. ORIGINAL BUG: from $36 on the number that the table starts with is
 * taken off, but the result is put into the wrong half of A. The name comes from far
 * behind the right one, and its first letter gets the number as its colour. The lists only
 * ask for spells here, so it does not show.
 * WAITS: no.
 * Entry: the tiles' second byte in the high byte of A, and the offset in the row.
 * Exit: the last blank's word, and the next offset.
 */
struct r_a16_y16 BattleGfxRowTextAttackName(u16 a, u16 at)
{
    u8 number;

    BattleGfxRowTextStep();
    number = text_byte();
    wr8(battle_nmi_scratch_1, number);
    if (number == NO_NAME) {
        return BattleGfxListBlanks(W(HI(a), SPELL_NAME_SIZE), at);
    }
    if (number < FIRST_ESPER) {
        wr8(battle_nmi_scratch_2, SPELL_NAME_SIZE);
        wr8(battle_nmi_scratch_11, SPELL_NAME_SIZE);
        (void)BattleGfxMultiplyBytesByShifts(false);
        return put_letters(a, VER(spell_names, lore_names) + rd16(battle_nmi_scratch_3), at);
    }
#if !JP
    if (number >= FIRST_OTHER_ATTACK) {
        a = W(number - FIRST_OTHER_ATTACK, 0);
        wr8(battle_nmi_scratch_2, ATTACK_NAME_SIZE);
        wr8(battle_nmi_scratch_11, ATTACK_NAME_SIZE);
        (void)BattleGfxMultiplyBytesByShifts(true);
        return put_letters(a, attack_names + rd16(battle_nmi_scratch_3), at);
    }
#endif
    a = W(number - FIRST_ESPER, 0);
    wr8(battle_nmi_scratch_2, ESPER_NAME_SIZE);
    wr8(battle_nmi_scratch_11, ESPER_NAME_SIZE);
    (void)BattleGfxMultiplyBytesByShifts(true);
    return put_letters(a, esper_names + rd16(battle_nmi_scratch_3), at);
}
