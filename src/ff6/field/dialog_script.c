/* The dialogue script: reading it byte by byte, its control codes, and the
   names and numbers it has put into the text. */
#include "ff6.h"

enum {
    NOT_EXPANDING = 0x80,   /* $CF when letters come straight from the script */
    FIRST_PAGE_CODE = 0x1B, /* control codes from here up name a page of the font */
    LETTER_BASE = VER(0x60, 0),     /* names are stored this far above the text's letters */
    NAME_END = VER(0x9F, 0xFF)      /* the filler $FF of a name, less LETTER_BASE */
};

/* The hardware's 8 by 8 multiplication. */
static u16 multiply(u8 a, u8 b)
{
    wr8(WRMPYA, a);
    wr8(WRMPYB, b);
    return rd16(RDMPYL);
}

/* Moves the script pointer on. The sum's top byte is what the callers hand back. */
static u16 step_script(u16 acc, u8 count)
{
    bool carry = false;
    u8 part;

    wr8(dialog_script, add8(count, rd8(dialog_script), &carry));
    wr8(dialog_script + 1, add8(rd8(dialog_script + 1), 0, &carry));
    part = add8(rd8(dialog_script + 2), 0, &carry);
    wr8(dialog_script + 2, part);
    return W(HI(acc), part);
}

/* Draws the letter at $CF of the expansion buffer, and with the last one goes
   back to the script, one byte on. */
static u16 draw_expanded_letter(u8 high)
{
    u16 at = W(high, rd8(dialog_expand_at));
    u16 acc;

#if JP
    u8 page = rd8(dialog_expansion + at);
    if (page < 0x20) {
        /* two bytes: the font's page and the letter in it */
        wr8(dialog_letter + 1, (u8)(page - FIRST_PAGE_CODE));
        wr8(dialog_letter, rd8(dialog_expansion + 1 + at));
        if (rd8(dialog_expansion + 2 + at) != 0) {
            acc = FieldDialogDrawLetter();
            inc8(dialog_expand_at);
            inc8(dialog_expand_at);
            return acc;
        }
    } else
#endif
    {
        wr8(dialog_letter, rd8(dialog_expansion + at));
        wr8(dialog_letter + 1, 0);
        if (rd8(dialog_expansion + 1 + at) != 0) {
            acc = FieldDialogDrawLetter();
            inc8(dialog_expand_at);
            return acc;
        }
    }
    wr8(dialog_expand_at, NOT_EXPANDING);
    return step_script(FieldDialogDrawLetter(), 1);
}

/* Closes the expansion buffer at `end` and draws its first letter. */
static u16 begin_expansion(u16 end)
{
    wr8(dialog_expansion + end, 0);
    wr8(dialog_expand_at, 0);
    return draw_expanded_letter(0);
}

/* Puts a stored name of at most `longest` letters into the buffer. */
static u16 expand_name(u32 from, u16 longest)
{
    u16 at = rd16(zero_word);

    do {
        u8 letter = (u8)(rd8(from) - LETTER_BASE);
        wr8(dialog_expansion + at, letter);
        if (letter == NAME_END) {
            break;
        }
        from++;
        at++;
    } while (at != longest);
    return begin_expansion(at);
}

#if JP
/* The same for six letters of the font's fifth page: each goes in as two bytes. */
static u16 expand_paged_name(u32 from)
{
    u16 at = rd16(zero_word);

    do {
        u8 letter;
        wr8(dialog_expansion + at, 0x1F);
        letter = rd8(from);
        wr8(dialog_expansion + 1 + at, letter);
        if (letter == NAME_END) {
            break;
        }
        from++;
        at = (u16)(at + 2);
    } while (at != 12);
    return begin_expansion(at);
}
#endif

/* Puts the seven digit number at $0755 into the buffer without its leading zeros. */
static u16 expand_number(void)
{
    u16 at, digit;

    wr8(field_scratch_1, 0);           /* set once a digit other than 0 has been met */
    at = rd16(zero_word);
    digit = at;
    do {
        bool show = rd8(field_scratch_1) != 0;
        if (!show && rd8(dialog_digits + digit) != 0) {
            inc8(field_scratch_1);
            show = true;
        }
        if (show) {
            wr8(dialog_expansion + at, (u8)(rd8(dialog_digits + digit) + VER(0x54, 0x53)));
            at++;
        }
        digit++;
    } while (digit != 7);
    return begin_expansion(at);
}

