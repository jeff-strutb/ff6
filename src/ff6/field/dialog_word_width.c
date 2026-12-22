/* How wide the next word of a message will be, so that no word is broken over two lines. */
#include "ff6.h"

#if !JP
enum {
    SPACE = 0x7F,
    NEW_CHARACTER = 0x80, /* $CF: no letters of a pair or a name are left over */
    CODE_CHARACTER = 0x02, /* codes 2 to 15: a character's name */
    CODE_CHARACTER_END = 0x10,
    CODE_ITEM = 0x1A,
    FIRST_LETTER = 0x20,
    NAME_END = 0xFF,
    NAME_TO_TEXT = 0x60 /* names have their letters $60 higher than messages */
};

static void add_width(u16 letter)
{
    u8 width = rd8(letter_widths + letter);

    wr8(dialog_word_width, (u8)(width + rd8(dialog_word_width)));
}

/* Adds a stored name of up to the number of letters at $1A. */
static void add_name(u32 name, u16 high)
{
    do {
        u8 letter = rd8(name);

        if (letter == NAME_END) {
            return;
        }
        add_width(high | (u8)(letter - NAME_TO_TEXT));
        name++;
    } while (dec8(field_scratch_1) != 0);
}

/* The two codes that stand for a name; any other ends the word. */
static void add_named(u8 code, u16 high)
{
    if (code == CODE_ITEM) {
        wr8(WRMPYA, rd8(dialog_item));
        wr8(WRMPYB, 13);
        if (rd8(dialog_expand_at) & 0x80) {
            wr8(field_scratch_1, 12);
            add_name(item_names + 1 + rd16(RDMPYL), high);
        }
    } else if (code >= CODE_CHARACTER && code < CODE_CHARACTER_END) {
        wr8(WRMPYA, (u8)(code - CODE_CHARACTER));
        wr8(WRMPYB, 0x25);
        if (rd8(dialog_expand_at) & 0x80) {
            wr8(field_scratch_1, 6);
            add_name(character_name + rd16(RDMPYL), high);
        }
    }
}

/* Goes through the text from $C9 on to the word's end. */
static void add_word(u16 high)
{
    for (;;) {
        u16 zero = rd16(zero_word);
        u8 code = rd8(rd24(dialog_script) + zero);

        if (code & 0x80) {
            u16 pair = high | (u8)(code << 1);
            u8 letter;

            if (rd8(dialog_expand_at) == NEW_CHARACTER) {
                letter = rd8(letter_pairs + pair);
                if (letter == SPACE) {
                    return;
                }
                add_width(high | letter);
            } else {
                wr8(dialog_expand_at, NEW_CHARACTER);
            }
            letter = rd8(letter_pairs + 1 + pair);
            if (letter == SPACE) {
                return;
            }
            add_width(high | letter);
        } else {
            zero = rd16(zero_word);
            code = rd8(rd24(dialog_script) + zero);
            if (code < FIRST_LETTER) {
                add_named(code, high);
                return;
            }
            if (code == SPACE) {
                return;
            }
            add_width(high | code);
        }
        if (inc8(dialog_script) == 0 && inc8(dialog_script + 1) == 0) {
            inc8(dialog_script + 2);
        }
    }
}

/*
 * @routine C0:8067 DialogMeasureWord
 * WHAT IT DOES: Adds up, at $C0, how many dots the text needs up to the next space.
 * HOW: Goes on through the text from its place at $C9 with the table of letter widths at
 * C4:8FC0. Codes from $80 on are pairs of letters from C0:DFA0; if the first of a pair is
 * drawn already ($CF is not $80) only the second counts. A character's or item's name
 * counts with its letters and ends the word, as does any other code. The place in the text
 * and $CF are put back. Only the US version has this.
 * WAITS: no.
 * Entry: A, whose high byte is part of every table's index (0 in the game). Exit: nothing.
 */
void DialogMeasureWord(u16 a)
{
    u8 left_over = rd8(dialog_expand_at);
    u8 bank = rd8(dialog_script + 2);
    u16 place = rd16(dialog_script);

    wr8(dialog_word_width, 0);
    add_word(a & 0xFF00);
    wr16(dialog_script, place);
    wr8(dialog_script + 2, bank);
    wr8(dialog_expand_at, left_over);
}
#endif
