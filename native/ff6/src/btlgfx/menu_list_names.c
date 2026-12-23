/*
 * menu_list_names.c: names of eight to twelve letters in the battle's lists: dances, monsters, lores, espers. In a
 * row's text each is a code and then the number of what is to be named.
 */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_windows.h"

/* Goes on to the number behind the code. */
static u8 read_operand(RowPen *pen)
{
    pen->text++;
    return (u8)*pen->text;
}

/* The letters of a name, or as many blanks for none (NULL). */
static void write_name(RowPen *pen, const u8 *letters, u8 count)
{
    if (letters == NULL) {
        BattleGfxListBlanks(pen, count);
        return;
    }
    for (u8 i = 0; i < count; i++) {
        BattleGfxRowTextPutLetter(pen, letters[i]);
    }
}

/*
 * @routine C1:65FD BattleGfxListDanceName
 * WHAT IT DOES: Writes the name of a dance into a row, or blanks for none.
 */
void BattleGfxListDanceName(RowPen *pen)
{
    u8 dance = read_operand(pen);

    write_name(pen, dance == NOTHING ? NULL : dance_names[dance], DANCE_NAME_LETTERS);
}

/*
 * @routine C1:6625 BattleGfxListMonsterName
 * @routine_jp C1:6629 BattleGfxListMonsterNameJp
 * WHAT IT DOES: Writes the name of a monster into a row; in English with a blank behind it.
 * Every number is a monster's: a row with an empty place asks for blanks instead.
 */
void BattleGfxListMonsterName(RowPen *pen)
{
    u8 monster = read_operand(pen);

    write_name(pen, monster_names[monster], MONSTER_NAME_LETTERS);
    if (!JP) {
        BattleGfxListBlanks(pen, 1);
    }
}

/*
 * @routine C1:6652 BattleGfxListLoreName
 * @routine_jp C1:6651 BattleGfxListLoreNameJp
 * WHAT IT DOES: Writes the name of a lore into a row, or blanks for none.
 */
void BattleGfxListLoreName(RowPen *pen)
{
    u8 lore = read_operand(pen);

    write_name(pen, lore == NOTHING ? NULL : lore_names[lore], ATTACK_NAME_LETTERS);
}

/*
 * @routine C1:667A BattleGfxListEsperName
 * @routine_jp C1:6679 BattleGfxListEsperNameJp
 * WHAT IT DOES: Writes the name of an esper into a row, or blanks for none.
 */
void BattleGfxListEsperName(RowPen *pen)
{
    u8 esper = read_operand(pen);

    write_name(pen, esper == NOTHING ? NULL : esper_names[esper], ESPER_NAME_LETTERS);
}

/*
 * @routine C1:66A2 BattleGfxListBlanks
 * WHAT IT DOES: Writes blanks into a row.
 */
void BattleGfxListBlanks(RowPen *pen, u8 count)
{
    enum { BLANK = 0xFF };

    for (u8 i = 0; i < count; i++) {
        BattleGfxRowTextPutTile(pen, BLANK);
    }
}
