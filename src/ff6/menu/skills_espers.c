/* The list of espers on the skills screen, and the page that shows what one of them teaches. */
#include "ff6.h"

enum { TEXT_USABLE = 0x20, TEXT_WORN = 0x28, TEXT_HEADING = 0x2C };
enum { BLANK = 0xFF, NONE = 0xFF, DOTS = 0xC7, PER_CENT = 0xCD, KNOWN = 0xFF };
enum { BUTTON_A = 0x80, BUTTON_B = 0x80, CURSOR_ON = 0x10 };

/* Writes a text of this bank: one row of letters, or in the Japanese version two with the
   voicing marks. The Japanese writer hands on a carry. */
static bool write_text(u16 text, bool c)
{
#if JP
    return MenuFrameTilesOrText(text, c).c;
#else
    (void)MenuTextHere(text);
    return c;
#endif
}

/* Blanks for the text that is being put together. */
static void put_blanks(int letters)
{
    for (; letters != 0; letters--) {
        wr8(WMDATA, BLANK);
    }
}

/*
 * @routine C3:5452 MenuEsperDraw
 * WHAT IT DOES: Draws the list of espers with its heading.
 * HOW: Clears layer 1's first map, writes the lines, then the heading, and has the vertical blank
 * send the second map of layer 3.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuEsperDraw(bool c)
{
    MenuClearLayer1();
    wr8(menu_text_attribute, TEXT_USABLE);
    c = MenuEsperLines(c);
    wr8(menu_text_attribute, TEXT_HEADING);
    (void)write_text(VER(0x5CA7, 0x6309), c);
    MenuStatusPortraitStart();
    MenuAskLayer3Second();
}

/*
 * @routine C3:546C MenuEsperLines
 * WHAT IT DOES: Writes the lines of the esper list that are on the screen.
 * HOW: Eight lines, Japanese nine; each is two rows of the map, which goes round after 32.
 * WAITS: for the part of a line outside the picture.
 * Entry: carry, without effect; the first row at $4A. Exit: carry as the last
 * text leaves it.
 */
bool MenuEsperLines(bool c)
{
    int left;

    MenuEsperList(c);
    MenuListFirstRow();
    for (left = VER(8, 9); left != 0; left--) {
        c = MenuEsperLine();
        wr8(menu_scratch_row, (rd8(menu_scratch_row) + 2) & 0x1F);
    }
    return c;
}

/*
 * @routine C3:5486 MenuEsperList
 * WHAT IT DOES: Lists the espers the party owns, in the order the menu shows them.
 * HOW: The 32 bits from $1A69 become the esper's number or $FF at $7E:9DED. Each of the 27 is then
 * put at its place in the list at $7E:9D89, which the table D1:F9B5 has, counted from 1.
 * WAITS: no.
 * Entry: carry, which is only turned through the bytes and lost. Exit: nothing.
 */
void MenuEsperList(bool c)
{
    enum { NUMBERS = 0x9DED, ENTRIES = 29, ESPERS = 27 };
    u16 byte, i;
    int bit;

    (void)c;
    wr16(WMADDL, NUMBERS);
    byte = rd16(zero_word);
    wr8(menu_scratch_byte_1, 0);
    do {
        u8 owned = rd8(espers_owned + byte);

        for (bit = 0; bit < 8; bit++) {
            if (owned & 1 << bit) {
                wr8(WMDATA, rd8(menu_scratch_byte_1));
            } else {
                wr8(WMDATA, NONE);
            }
            (void)inc8(menu_scratch_byte_1);
        }
        byte++;
    } while (byte != 4);

    wr16(WMADDL, PTR(menu_list_entries));
    put_blanks(ENTRIES);

    wr16(WMADDL, NUMBERS);
    for (i = 0; i < ESPERS; i++) {
        u8 esper = rd8(WMDATA);

        if (!(esper & 0x80)) {
            u8 place = (u8)(rd8(esper_list_order + esper) - 1);

            wr8(menu_list_entries + place, esper);
        }
    }
}

