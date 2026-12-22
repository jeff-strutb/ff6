/* menu_text.c: the text of the battle's windows: letters, their marks, blanks. */
#include "btlgfx/btlgfx_targets.h"

static Cell text_cell(u8 letter, u8 palette)
{
    return (Cell){ .tile = (u16)(LETTERS_FONT + letter), .palette = palette, .priority = 1 };
}

/*
 * @routine C1:66F4 BattleGfxPutLetterTop
 * WHAT IT DOES: Writes a tile and the one that stands over it, and moves the pen on.
 */
static void BattleGfxPutLetterTop(TextPen *pen, u8 tile, u8 over)
{
    pen->at[0] = text_cell(over, pen->palette);
    pen->at[pen->row_cells] = text_cell(tile, pen->palette);
    pen->at++;
}

/*
 * @routine C1:66F0 BattleGfxPutLetter
 * @routine C1:6791 BattleGfxTextTile
 * WHAT IT DOES: Writes a tile as it is, with nothing over it.
 */
void BattleGfxPutTile(TextPen *pen, u8 tile)
{
    BattleGfxPutLetterTop(pen, tile, NOTHING);
}

/*
 * @routine_jp C1:66EF BattleGfxPutKana
 * @routine_jp C1:6702 BattleGfxPutVoicedKana
 * WHAT IT DOES: Writes a letter. In the Japanese version the first ones are a plain letter with a voicing mark, which
 * goes over it.
 */
void BattleGfxPutLetter(TextPen *pen, u8 letter)
{
#if JP
    enum { FIRST_WITH_SECOND_MARK = 0x49, FIRST_PLAIN = 0x53 };         /* those before have the first mark */
    enum { TO_PLAIN_FIRST = 0x40, TO_PLAIN_SECOND = 0x17 };
    enum { FIRST_MARK = 0x51, SECOND_MARK = 0x52 };

    if (letter < FIRST_WITH_SECOND_MARK) {
        BattleGfxPutLetterTop(pen, (u8)(letter + TO_PLAIN_FIRST), FIRST_MARK);
        return;
    }
    if (letter < FIRST_PLAIN) {
        BattleGfxPutLetterTop(pen, (u8)(letter + TO_PLAIN_SECOND), SECOND_MARK);
        return;
    }
#endif
    BattleGfxPutTile(pen, letter);
}

/*
 * @routine C1:67A1 BattleGfxTextBlanks
 * @routine C1:6822 BattleGfxTextPartyBlanks
 * @routine C1:6B38 BattleGfxTextNoName
 * WHAT IT DOES: Writes some blanks.
 */
void BattleGfxTextBlanks(TextPen *pen, u8 count)
{
    for (u8 n = 0; n < count; n++) {
        BattleGfxPutTile(pen, NOTHING);
    }
}

/* All letters of a name, the empty ones behind it too. */
void BattleGfxTextLetters(TextPen *pen, const u8 *letters, u8 count)
{
    for (u8 n = 0; n < count; n++) {
        BattleGfxPutLetter(pen, letters[n]);
    }
}
