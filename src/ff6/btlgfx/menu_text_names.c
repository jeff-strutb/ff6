/* Codes of the window text that write a name: monsters, commands, items, spells, espers. */
#include "ff6.h"

/*
 * The operand is the number of the thing, $FF for none, which gives blanks.
 * Names of one kind are all of one length, so a name's place is number times
 * length. The two versions have different codes, tables and lengths; some
 * routines write another kind of name in one than in the other.
 */

enum { NONE = 0xFF };

/* A letter in the way of the version: the Japanese one splits off voicing marks. */
static u16 put_letter(u8 letter, u16 y)
{
#if JP
    return BattleGfxPutKana(letter, y);
#else
    return BattleGfxPutLetter(letter, y);
#endif
}

/* Steps onto the operand and reads it. */
static u8 read_operand(void)
{
    BattleGfxNextTextByte();
    return rd8(AT(0x7E, rd16(battle_text_pointer)));
}

/* Where a name begins in its table; its letters are left to count in $10. */
static u16 name_offset(u8 number, u8 letters)
{
    wr8(display_scratch_1, letters);
    (void)BattleGfxStartMultiply(W(number, letters));
    return rd16(RDMPYL);
}

static u16 put_letters(u32 from, u16 y)
{
    do {
        y = put_letter(rd8(from), y);
        from++;
    } while (dec8(display_scratch_1) != 0);
    return y;
}

/* A and Y after letters: the attribute byte is what was read last. */
static struct r_a16_y16 after_letters(u8 high, u16 y)
{
    return (struct r_a16_y16){ W(high, rd8(window_text_attributes)), y };
}

static struct r_a16_y16 put_blanks(u16 a, u8 count, u16 y)
{
    y = BattleGfxTextNoName(count, y);
    return after_letters(HI(a), y);
}

#if !JP
/* A whole name, for the codes that only the US version has. */
static struct r_a16_y16 put_name(u32 names, u8 number, u8 letters, u16 y)
{
    u32 from = names + name_offset(number, letters);

    do {
        y = BattleGfxPutLetter(rd8(from), y);
        from++;
    } while (dec8(display_scratch_1) != 0);
    return after_letters(0, y);
}
#endif