/*
 * @routine C3:54E3 MenuEsperLine
 * WHAT IT DOES: Writes one line of the esper list: two espers.
 * HOW: The names' table is set before each.
 * WAITS: for the part of a line outside the picture.
 * Entry: the entry at $E5, the map row at $E6. Exit: carry from the second text.
 */
bool MenuEsperLine(void)
{
    bool c;

    MenuEsperNames();
    (void)MenuEsperEntry(0x03);
    (void)inc8(menu_scratch_entry);
    MenuEsperNames();
    c = MenuEsperEntry(0x11);
    (void)inc8(menu_scratch_entry);
    return c;
}

/*
 * @routine C3:54FA MenuEsperNames
 * WHAT IT DOES: Chooses the table of esper names for the name writer.
 * HOW: Letters to a name at $EB, the table's pointer at $EF.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperNames(void)
{
    wr16(menu_scratch_address_2, 8);
    wr16(menu_scratch_address_3, VER(0xF6E1, 0x750E));
    wr8(menu_scratch_word_1, VER(0xE6, 0xED));
}

/*
 * @routine C3:5509 MenuEsperEntry
 * WHAT IT DOES: Writes one esper with what calling it costs, or blanks if the party lacks it.
 * HOW: Pale if somebody wears it. The espers are the attacks from $36 on.
 * WAITS: for the part of a line outside the picture.
 * Entry: X is the column; the entry at $E5, the map row at $E6. Exit: carry from the text.
 */
bool MenuEsperEntry(u16 x)
{
    enum { FIRST_ESPER = 0x36 };
    u16 entry;
    u8 esper, cost;
    u8 row = rd8(menu_scratch_row);
    bool c;

#if !JP
    row++;
#endif
    wr16(menu_built_text, MenuMapPlace(row, x));
    entry = rd8(menu_scratch_entry);
    esper = rd8(menu_list_entries + entry);
    if (esper == NONE) {
        wr16(WMADDL, 0x9E8B);
        put_blanks(12);
        c = true;
    } else {
        MenuBuildName(MenuEsperWearer(esper).a);
        entry = rd8(menu_scratch_entry);
        esper = rd8(menu_list_entries + entry);
        cost = MenuAttackCost((u8)(esper + FIRST_ESPER)).a;
        wr16(WMADDL, 0x9E93);
        wr8(WMDATA, DOTS);
        c = MenuNumberByte(cost);
        wr8(WMDATA, rd8(menu_digits));
        wr8(WMDATA, rd8(menu_digits + 1));
        wr8(WMDATA, rd8(menu_digits + 2));
    }
    wr8(WMDATA, 0);
    return MenuBuiltText(c).c;
}

/*
 * @routine C3:5574 MenuEsperWearer
 * WHAT IT DOES: Looks for the character who wears an esper and sets the text's attribute by it.
 * HOW: Goes through the sixteen records; pale if one has it, white if none.
 * WAITS: no.
 * Entry: A is the esper. Exit: A the same; X is the offset of the wearer's record, or of the end;
 * the attribute at $29.
 */
struct r_a8_x16 MenuEsperWearer(u8 a)
{
    enum { RECORDS = 16, RECORD = 0x25 };
    u16 record;
    u8 attribute = TEXT_USABLE;
    int left;

    wr8(menu_scratch_byte_1, a);
    record = rd16(zero_word);
    for (left = RECORDS; left != 0; left--) {
        u8 worn = rd8(character_esper + record);

        if (worn == rd8(menu_scratch_byte_1)) {
            attribute = TEXT_WORN;
            break;
        }
        record = (u16)(record + RECORD);
    }
    wr8(menu_text_attribute, attribute);
    return (struct r_a8_x16){ rd8(menu_scratch_byte_1), record };
}

/*
 * @routine C3:559A MenuEsperWornMessage
 * WHAT IT DOES: Writes who wears the esper already: the name and " has it!".
 * HOW: The name's letters up to the first $FF, then the text C3:5CD9.
 * WAITS: no.
 * Entry: X is the offset of the wearer's record. Exit: carry from the text.
 */
