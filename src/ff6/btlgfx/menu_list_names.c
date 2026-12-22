/* Names of eight to twelve letters in the battle's lists: dances, monsters, lores, espers. */
#include "ff6.h"

/*
 * These are codes of the list text at $4F: the code, then the number of the
 * thing to name. Letters go through BattleGfxRowTextPutTile, which writes a tile as a word,
 * its attributes being the high byte of A.
 */

/* Steps onto the operand of the code at work and reads it. */
static u8 read_operand(void)
{
    u8 number;

    BattleGfxRowTextStep();
    number = rd8(AT(0x7E, rd16(row_text_pointer)));
    wr8(battle_nmi_scratch_1, number);
    return number;
}

/* Where entry $2C of a table begins; the letters are left to count in $40. */
static u16 find_entry(u8 letters)
{
    wr8(battle_nmi_scratch_2, letters);
    wr8(battle_nmi_scratch_11, letters);
    (void)BattleGfxMultiplyBytesByShifts(false);
    return rd16(battle_nmi_scratch_3);
}

#if !JP
static struct r_a16_y16 write_letters(u16 a, u16 y, u32 from)
{
    struct r_a16_y16 pen = { a, y };

    do {
        pen = BattleGfxRowTextPutTile(W(HI(pen.a), rd8(from)), pen.y);
        from++;
    } while (dec8(battle_nmi_scratch_11) != 0);
    return pen;
}
#endif

#if JP
/* The same for letters that may carry a voicing mark. */
static struct r_a16_y16 write_marked_letters(u16 a, u16 y, u32 from)
{
    struct r_a16_y16 pen = { a, y };

    do {
        pen = BattleGfxRowTextPutKana(W(HI(pen.a), rd8(from)), pen.y);
        from++;
    } while (dec8(battle_nmi_scratch_11) != 0);
    return pen;
}
#endif

#if !JP
/*
 * @routine C1:65FD BattleGfxListDanceName
 * WHAT IT DOES: Writes the name of a dance into a list line, or twelve blanks for none.
 * HOW: The number comes from the list text; names are twelve letters each at E6:FF9D.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListDanceName(u16 a, u16 y)
{
    enum { LETTERS = 12 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
    return write_letters(a, y, dance_names + find_entry(LETTERS));
}

/*
 * @routine C1:6625 BattleGfxListMonsterName
 * WHAT IT DOES: Writes the name of a monster and a blank into a list line, or eleven blanks for none.
 * HOW: The number comes from the list text; names are ten letters each at CF:C050.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListMonsterName(u16 a, u16 y)
{
    enum { LETTERS = 10 };
    struct r_a16_y16 pen;

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS + 1), y);
    }
    pen = write_letters(a, y, monster_names + find_entry(LETTERS));
    return BattleGfxRowTextPutTile(W(HI(pen.a), 0xFF), pen.y);
}

/*
 * @routine C1:6652 BattleGfxListLoreName
 * WHAT IT DOES: Writes the name of a lore into a list line, or ten blanks for none.
 * HOW: The number comes from the list text; names are ten letters each at E6:F9FD.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListLoreName(u16 a, u16 y)
{
    enum { LETTERS = 10 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
    return write_letters(a, y, lore_names + find_entry(LETTERS));
}
#endif

/*
 * @routine C1:667A BattleGfxListEsperName
 * WHAT IT DOES: Writes a name of eight letters into a list line, or eight blanks for
 * none: an esper in the US version, a dance in the Japanese one, where this place in the
 * code belongs to the text code of the dances.
 * HOW: The number comes from the list text; the names are at E6:F6E1 (US) or ED:7C51 (JP).
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListEsperName(u16 a, u16 y)
{
    enum { LETTERS = 8 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
#if JP
    return write_marked_letters(a, y, item_text_offsets + 433 + find_entry(LETTERS));
#else
    return write_letters(a, y, esper_names + find_entry(LETTERS));
#endif
}

#if JP
/*
 * @routine_jp C1:6629 BattleGfxListMonsterNameJp
 * WHAT IT DOES: Writes the name of a monster into a list line, or eight blanks for none.
 * HOW: The number comes from the list text; names are eight letters each at CF:C800.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListMonsterNameJp(u16 a, u16 y)
{
    enum { LETTERS = 8 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
    return write_marked_letters(a, y, monster_names + find_entry(LETTERS));
}

/*
 * @routine_jp C1:6651 BattleGfxListLoreNameJp
 * WHAT IT DOES: Writes the name of a lore into a list line, or eight blanks for none.
 * HOW: The number comes from the list text; names are eight letters each at ED:77B6.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListLoreNameJp(u16 a, u16 y)
{
    enum { LETTERS = 8 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
    return write_marked_letters(a, y, lore_names_jp + find_entry(LETTERS));
}

/*
 * @routine_jp C1:6679 BattleGfxListEsperNameJp
 * WHAT IT DOES: Writes the name of an esper into a list line, or eight blanks for none.
 * HOW: The number comes from the list text; names are eight letters each at ED:750E.
 * WAITS: no.
 * Entry: a, high byte the tiles' attributes; y, place in the line. Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListEsperNameJp(u16 a, u16 y)
{
    enum { LETTERS = 8 };

    if (read_operand() == 0xFF) {
        return BattleGfxListBlanks(W(HI(a), LETTERS), y);
    }
    return write_marked_letters(a, y, esper_names + find_entry(LETTERS));
}
#endif

/*
 * @routine C1:66A2 BattleGfxListBlanks
 * WHAT IT DOES: Writes blanks into a list line.
 * HOW: Tile $FF as many times as asked, counted down in $40 (0 would be 256).
 * WAITS: no.
 * Entry: a, low byte how many, high byte the tiles' attributes; y, place in the line.
 * Exit: both moved on.
 */
struct r_a16_y16 BattleGfxListBlanks(u16 a, u16 y)
{
    struct r_a16_y16 pen = { a, y };

    wr8(battle_nmi_scratch_11, LO(a));
    do {
        pen = BattleGfxRowTextPutTile(W(HI(pen.a), 0xFF), pen.y);
    } while (dec8(battle_nmi_scratch_11) != 0);
    return pen;
}
