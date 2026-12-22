/* The page about one esper: the spells it teaches, how fast, and the help text for each line. */
#include "ff6.h"

enum { NOTHING = 0xFF, SPELLS_TAUGHT = 5 };

/* Points $E7 at a list of text offsets and $EB at the texts. */
static void set_help_texts(u32 offsets, u32 texts)
{
    wr16(menu_scratch_address_1, PTR(offsets));
    wr16(menu_scratch_address_2, PTR(texts));
    wr8(menu_scratch_bank_1, BANK(offsets));
    wr8(menu_scratch_bank_2, BANK(texts));
}

/*
 * @routine C3:5AE1 MenuEsperSpellLine
 * WHAT IT DOES: Writes a spell an esper teaches, with its learning speed, at a place on the page.
 * HOW: The place goes in front of the text at $7E:9E89; MenuEsperSpellText does the rest.
 * WAITS: for the part of a line outside the picture, before the multiplication in the name's search.
 * Entry: X is the column, Y the row; the speed at $E0, the spell at $E1. Exit: nothing.
 */
void MenuEsperSpellLine(u16 x, u16 y)
{
    wr16(menu_built_text, MenuEsperMapPlace(x, y));
    MenuEsperSpellText();
}

/*
 * @routine C3:5AED MenuEsperSpellText
 * WHAT IT DOES: Puts together and writes "spell x speed", or blanks if there is no spell.
 * HOW: The name goes to $7E:9E8B; behind it come a mark, blanks, the times sign and the last two
 * digits of the speed. Names are 7 letters in the US version and 5 in the Japanese one, so the
 * whole is 15 or 13 tiles.
 * WAITS: for the part of a line outside the picture, before the multiplication in the name's search.
 * Entry: the text's place at $7E:9E89, the speed at $E0, the spell at $E1, the attribute at $29.
 * Exit: nothing.
 */
void MenuEsperSpellText(void)
{
    enum { LETTERS = 0x9E8B, BEHIND_NAME = VER(0x9E92, 0x9E90), WHOLE = VER(15, 13) };
    enum { DOTS = VER(0xC1, 0xCF), TIMES = 0xD7, BLANK = 0xFF, GAP = VER(2, 3) };
    u8 spell;
    bool c;
    int i;

    MenuSpellNames();
    spell = rd8(menu_scratch_byte_2);
    if (spell == NOTHING) {
        wr16(WMADDL, LETTERS);
        for (i = 0; i < WHOLE; i++) {
            wr8(WMDATA, BLANK);
        }
        wr8(WMDATA, 0);
        (void)MenuBuiltText(true);
        return;
    }
    MenuBuildName(spell);
    wr16(WMADDL, BEHIND_NAME);
    wr8(WMDATA, DOTS);
    for (i = 0; i < GAP; i++) {
        wr8(WMDATA, BLANK);
    }
    wr8(WMDATA, TIMES);
    c = MenuNumberByte(rd8(menu_scratch_byte_1));
    wr8(WMDATA, rd8(menu_digits + 1));
    wr8(WMDATA, rd8(menu_digits + 2));
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}

/*
 * @routine C3:5B3D MenuEsperMapPlace
 * WHAT IT DOES: Turns a column and a row into an address in the second screen of layer 1's map.
 * HOW: $4049 plus 64 for each row and 2 for each column. The rows' part stays at $E7.
 * WAITS: no.
 * Entry: X is the column, Y the row. Exit: X is the address.
 */
u16 MenuEsperMapPlace(u16 x, u16 y)
{
    bool c = false;
    u16 place;

    wr16(menu_scratch_address_1, (u16)(y << 6));
    place = add16((u16)(x << 1), rd16(menu_scratch_address_1), &c);
    return add16(place, 0x4049, &c);
}

/*
 * @routine C3:5B54 MenuEsperLinesTake
 * WHAT IT DOES: Lists what each line of the esper's page is about, for the help text.
 * HOW: At $7E:AB8D go the esper itself, its five spells and its bonus at a new level. The esper's
 * record of 11 bytes holds five pairs of speed and spell, then the bonus.
 * WAITS: no.
 * Entry: the esper at $99, its line in the list at $4B. Exit: nothing.
 */