bool MenuEsperWornMessage(u16 x)
{
    enum { NAME = 6, NAME_ENDS = 0xFF };
    bool shorter = false;
    u16 at;
    int left;
    u8 letter;

    wr8(menu_text_attribute, TEXT_USABLE);
    wr16(menu_built_text, VER(0x40CD, 0x40DD));
    wr16(WMADDL, 0x9E8B);
    for (left = NAME; left != 0; left--) {
        letter = rd8(character_name + x);
        if (letter == NAME_ENDS) {
            shorter = true;
            break;
        }
        wr8(WMDATA, letter);
        x++;
    }
    at = rd16(zero_word);
    for (;;) {
        letter = rd8(esper_worn_text + at);
        if (letter == 0) {
            break;
        }
        wr8(WMDATA, letter);
        at++;
    }
    wr8(WMDATA, 0);
    return MenuBuiltText(shorter).c;
}

/*
 * @routine C3:5897 MenuEsperPageOpen
 * WHAT IT DOES: Turns from the list of espers to the page of the one chosen.
 * HOW: Keeps the hand's place in the list at $8E and $90 and the first row at $5F, draws the page
 * into layer 1's second map, sends both maps and moves the list part of layer 1 sideways to it by
 * the word at $7E:9A10. The line table is built for row 7, where the page stands still.
 * WAITS: for a vertical blank, and for the part of a line outside the picture.
 * Entry: the esper at $99, its place in the list at $4B. Exit: nothing.
 */
void MenuEsperPageOpen(void)
{
    wr16(menu_list_place_kept, rd16(menu_hand_list_column));
    wr8(menu_list_first_row_kept, rd8(menu_list_first_row));
    MenuEsperLinesTake();
    MenuEsperPageDraw();
    MenuAskLayer1Second();
    MenuWaitVblank();
    MenuAskLayer1();
    wr16(menu_sideways_list_part, 0x0100);
    wr8(menu_row_kept, rd8(menu_list_map_row));
    wr8(menu_list_map_row, 7);
    (void)MenuListScrollTable();
    clear8(menu_hands_shown, 0xC0);
    MenuEsperPageHandLayout();
    MenuEsperPageHandPlace();
}

/*
 * @routine C3:58CE MenuStepEsperPage
 * WHAT IT DOES: The menu's step while an esper's page is open: A on the name puts the esper on, B
 * goes back to the list.
 * HOW: If somebody wears it already, a message says who for 32 frames, in step $34. Otherwise
 * the member gets it, the sound plays and the list comes back.
 * WAITS: for the part of a line outside the picture; for a vertical blank when it goes back.
 * Entry: new buttons at $08 and $09. Exit: nothing.
 */
void MenuStepEsperPage(void)
{
    enum { STEP_MESSAGE = 0x34, MESSAGE_FRAMES = 0x20 };
    bool carry;

    MenuEsperPageHandMove();
    carry = MenuEsperHelpText();
    if ((rd8(menu_buttons_new) & BUTTON_A) && rd8(menu_hand_number) == 0) {
        struct r_a8_x16 wearer = MenuEsperWearer(rd8(menu_screen_value_1));

        wr8(menu_scratch_byte_1, wearer.a);
        if (rd8(menu_text_attribute) == TEXT_WORN) {
            MenuSoundWrong();
            set8(menu_mode_flags, CURSOR_ON);
            (void)MenuEsperWornMessage(wearer.x);
            wr16(menu_wait_frames, MESSAGE_FRAMES);
            wr8(menu_step, STEP_MESSAGE);
            MenuAskLayer1Second();
            return;
        }
        MenuSoundChosen();
        MenuEsperPageClose(MenuEsperPutOn());
        return;
    }
    if (!(rd8(menu_buttons_new + 1) & BUTTON_B)) {
        MenuEsperPageNothing();
        return;
    }
    MenuSoundHandAlways();
    MenuEsperPageClose(carry);
}

