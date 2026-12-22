/* The line at the top of a list that explains what the hand is on. */
#include "ff6.h"

/* A table of offsets at $E7 and the texts they count from at $EB, both with their banks. */
static void choose_texts(u16 offsets, u8 offsets_bank, u16 texts, u8 texts_bank)
{
    wr16(menu_scratch_address_1, offsets);
    wr16(menu_scratch_address_2, texts);
    wr8(menu_scratch_bank_1, offsets_bank);
    wr8(menu_scratch_bank_2, texts_bank);
}

/*
 * @routine C3:56DF MenuExplainEsper
 * WHAT IT DOES: Puts the explanation of the esper under the hand ready.
 * HOW: Chooses the espers' texts and goes on with the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainEsper(void)
{
    MenuHelpTextsEspers();
    MenuExplainListed();
}

/*
 * @routine C3:56E5 MenuExplainSpell
 * WHAT IT DOES: Puts the explanation of the spell under the hand ready.
 * HOW: Chooses the spells' texts and goes on with the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainSpell(void)
{
    MenuHelpTextsSpells();
    MenuExplainListed();
}

/*
 * @routine C3:56EB MenuExplainLore
 * WHAT IT DOES: Puts the explanation of the lore under the hand ready.
 * HOW: Its offsets and texts, then the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainLore(void)
{
    choose_texts(VER(0x7A70, 0xFF3E), VER(0xED, 0xCF), VER(0x77A0, 0xFE00), 0xED);
    MenuExplainListed();
}

/*
 * @routine C3:5700 MenuExplainSwordTech
 * WHAT IT DOES: Puts the explanation of the sword skill under the hand ready.
 * HOW: Its offsets and texts, then the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainSwordTech(void)
{
    choose_texts(0xFFAE, 0xCF, 0xFD00, 0xCF);
    MenuExplainListed();
}

/*
 * @routine C3:5715 MenuExplainBlitz
 * WHAT IT DOES: Puts the explanation of the blitz under the hand ready.
 * HOW: Its offsets and texts, then the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainBlitz(void)
{
    choose_texts(0xFF9E, 0xCF, 0xFC00, 0xCF);
    MenuExplainListed();
}

/*
 * @routine C3:572A MenuExplainListed
 * WHAT IT DOES: Copies the explanation of the entry under the hand to $7E:9EC9.
 * HOW: The entry is read from the list at $7E:9D89 by the hand's choice at $4B.
 * WAITS: no.
 * Entry: the pointers at $E7 and $EB. Exit: nothing.
 */
void MenuExplainListed(void)
{
    u16 choice;

    wr16(WMADDL, 0x9EC9);
    choice = rd8(menu_hand_number);
    MenuExplain(rd8(menu_list_entries + choice));
}

/*
 * @routine C3:5738 MenuExplain
 * WHAT IT DOES: Copies an explanation to where the work RAM port points, or a blank for none.
 * HOW: $FF is none.
 * WAITS: no.
 * Entry: A is the number, its high byte 0. Exit: nothing.
 */
void MenuExplain(u16 a)
{
    enum { NOTHING = 0xFF };

    if ((u8)a == NOTHING) {
        MenuExplainNothing();
    } else {
        MenuExplainNumber(a);
    }
}

/*
 * @routine C3:573C MenuExplainNumber
 * WHAT IT DOES: Finds the text of a number and copies it.
 * HOW: A table of words at the pointer $E7 has the offsets.
 * WAITS: no.
 * Entry: A is the number. Exit: nothing.
 */
void MenuExplainNumber(u16 a)
{
    u16 entry = (u16)(a << 1);

    MenuExplainCopy(rd16(rd24(menu_scratch_address_1) + entry));
}

/*
 * @routine C3:5745 MenuExplainCopy
 * WHAT IT DOES: Copies a text up to its end.
 * HOW: A 0 ends it, unless the code before it is one of $1C to $1F: those take a number after
 * them, which may be 0, so the copying goes on.
 * WAITS: no.
 * Entry: Y is the text's offset from the pointer at $EB. Exit: nothing.
 */
void MenuExplainCopy(u16 y)
{
    enum { FIRST_WITH_NUMBER = 0x1C, LAST_WITH_NUMBER = 0x1F };
    u8 code;

    for (;;) {
        code = rd8(rd24(menu_scratch_address_2) + y);
        if (code == 0) {
            break;
        }
        wr8(WMDATA, code);
        y++;
    }
    code = rd8(rd24(menu_scratch_address_2) + (u16)(y - 1));
    if (code >= FIRST_WITH_NUMBER && code <= LAST_WITH_NUMBER) {
        MenuExplainZeroNumber(y);
    } else {
        MenuExplainEnd();
    }
}

/*
 * @routine C3:5763 MenuExplainEnd
 * WHAT IT DOES: Ends the copied text.
 * HOW: Writes a 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainEnd(void)
{
    wr8(WMDATA, 0);
}

/*
 * @routine C3:5767 MenuExplainZeroNumber
 * WHAT IT DOES: Copies a 0 that belongs to the code before it and goes on with the text.
 * HOW: Writes it and returns to the copying one byte on.
 * WAITS: no.
 * Entry: Y is the 0's offset. Exit: nothing.
 */
void MenuExplainZeroNumber(u16 y)
{
    wr8(WMDATA, 0);
    MenuExplainCopy((u16)(y + 1));
}

/*
 * @routine C3:576D MenuExplainNothing
 * WHAT IT DOES: Makes the explanation a single blank.
 * HOW: Writes $FF and the end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExplainNothing(void)
{
    wr8(WMDATA, 0xFF);
    MenuExplainEnd();
}
