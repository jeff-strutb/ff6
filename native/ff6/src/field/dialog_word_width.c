/* dialog_word_width.c: how wide the next word of a message will be, so that no word is broken over two lines. */
#include "data/btlgfx_targets_tables.h"
#include "data/field_events_tables.h"
#include "field/field_events.h"

#if !JP
/* The bytes of a text that count here. */
enum {
    CODE_NAMES = 0x02, CODE_NAMES_END = 0x10, CODE_ITEM = 0x1A, FIRST_LETTER = 0x20, SPACE = 0x7F, FIRST_PAIR = 0x80
};

/* A stored name of at most `longest` letters. */
static u32 name_width(const u8 *name, unsigned longest)
{
    enum { LETTERS_OF_NAMES = 0x60 };   /* names have their letters so far above those of texts */
    u32 width = 0;

    for (unsigned n = 0; n < longest && name[n] != NOTHING; n++) {
        width += letter_widths[(u8)(name[n] - LETTERS_OF_NAMES)];
    }
    return width;
}

/* What a code adds, which ends the word: a character's or an item's name counts with its letters. */
static u32 code_width(u8 code)
{
    enum { ITEM_LETTERS = 12 };

    if (code == CODE_ITEM) {
        return name_width(item_names[dialog_item] + 1, ITEM_LETTERS);
    }
    if (code >= CODE_NAMES && code < CODE_NAMES_END) {
        return name_width(game.characters[code - CODE_NAMES].name, NAME_LETTERS);
    }
    return 0;
}

/*
 * @routine C0:8067 DialogMeasureWord
 * WHAT IT DOES: Adds up how many dots the text needs up to the next space.
 * HOW: While something is spelt out, the script stands at what it comes from: of a pair only the second letter is still
 * to be drawn, and a name does not count any more.
 */
u32 DialogMeasureWord(bool expanding)
{
    u32 width = 0;

    for (const u8 *next = dialog_script;; next++) {
        if (*next >= FIRST_PAIR) {
            const LetterPair *pair = &letter_pairs[*next - FIRST_PAIR];

            if (!expanding) {
                if (pair->first == SPACE) {
                    return width;
                }
                width += letter_widths[pair->first];
            }
            expanding = false;
            if (pair->second == SPACE) {
                return width;
            }
            width += letter_widths[pair->second];
        } else if (*next < FIRST_LETTER) {
            return expanding ? width : width + code_width(*next);
        } else if (*next == SPACE) {
            return width;
        } else {
            width += letter_widths[*next];
        }
    }
}
#endif