void MenuEsperLinesTake(void)
{
    enum { RECORD = 11 };
    u16 at, line;

    wr8(arrange_counts, rd8(menu_screen_value_1));
    line = rd8(menu_hand_number);
    wr8(WRMPYA, rd8(menu_list_entries + line));
    wr8(WRMPYB, RECORD);
    at = rd16(RDMPYL);
    for (line = 1; line <= SPELLS_TAUGHT; line++) {
        at++;
        wr8(arrange_counts + line, rd8(esper_data + at));
        at++;
    }
    wr8(arrange_counts + 6, rd8(esper_data + at));
}

/*
 * @routine C3:5B93 MenuEsperHelpText
 * WHAT IT DOES: Puts the help text for the line under the hand into the buffer at $7E:9EC9, from
 * where it is drawn letter by letter.
 * HOW: The line's number at $7E:AB8D picks a text through a list of offsets; which list depends on
 * the line. The text ends with a 0, except that a 0 behind one of the codes $1C to $1F is that
 * code's operand: it is copied and the text goes on. For $FF the text is empty.
 * WAITS: no.
 * Entry: the hand's line at $4B. Exit: carry as the last compare leaves it: set if there is no text or
 * if the last letter lies above $1F.
 */
bool MenuEsperHelpText(void)
{
    enum { WITH_OPERAND_FIRST = 0x1C, WITH_OPERAND_LAST = 0x1F };
    u16 line, at;
    u8 number;

    wr16(WMADDL, 0x9EC9);
    line = rd8(menu_hand_number);
    number = rd8(arrange_counts + line);
    if (number == NOTHING) {
        wr8(WMDATA, 0);
        return true;
    }
    MenuEsperHelpSource();
    at = rd16(rd24(menu_scratch_address_1) + (u16)(number << 1));
    for (;;) {
        u8 letter = rd8(rd24(menu_scratch_address_2) + at);

        if (letter != 0) {
            wr8(WMDATA, letter);
            at++;
            continue;
        }
        letter = rd8(rd24(menu_scratch_address_2) + (u16)(at - 1));
        wr8(WMDATA, 0);
        if (letter < WITH_OPERAND_FIRST || letter > WITH_OPERAND_LAST) {
            return letter > WITH_OPERAND_LAST;
        }
        at++;
    }
}

/*
 * @routine C3:5BDB MenuEsperHelpSource
 * WHAT IT DOES: Picks the help texts that go with the line under the hand.
 * HOW: Line 0 is the esper, line 6 its bonus, the ones between are spells.
 * WAITS: no.
 * Entry: the line at $4B. Exit: the list of offsets at $E7, the texts at $EB.
 */
void MenuEsperHelpSource(void)
{
    enum { LINE_ESPER = 0, LINE_BONUS = 6 };
    u8 line = rd8(menu_hand_number);

    if (line == LINE_ESPER) {
        MenuHelpTextsEspers();
    } else if (line == LINE_BONUS) {
        MenuHelpTextsEsperBonuses();
    } else {
        MenuHelpTextsSpells();
    }
}

/*
 * @routine C3:5BE3 MenuHelpTextsSpells
 * WHAT IT DOES: Points at the help texts of the spells.
 * HOW: Offsets to $E7, texts to $EB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHelpTextsSpells(void)
{
    set_help_texts(VER(0xD8CF80, 0xE6F690), 0xD8C9A0);
}

/*
 * @routine C3:5BF6 MenuHelpTextsEsperBonuses
 * WHAT IT DOES: Points at the help texts of the bonuses espers give at a new level.
 * HOW: Offsets to $E7, texts to $EB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHelpTextsEsperBonuses(void)
{
    set_help_texts(VER(0xEDFFD0, 0xCFFF6E), VER(0xEDFE00, 0xD0F600));
}

/*
 * @routine C3:5C09 MenuHelpTextsEspers
 * WHAT IT DOES: Points at the help texts of the espers' attacks.
 * HOW: Offsets to $E7, texts to $EB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHelpTextsEspers(void)
{
    set_help_texts(0xCFFE40, VER(0xCF3940, 0xD8CDA0));
}