/* Puts a run of blanks into the buffer, as many as the code's second byte says. */
static u16 expand_blanks(void)
{
    u16 at;

    wr8(field_scratch_3, rd8(dialog_operand));
    wr8(field_scratch_3 + 1, 0);
    at = rd16(zero_word);
    do {
        wr8(dialog_expansion + at, VER(0x7F, 0xFF));
        at++;
    } while (at != rd16(field_scratch_3));
    wr8(dialog_expansion + at, 0);
    wr8(dialog_expand_at, 0);
    return step_script(0, 1);   /* the second byte is passed when the blanks are drawn */
}

/* One byte that stands for several letters. */
static u16 expand_phrase(u8 high, u8 code)
{
#if JP
    u16 entry = W(high, (u8)((code - 0xD8) << 1));
    u16 at, from;

    wr16(field_scratch_pointer, rd16(dialog_phrases + entry));
    wr8(field_scratch_pointer + 2, 0xC0);
    at = rd16(zero_word);
    from = at;
    for (;;) {
        u8 letter = rd8(rd24(field_scratch_pointer) + from);
        if (letter == 0) {
            break;
        }
        if (letter < 0x20) {    /* a page code: its letter follows */
            wr8(dialog_expansion + at, letter);
            from++;
            at++;
            letter = rd8(rd24(field_scratch_pointer) + from);
        }
        wr8(dialog_expansion + at, letter);
        from++;
        at++;
    }
    return begin_expansion(at);
#else
    u16 from = W(high, (u8)((code & 0x7F) << 1));

    wr16(field_scratch_pointer, PTR(letter_pairs));
    wr8(field_scratch_pointer + 2, BANK(letter_pairs));
    wr8(dialog_expansion, rd8(rd24(field_scratch_pointer) + from));
    from++;
    wr8(dialog_expansion + 1, rd8(rd24(field_scratch_pointer) + from));
    wr8(dialog_expansion + 2, 0);
    wr8(dialog_expand_at, 0);
    return draw_expanded_letter(0);
#endif
}

/* The script byte is a letter of the font's first page. */
static u16 draw_script_letter(void)
{
    wr8(dialog_letter, rd8(dialog_code));
    wr8(dialog_letter + 1, 0);
    return step_script(FieldDialogDrawLetter(), 1);
}

#if !JP
/*
 * @routine C0:824D FieldDialogWrapAndStep
 * WHAT IT DOES: Starts a new line when the word ahead would not fit into the
 * window, or else takes the script's next step.
 * HOW: The width of the word ahead is measured into $C0; if that and the pen
 * position $BF together pass 255 or reach the right edge $C8, the line ends
 * here. Only the US version wraps words by itself.
 * WAITS: no.
 * Entry: A's high byte goes on to the script step. Exit: A as the new line or
 * the script step left it.
 */
u16 FieldDialogWrapAndStep(u16 a)
{
    bool carry = false;
    u8 word_end;

    DialogMeasureWord(a);
    word_end = rd8(dialog_pen);
    word_end = add8(word_end, rd8(dialog_word_width), &carry);
    if (carry || word_end >= rd8(dialog_right_edge)) {
        return FieldDialogNewLine();
    }
    return FieldDialogStep(W(HI(a), word_end));
}
#endif

/*
 * @routine C0:825F FieldDialogStep
 * WHAT IT DOES: Takes one step through the dialogue script: draws one letter,
 * or carries out one control code.
 * HOW: While $CF is below $80 it is a place in the expansion buffer $7E:9183,
 * where names, numbers and phrases are spelt out up to a zero; the next letter
 * comes from there, and with the last one the script moves on. Otherwise the
 * byte at [$C9] and the one after it are fetched into $BD and $BE. Codes:
 * 0 ends the text (bit 7 of $0568), 1 starts a new line, 2 to 15 give the name
 * of a character (37 bytes apart at $1602), $10 pauses 60 frames, $11 pauses
 * 15 frames times the next byte, $12 sets the wait's countdown $056B to one
 * frame, after which the lines of a choice are forgotten, $13 starts a new
 * page, $14 gives a run of blanks, $15 marks a line of a choice at $0570,
 * $16 waits for a button but at most 15 frames times the next byte, $19 gives
 * the number at $0755, $1A the name of item $0583, $1B a name from the spell
 * list. Any other code below $20 picks the font page of the letter that
 * follows. In the US version a byte with bit 7 set stands for two letters from
 * C0:DFA0; in the Japanese one $D8 to $EF stand for phrases and $F0 to $FE for
 * character names in the first page's letters.
 * Original oddities: $1B steps four bytes to a name, which is not the spell
 * list's spacing; $14 with a count of 0 would fill 64 KB.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches some indexes.
 * Exit: A as the last sum or call left it.
 */
