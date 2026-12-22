/* Lists of texts written one after the other. */
#include "ff6.h"

enum { TEXT_BANK = 0xC3 };

/* Points $F1 at a list of text addresses and keeps its size at $EF. */
static void begin_list(u16 list, u16 size)
{
    wr16(menu_scratch_word_1, list);
    wr16(menu_scratch_address_3, size);
    wr8(menu_scratch_word_2, TEXT_BANK);
}

/* Points $E7 at the text whose address is in the list at the given offset. */
static void take_from_list(u16 at)
{
    wr16(menu_scratch_address_1, rd16(rd24(menu_scratch_word_1) + at));
    wr8(menu_scratch_bank_1, TEXT_BANK);
}

/*
 * @routine C3:69BA MenuTextList
 * WHAT IT DOES: Writes a list of texts of this bank into the tile maps.
 * HOW: Each word of the list is a text's address; each text begins with its place.
 * WAITS: no.
 * Entry: X is the list's address in bank $C3, Y its size in bytes; the attribute at $29. Exit: carry set.
 */
bool MenuTextList(u16 x, u16 y)
{
    u16 at;

    begin_list(x, y);
    at = rd16(zero_word);
    do {
        take_from_list(at);
        (void)MenuText();
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_address_3));
    return true;
}

#if JP
/*
 * @routine_jp C3:714E MenuTextListTall
 * WHAT IT DOES: The same for texts whose letters have voicing marks above them.
 * HOW: Calls the writer that uses two tiles to a letter. The carry it takes is of no account, as every
 * text has letters.
 * WAITS: no.
 * Entry: X is the list's address in bank $C3, Y its size in bytes; the attribute at $29. Exit: carry set.
 */
bool MenuTextListTall(u16 x, u16 y)
{
    u16 at;

    begin_list(x, y);
    at = rd16(zero_word);
    do {
        take_from_list(at);
        (void)MenuTextTall(false);
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_address_3));
    return true;
}
#endif