/*
 * @routine C3:5913 MenuEsperPageClose
 * WHAT IT DOES: Goes back from an esper's page to the list.
 * HOW: Writes the lines again from the row kept at $5F, starts the scroll arrow with its step and
 * height, puts the hand where it was, moves layer 1 back and goes on with step $1E.
 * WAITS: for a vertical blank, and for the part of a line outside the picture.
 * Entry: carry, without effect. Exit: nothing.
 */
void MenuEsperPageClose(bool c)
{
    enum { STEP_ESPER_LIST = 0x1E };
    u16 arrow;
    u8 row;

    set8(menu_mode_flags, CURSOR_ON);
    wr8(menu_list_map_row, rd8(menu_row_kept));
    (void)MenuEsperLines(c);
    arrow = MenuListArrowStart().x;
    wr16(menu_task_bar_step + arrow, VER(0x1000, 0x1333));
    wr16(menu_task_bar_begin + arrow, 0x0060);
#if JP
    MenuLoreHandLayout();
#else
    MenuEsperHandLayout();
#endif
    wr8(menu_hand_column, rd8(menu_list_place_kept));
    wr16(menu_hand_list_column, rd16(menu_list_place_kept));
    wr8(menu_list_first_row, rd8(menu_list_first_row_kept));
    wr8(menu_scratch_byte_1, rd8(menu_list_first_row));
    row = rd8(menu_hand_list_row);
    wr8(menu_hand_row, (u8)(row - rd8(menu_scratch_byte_1)));
#if JP
    (void)MenuLoreHandPlace();
#else
    (void)MenuEsperHandPlace();
#endif
    wr8(menu_list_last_first_row, VER(6, 5));
    wr8(menu_list_page_rows, VER(8, 9));
    wr8(menu_list_columns, 2);
    MenuAskLayer1();
    MenuWaitVblank();
    wr16(menu_sideways_list_part, 0);
    wr16(menu_layer2_across, 0x0100);
    wr16(menu_layer3_across, 0x0100);
    (void)MenuListScrollTable();
    MenuAskLayer1Second();
    wr8(menu_step, STEP_ESPER_LIST);
    MenuEsperPageNothing();
}

/*
 * @routine C3:597C MenuEsperPageNothing
 * WHAT IT DOES: Nothing; the common end of the esper page's step.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperPageNothing(void)
{
}

/*
 * @routine C3:597D MenuEsperPageHandLayout
 * WHAT IT DOES: Sets the hand up for the esper's page.
 * HOW: Hands its layout to the common part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperPageHandLayout(void)
{
    MenuHandLayoutHere(VER(0x598C, 0x5FE1));
}

/*
 * @routine C3:5983 MenuEsperPageHandMove
 * WHAT IT DOES: Moves the hand on the esper's page by the pad.
 * HOW: The common moving, then the place.
 * WAITS: for the part of a line outside the picture.
 * Entry: buttons at $0B. Exit: nothing.
 */
void MenuEsperPageHandMove(void)
{
    MenuHandMove();
    MenuEsperPageHandPlace();
}