u16 FieldDialogStep(u16 a)
{
    u8 high = HI(a);
    u8 code;
    u16 at;

    if (!(rd8(dialog_expand_at) & 0x80)) {
        return draw_expanded_letter(high);
    }
    at = rd16(zero_word);
    wr8(dialog_code, rd8(rd24(dialog_script) + at));
    at++;
    wr8(dialog_operand, rd8(rd24(dialog_script) + at));
    code = rd8(dialog_code);

#if JP
    if (code == 0xFF || (code >= 0x20 && code < 0xD8)) {
        return draw_script_letter();
    }
    if (code >= 0xF0) {
        return expand_name(character_name + multiply((u8)(code - 0xF0), 37), 6);
    }
#else
    if (code >= 0x20 && code < 0x80) {
        return draw_script_letter();
    }
#endif
    if (code >= 0x20) {
        return expand_phrase(high, code);
    }
    if (code >= 0x02 && code < 0x10) {
        u16 character = multiply((u8)(code - 2), 37);
#if JP
        return expand_paged_name(character_name + character);
#else
        return expand_name(character_name + character, 6);
#endif
    }

    switch (code) {
    case 0x00: {
        u16 acc = FieldDialogNewPage();
        wr8(dialog_state, 0x80);
        return W(HI(acc), 0x80);
    }
    case 0x01:
        return step_script(FieldDialogNewLine(), 1);
    case 0x10:
        wr16(dialog_pause, 60);
        return step_script(a, 1);
    case 0x11:
        wr16(dialog_pause, multiply(rd8(dialog_operand), 15));
        return step_script(a, 2);
    case 0x12:
        wr16(dialog_wait_limit, 0x8001);
        return step_script(a, 1);
    case 0x13:
        return step_script(FieldDialogNewPage(), 1);
    case 0x14:
        return expand_blanks();
    case 0x15: {
        u16 choice = W(high, (u8)(rd8(choice_count) << 1));
        wr16(choice_cells + choice, rd16(dialog_cell));
        wr8(dialog_code, 0xFF);    /* the marker itself shows as a blank for the cursor */
        inc8(choice_count);
        return draw_script_letter();
    }
    case 0x16:
        wr16(dialog_wait_limit, multiply(rd8(dialog_operand), 15) | 0x8000);
        wr8(dialog_key_wait, 1);
        return step_script(0, 2);
    case 0x19:
        return expand_number();
    case 0x1A:
        return expand_name(item_names + 1 + multiply(rd8(dialog_item), VER(13, 9)), VER(12, 8));
    case 0x1B:
        return expand_name(spell_names + 1 + multiply(rd8(dialog_spell), 4), 4);
    default:
        wr8(dialog_letter + 1, (u8)(code - FIRST_PAGE_CODE));
        wr8(dialog_letter, rd8(dialog_operand));
        return step_script(FieldDialogDrawLetter(), 2);
    }
}

#if !JP
/*
 * @routine C0:848A FieldDialogBuildWidths
 * WHAT IT DOES: Lays out at $7E:9E00 how wide each of the 256 script bytes
 * comes out.
 * HOW: The first 128 are the font's own widths from C4:8FC0. The other 128 are
 * the bytes that stand for two letters: the pair is looked up at C0:DFA0 and
 * its two widths are added. All goes through the work RAM port.
 * WAITS: no.
 * Entry: A's high byte, zero in practice, reaches the index into the widths.
 * Exit: nothing.
 */
void FieldDialogBuildWidths(u16 a)
{
    u8 high = HI(a);
    u16 i;

    wr8(WMADDH, 0x7E);
    wr16(WMADDL, 0x9E00);
    i = rd16(zero_word);
    do {
        wr8(WMDATA, rd8(letter_widths + i));
        i++;
    } while (i != 0x80);

    wr16(field_scratch_pointer, PTR(letter_pairs));
    wr8(field_scratch_pointer + 2, BANK(letter_pairs));
    i = rd16(zero_word);
    do {
        u8 letter, width;

        wr8(field_scratch_1, 0);
        letter = rd8(rd24(field_scratch_pointer) + i);
        wr8(field_scratch_1, rd8(letter_widths + W(high, letter)));
        i++;
        letter = rd8(rd24(field_scratch_pointer) + i);
        width = rd8(letter_widths + W(high, letter));
        width = (u8)(width + rd8(field_scratch_1));
        wr8(WMDATA, width);
        i++;
    } while (i != 0x100);
}
#endif