/*
 * @routine C1:6990 BattleGfxTextMonsterName
 * WHAT IT DOES: Text code 11: the name of a kind of monster in the enemy window.
 * HOW: The operand picks one of the words at $200D, the monster's number or $FFFF. Names
 * are ten letters with a blank behind them (US) or eight letters (JP).
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextMonsterName(u16 a, u16 y)
{
    enum { LETTERS = VER(10, 8) };
    u16 line, monster, at;

    BattleGfxNextTextByte();
    wr8(display_scratch_1, LETTERS);
    line = W(HI(a), rd8(AT(0x7E, rd16(battle_text_pointer))) << 1);
    monster = rd16(enemy_window_monsters + line);

    if (monster == 0xFFFF) {
#if !JP
        inc8(display_scratch_1);
#endif
        do {
            y = put_letter(0xFF, y);
        } while (dec8(display_scratch_1) != 0);
        return after_letters(0, y);
    }

#if JP
    at = (u16)(monster << 3);
#else
    wr16(display_scratch_11, monster);
    wr16(display_scratch_10, LETTERS);
    BattleGfxMultiplyWordByByteLow();
    at = rd16(display_scratch_12);
#endif
    y = put_letters(monster_names + at, y);
#if !JP
    y = BattleGfxPutLetter(0xFF, y);
#endif
    return after_letters(0, y);
}

#if JP
/*
 * @routine_jp C1:69E2 BattleGfxTextMonsterCountJp
 * WHAT IT DOES: Text code 12: how many there are of a kind of monster, if two or more.
 * HOW: The operand picks one of the words at $2015. One, none, a number with its top bit
 * set, and everything in battle $01C8 show a blank.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextMonsterCountJp(u16 a, u16 y)
{
    enum { DIGIT_0 = 0x53, NO_DIGIT = 0xFF - DIGIT_0, BATTLE_WITHOUT_COUNTS = 0x01C8 };
    u16 line;
    u8 count;

    BattleGfxNextTextByte();
    if (rd16(battle_formation) == BATTLE_WITHOUT_COUNTS) {
        count = NO_DIGIT;
    } else {
        line = W(HI(a), rd8(AT(0x7E, rd16(battle_text_pointer))) << 1);
        count = rd8(enemy_window_counts + line);
        if (count < 2 || count >= 0x80) {
            count = NO_DIGIT;
        }
    }
    return BattleGfxPutKana((u8)(count + DIGIT_0), y);
}
#endif

/*
 * @routine C1:69D7 BattleGfxTextCommandNameJp
 * WHAT IT DOES: In the Japanese version, the name of a battle command, six letters. In
 * the US version nothing is left of it but the step over the operand.
 * HOW: Names are at EC:E300.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextCommandNameJp(u16 a, u16 y)
{
#if JP
    enum { LETTERS = 6 };
    u8 number = read_operand();
    u32 from;

    if (number == NONE) {
        return put_blanks(a, LETTERS, y);
    }
    from = command_names + name_offset(number, LETTERS);
    do {
        y = BattleGfxPutKana(rd8(from), y);
        from++;
    } while (dec8(display_scratch_1) != 0);
    return after_letters(0, y);
#else
    BattleGfxNextTextByte();
    return (struct r_a16_y16){ a, y };
#endif
}

/*
 * @routine C1:69DB BattleGfxTextCommandName
 * WHAT IT DOES: A name of seven letters: a battle command in the US version, a state such
 * as petrified in the Japanese one.
 * HOW: Names are at D8:CEA0 (US) or C2:ADE1 (JP).
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextCommandName(u16 a, u16 y)
{
    enum { LETTERS = 7 };
    u8 number = read_operand();

    if (number == NONE) {
        return put_blanks(a, LETTERS, y);
    }
#if JP
    y = put_letters(battle_command_names_jp + name_offset(number, LETTERS), y);
#else
    y = put_letters(command_names + name_offset(number, LETTERS), y);
#endif
    return after_letters(0, y);
}

/*
 * @routine C1:6A08 BattleGfxTextStateName
 * WHAT IT DOES: The name of a state such as petrified, ten letters, in the US version; the
 * name of an item, nine letters, in the Japanese one.
 * HOW: Names are at C2:ADE1 (US) or E6:F700 (JP).
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextStateName(u16 a, u16 y)
{
    enum { LETTERS = VER(10, 9) };
    u8 number = read_operand();

    if (number == NONE) {
        return put_blanks(a, LETTERS, y);
    }
    y = put_letters(state_names + name_offset(number, LETTERS), y);
    return after_letters(0, y);
}

/*
 * @routine C1:6A35 BattleGfxTextItemKind
 * WHAT IT DOES: In the US version, what kind of thing an item is (dirk, sword, lance), seven
 * letters. In the Japanese one, the name of a spell, five letters, or of an esper, eight.
 * HOW: US: an item's name begins with its symbol, tile $D8 on, and the symbol picks the
 * kind's name at D2:6F00; blanks for an item with no symbol. JP: numbers from $36 on are
 * espers, at ED:750E, the others spells, at ED:7400.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextItemKind(u16 a, u16 y)
{
#if JP
    enum { FIRST_ESPER = 0x36, SPELL_LETTERS = 5, ESPER_LETTERS = 8 };
    u8 number = read_operand();

    if (number == NONE) {
        return put_blanks(a, SPELL_LETTERS, y);
    }
    if (number >= FIRST_ESPER) {
        y = put_letters(spell_names + 270 + name_offset((u8)(number - FIRST_ESPER), ESPER_LETTERS), y);
    } else {
        y = put_letters(spell_names + name_offset(number, SPELL_LETTERS), y);
    }
    return after_letters(0, y);
#else
    enum { ITEM_LETTERS = 13, KIND_LETTERS = 7, FIRST_SYMBOL = 0xD8, NO_SYMBOL = 0xFF };
    u8 number = read_operand();
    u8 symbol;

    if (number == NONE) {
        return put_blanks(a, KIND_LETTERS, y);
    }
    symbol = rd8(item_names + name_offset(number, ITEM_LETTERS));
    if (symbol == NO_SYMBOL) {
        return put_blanks(0, KIND_LETTERS, y);
    }
    y = put_letters(item_kind_names + name_offset((u8)(symbol - FIRST_SYMBOL), KIND_LETTERS), y);
    return after_letters(0, y);
#endif
}

#if !JP
/*
 * @routine C1:6A7F BattleGfxTextItemName
 * WHAT IT DOES: The name of an item, its symbol and twelve letters.
 * HOW: Names are at D2:B300.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextItemName(u16 a, u16 y)
{
    enum { LETTERS = 13 };
    u8 number = read_operand();

    if (number == NONE) {
        return put_blanks(a, LETTERS, y);
    }
    return put_name(item_names, number, LETTERS, y);
}

/*
 * @routine C1:6AAC BattleGfxTextAttackNameWide
 * WHAT IT DOES: The name of a spell, an esper or another attack, spells filled up with
 * three blanks to the ten letters of the other attacks.
 * HOW: Writes the name, then looks at the operand again. An esper's eight letters are not
 * filled up.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextAttackNameWide(u16 a, u16 y)
{
    enum { FIRST_ESPER = 0x36, FILL = 3 };
    struct r_a16_y16 pen = BattleGfxTextAttackName(a, y);
    u8 number = rd8(AT(0x7E, rd16(battle_text_pointer)));

    if (number == NONE || number < FIRST_ESPER) {
        return put_blanks(pen.a, FILL, pen.y);
    }
    return (struct r_a16_y16){ W(HI(pen.a), number), pen.y };
}

/*
 * @routine C1:6ABF BattleGfxTextAttackName
 * WHAT IT DOES: The name of a spell (seven letters), an esper (eight) or another attack
 * (ten).
 * HOW: Numbers below $36 are spells, at E6:F567, those below $51 espers, the others attacks
 * at E6:F7B9. The espers are looked for at E6:F675, which is right for spells of five
 * letters as in the Japanese version; the names really begin at E6:F6E1, so here an esper's
 * number would show pieces of spell names.
 * WAITS: no.
 * Entry: a, high byte passes through; y, place in the rows. Exit: a as left; y moved on.
 */