/*
 * @routine C3:5986 MenuEsperPageHandPlace
 * WHAT IT DOES: Finds the hand's place on the esper's page.
 * HOW: Hands the list of places to the common part.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void MenuEsperPageHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0x5991, 0x5FE6));
}

/* Writes the page's last line: what the esper gives at a new level, or blanks. */
static void write_level_bonus(u8 bonus)
{
    enum { LINE = VER(0x4713, 0x4753), LABEL = VER(14, 11), BONUS_NAME = VER(9, 8) };
    u16 at;
    int left;

    if (bonus == NONE) {
        (void)MenuTextBegin(LINE);
        wr16(WMADDL, 0x9E8B);
        put_blanks(VER(23, 19));
    } else {
        wr8(WRMPYA, bonus);
        wr8(WRMPYB, BONUS_NAME);
        (void)MenuTextBegin(LINE);
        at = rd16(zero_word);
        do {
            wr8(WMDATA, rd8(esper_bonus_label + at));
            at++;
        } while (at != LABEL);
        at = rd16(RDMPYL);
        for (left = BONUS_NAME; left != 0; left--) {
            wr8(WMDATA, rd8(esper_bonus_names + at));
            at++;
        }
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(true);
}

/*
 * @routine C3:599F MenuEsperPageDraw
 * WHAT IT DOES: Draws an esper's page: its name, the spells it teaches with how fast, how far the
 * member has learned them, and what it gives at a new level.
 * HOW: Eleven bytes to an esper: five pairs of rate and spell, $FF for none, then the bonus. The
 * lines are two rows apart, counted at $F5. The names of the bonuses are nine letters each from
 * CF:FEAE, eight in the Japanese version.
 * WAITS: for the part of a line outside the picture.
 * Entry: the esper at $99, its place in the list at $4B, the member at $28 and $67. Exit: nothing.
 */
void MenuEsperPageDraw(void)
{
    enum { NAME = 8, ESPER_DATA = 11, FIRST_ROW = VER(0x11, 0x12), END_ROW = VER(0x1B, 0x1C) };
    u16 at, choice, row;
    u8 esper, spell;
    int left;
    bool c;

    wr8(menu_text_attribute, TEXT_USABLE);
    c = write_text(VER(0x5CEA, 0x634C), false);     /* a carry coming in is lost at once */
    (void)write_text(VER(0x5CE2, 0x6343), c);

    (void)MenuEsperWearer(rd8(menu_screen_value_1));
    (void)MenuTextBegin(VER(0x4411, 0x4451));
    esper = rd8(menu_screen_value_1);
    at = (u8)(esper << 3);
    for (left = NAME; left != 0; left--) {
        wr8(WMDATA, rd8(esper_names + at));
        at++;
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText((esper & 0x20) != 0);

    choice = rd8(menu_hand_number);
    wr8(WRMPYA, rd8(menu_list_entries + choice));
    wr8(WRMPYB, ESPER_DATA);
    wr8(menu_text_attribute, TEXT_USABLE);
    wr16(menu_scratch_word_3, FIRST_ROW);
    at = rd16(RDMPYL);
    do {
        wr8(menu_scratch_byte_1, rd8(esper_data + at));
        at++;
        wr8(menu_scratch_byte_2, rd8(esper_data + at));
        at++;
        row = rd16(menu_scratch_word_3);
        spell = rd8(menu_scratch_byte_2);
        MenuEsperSpellLine(0x05, row);
        row = rd16(menu_scratch_word_3);
        wr8(menu_scratch_byte_2, spell);
        MenuEsperPageProgress(0x18, row);
        (void)inc16(menu_scratch_word_3);
        (void)inc16(menu_scratch_word_3);
    } while (rd16(menu_scratch_word_3) != END_ROW);

    write_level_bonus(rd8(esper_data + at));
}

/*
 * @routine C3:5A84 MenuEsperPageProgress
 * WHAT IT DOES: Writes how far the member has learned a spell that the esper teaches.
 * HOW: Two digits and a per cent sign; "100" once it is
 * known; blanks if there is no spell.
 * WAITS: no.
 * Entry: X and Y are column and row, the spell at $E1, the member at $28. Exit: nothing.
 */
void MenuEsperPageProgress(u16 x, u16 y)
{
    u8 spell, progress;
    bool c = true;

    wr16(menu_built_text, MenuEsperMapPlace(x, y));
    wr16(WMADDL, 0x9E8B);
    spell = rd8(menu_scratch_byte_2);
    if (spell == NONE) {
        put_blanks(4);
    } else {
        progress = MenuSpellProgress(spell);
        if (progress == KNOWN) {
            wr8(WMDATA, VER(0xB5, 0x54));
            wr8(WMDATA, VER(0xB4, 0x53));
            wr8(WMDATA, VER(0xB4, 0x53));
        } else {
            wr8(WMDATA, BLANK);
            c = MenuNumberByte(progress);
            wr8(WMDATA, rd8(menu_digits + 1));
            wr8(WMDATA, rd8(menu_digits + 2));
        }
        wr8(WMDATA, PER_CENT);
    }
    wr8(WMDATA, 0);
    (void)MenuBuiltText(c);
}
