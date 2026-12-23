/* What an esper's page says about each spell, and the help text for each line. */
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_items.h"

/*
 * @routine C3:5AED MenuEsperSpellText
 * WHAT IT DOES: Writes a spell that is taught and how fast, "spell x rate", or blanks if there is no spell.
 */
void MenuEsperSpellText(MenuPlace place, u8 rate, u8 spell)
{
    const int NAME = VER(7, 5);
    const int GAP = VER(2, 3);
    const int WHOLE = VER(15, 13);
    enum { LETTER_TIMES = 0xD7 };
    const int LETTER_COLON = VER(0xC1, 0xCF);
    BuiltText text = { .length = 0 };

    if (spell == NOTHING) {
        MenuBuildBlanks(&text, WHOLE);
    } else {
        MenuBuildName(&text, spell_names[spell], NAME);
        MenuBuildLetter(&text, LETTER_COLON);
        MenuBuildBlanks(&text, GAP);
        MenuBuildLetter(&text, LETTER_TIMES);
        MenuBuildNumber(&text, rate, 2);
    }
    MenuBuiltText(place, text.letters, LETTERS_WHITE);
}

/*
 * @routine C3:5B93 MenuEsperHelpText
 * @routine C3:5BDB MenuEsperHelpSource
 * @routine C3:5BE3 MenuHelpTextsSpells
 * @routine C3:5BF6 MenuHelpTextsEsperBonuses
 * @routine C3:5C09 MenuHelpTextsEspers
 * WHAT IT DOES: Explains the line of an esper's page that the hand is on: the esper itself, one of its spells, or its
 * bonus at a new level.
 */
void MenuEsperHelpText(u8 esper)
{
    const EsperRecord *record = &esper_records[esper];
    u8 line = menu_hand.number;

    if (line == 0) {
        MenuExplain(&esper_texts, esper);
    } else if (line <= ESPER_LESSONS) {
        MenuExplain(&spell_texts, record->lessons[line - 1].spell);
    } else {
        MenuExplain(&esper_bonus_texts, record->bonus);
    }
}
