/* menu_text_names.c: names in the text of the battle's windows: monsters, commands, attacks. */
#include "btlgfx/btlgfx_targets.h"
#include "data/btlgfx_menus_tables.h"

/*
 * @routine C1:6990 BattleGfxTextMonsterName
 * WHAT IT DOES: Writes the name of the kind of monster on a line of the enemies' window; blanks for an empty line.
 */
void BattleGfxTextMonsterName(TextPen *pen, u8 line)
{
    u16 monster = enemy_lines[line].monster;

    if (monster == NO_MONSTER) {
        BattleGfxTextBlanks(pen, sizeof monster_names[0]);
    } else {
        BattleGfxTextLetters(pen, monster_names[monster], sizeof monster_names[0]);
    }
}

#if JP
/*
 * @routine_jp C1:69E2 BattleGfxTextMonsterCountJp
 * WHAT IT DOES: Writes how many there are of a kind of monster, if two or more. One formation never shows it.
 */
void BattleGfxTextMonsterCountJp(TextPen *pen, u8 line)
{
    enum { DIGIT_ZERO = 0x53, NOT_COUNTED = 0x80, FORMATION_WITHOUT_COUNTS = 0x1C8 };
    u16 count = enemy_lines[line].count;

    if (battle_request.formation == FORMATION_WITHOUT_COUNTS || count < 2 || count >= NOT_COUNTED) {
        BattleGfxTextBlanks(pen, 1);
    } else {
        BattleGfxPutTile(pen, (u8)(DIGIT_ZERO + count));
    }
}
#endif

/*
 * @routine C1:69DB BattleGfxTextCommandName
 * @routine C1:69D7 BattleGfxTextCommandNameJp
 * WHAT IT DOES: Writes the name of a battle command; blanks for an empty place.
 */
void BattleGfxTextCommandName(TextPen *pen, u8 command)
{
    if (command == NO_COMMAND) {
        BattleGfxTextBlanks(pen, sizeof command_names[0]);
    } else {
        BattleGfxTextLetters(pen, command_names[command], sizeof command_names[0]);
    }
}

/*
 * @routine C1:6ABF BattleGfxTextAttackName
 * @routine C1:6AAC BattleGfxTextAttackNameWide
 * @routine C1:6A35 BattleGfxTextItemKind
 * WHAT IT DOES: Writes the name of a spell, an esper or another attack; blanks for none. In the US version a spell's is
 * filled up to the length of the other attacks.
 */
void BattleGfxTextAttackName(TextPen *pen, u8 attack)
{
    enum { FILL = VER(3, 0) };

    if (attack == NOTHING) {
        BattleGfxTextBlanks(pen, sizeof spell_names[0] + FILL);
    } else if (attack < FIRST_ESPER_ATTACK) {
        BattleGfxTextLetters(pen, spell_names[attack], sizeof spell_names[0]);
        BattleGfxTextBlanks(pen, FILL);
    } else if (attack < FIRST_OTHER_ATTACK) {
        BattleGfxTextLetters(pen, esper_names[attack - FIRST_ESPER_ATTACK], sizeof esper_names[0]);
    } else {
        BattleGfxTextLetters(pen, attack_names[attack - FIRST_OTHER_ATTACK], sizeof attack_names[0]);
    }
}