struct r_a16_y16 BattleGfxTextAttackName(u16 a, u16 y)
{
    enum { FIRST_ESPER = 0x36, FIRST_ATTACK = 0x51 };
    enum { SPELL_LETTERS = 7, ESPER_LETTERS = 8, ATTACK_LETTERS = 10 };
    u8 number = read_operand();

    if (number == NONE) {
        return put_blanks(a, SPELL_LETTERS, y);
    }
    if (number < FIRST_ESPER) {
        return put_name(spell_names, number, SPELL_LETTERS, y);
    }
    if (number < FIRST_ATTACK) {
        return put_name(spell_names + 270, (u8)(number - FIRST_ESPER), ESPER_LETTERS, y);
    }
    return put_name(attack_names, (u8)(number - FIRST_ATTACK), ATTACK_LETTERS, y);
}
#endif

/*
 * @routine C1:6B38 BattleGfxTextNoName
 * WHAT IT DOES: Writes blanks where a name would be.
 * HOW: Counted down in $1A; 0 would be 256.
 * WAITS: no.
 * Entry: a, how many; y, place in the rows. Exit: y moved on.
 */
u16 BattleGfxTextNoName(u8 a, u16 y)
{
    wr8(display_scratch_6, a);
    do {
        y = BattleGfxPutLetter(0xFF, y);
    } while (dec8(display_scratch_6) != 0);
    return y;
}
