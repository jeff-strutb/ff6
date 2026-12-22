/* Drawing the skills screen: windows, the kinds of skills, the member's data, the scrolling. */
#include "ff6.h"

enum { TEXT_USABLE = 0x20, TEXT_PALE = 0x24, TEXT_HEADING = 0x2C };
enum { SKILL_KINDS = 7, GOGO = 0x0C };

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

/*
 * @routine C3:4C80 MenuSkillsDraw
 * WHAT IT DOES: Draws the whole skills screen: windows, the member with his face, and the names
 * of the seven kinds of skills, those he has in white and the others pale.
 * HOW: Nine window descriptions, then the names with the attributes that MenuSkillsMark leaves
 * at $79. Layers 2 and 1 are sent before the names are written, layer 3 after.
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuSkillsDraw(void)
{
    static const u16 WINDOWS[] = {
        VER(0x4DA4, 0x546A), VER(0x4DA0, 0x5466), VER(0x4DA8, 0x546E), VER(0x4D9C, 0x5462),
        VER(0x4D98, 0x545E), VER(0x4DB0, 0x5476), VER(0x4DAC, 0x5472), VER(0x4DB8, 0x547E),
        VER(0x4DB4, 0x547A)
    };
    static const struct { u32 attribute; u16 name; } KINDS[SKILL_KINDS] = {
        { skill_kind_attributes, VER(0x5C48, 0x62A0) },     /* Espers */
        { skill_kind_attributes + 1, VER(0x5C51, 0x62A8) },     /* Magic */
        { skill_kind_attributes + 2, VER(0x5C59, 0x62AE) },     /* SwdTech */
        { skill_kind_attributes + 3, VER(0x5C63, 0x62B7) },     /* Blitz */
        { skill_kind_attributes + 4, VER(0x5C6B, 0x62C0) },     /* Lore */
        { skill_kind_attributes + 5, VER(0x5C72, 0x62C9) },     /* Rage */
        { skill_kind_attributes + 6, VER(0x5C79, 0x62D0) }      /* Dance */
    };
    unsigned i;
    bool c;

    wr8(menu_screen_value_2, 0);
    MenuAskAlsoReset();
    wr8(BG1SC, 0x01);
    (void)MenuClearLayer2();
    MenuClearLayer2Second();
    for (i = 0; i < sizeof WINDOWS / sizeof WINDOWS[0]; i++) {
        (void)MenuWindowHere(WINDOWS[i]);
    }
    MenuSendLayer2();
    MenuSkillsDrawMember();
    MenuSendLayer1();
    MenuClearLayer3();
    MenuClearLayer3Second();
    (void)MenuClearLayer3Third();
    MenuSkillDescriptionTiles();
#if JP
    MenuSmallSwordTechNames();
#endif
    c = MenuSkillsMark();
    for (i = 0; i < SKILL_KINDS; i++) {
        wr8(menu_text_attribute, rd8(KINDS[i].attribute));
        c = write_text(KINDS[i].name, c);
    }
    MenuSendLayer3();
}

/*
 * @routine C3:4D27 MenuSkillsDrawMember
 * WHAT IT DOES: Clears the two maps of layer 1 that the skills screen uses and draws the member.
 * HOW: Three labels from a list of texts, then the member's data.
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuSkillsDrawMember(void)
{
    MenuClearLayer1();
    MenuClearLayer1Second();
    wr8(menu_text_attribute, TEXT_PALE);
    (void)MenuTextList(VER(0x5C81, 0x62D6), 2 * 3);
    MenuSkillsMemberData();
}

/*
 * @routine C3:4D3D MenuSkillsMark
 * WHAT IT DOES: Finds out which of the seven kinds of skills a member can use.
 * HOW: Every attribute at $79 is set pale; each of his four battle commands is then looked for in
 * a list of seven commands, and what is found becomes white. Magic stands twice at the head of
 * the list, for Espers and Magic. For character 12 the Espers go pale again.
 * WAITS: no.
 * Entry: the member at $28. Exit: carry clear for characters below 12.
 */
bool MenuSkillsMark(void)
{
    enum { COMMANDS = 4 };
    u16 kind, record, command;
    int left;
    u8 who;

    kind = rd16(zero_word);
    do {
        wr8(DP(skill_kind_attributes, kind), TEXT_PALE);
        kind++;
    } while (kind != SKILL_KINDS);

    record = MenuMemberRecord();
    command = record;
    for (left = COMMANDS; left != 0; left--) {
        kind = rd16(zero_word);
        do {
            u8 has = rd8(menu_send_first_from + command);

            if (has == rd8(skill_kind_commands + kind)) {
                wr8(DP(skill_kind_attributes, kind), TEXT_USABLE);
            }
            kind++;
        } while (kind != SKILL_KINDS);
        command++;
    }

    who = rd8(zero_word + record);
    if (who == GOGO) {
        wr8(skill_kind_attributes, TEXT_PALE);
    }
    return who >= GOGO;
}

/*
 * @routine C3:4D7F MenuMagicDraw
 * WHAT IT DOES: Draws the spell list with its heading.
 * HOW: The heading's place gets "MP" and blanks; the Japanese version has two texts there. The
 * vertical blank then sends the second map of layer 3.
 * WAITS: for the part of a line outside the picture.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuMagicDraw(void)
{
    MenuClearLayer1();
    MenuMagicList();
    MenuMagicLines();
    wr8(menu_text_attribute, TEXT_HEADING);
    (void)MenuTextHere(VER(0x5C87, 0x62DC));
#if JP
    (void)MenuTextHere(0x62E5);
#endif
    MenuStatusPortraitStart();
    MenuAskLayer3Second();
}

/*
 * @routine C3:4DBC MenuSkillsLineTables
 * WHAT IT DOES: Sets up the three per-line transfers of the skills screen: one that moves layer 3
 * down, one that moves layer 1 sideways and one that scrolls the list on layer 1.
 * HOW: Channel 5 sends the ROM table C3:4E26 to $2112, channel 6 the table copied to $7E:9A09 to
 * $210D, channel 7 the one that MenuListScrollTable builds at $7E:9849 to $210E. Bits in $43 have
 * the vertical blank turn them on.
 * WAITS: no.
 * Entry: the list's first row at $49. Exit: nothing.
 */
void MenuSkillsLineTables(void)
{
    enum { BYTE_TWICE = 0x02, SIDEWAYS_TABLE = 0x0D, CHANNEL_5 = 0x20, CHANNELS_6_7 = 0xC0 };
    u16 i;

    wr8(DMAP5, BYTE_TWICE);
    wr8(BBAD5, 0x12);
    wr16(A1T5L, VER(0x4E26, 0x54EC));
    wr8(A1B5, 0xC3);
    wr8(DASB5, 0xC3);
    set8(menu_table_channels, CHANNEL_5);
    (void)MenuListScrollTable();

    i = rd16(zero_word);
    do {
        wr8(menu_layer_line_table + i, rd8(menu_sideways_table_rom + i));
        i++;
    } while (i != SIDEWAYS_TABLE);

    wr8(DMAP6, BYTE_TWICE);
    wr8(BBAD6, 0x0D);
    wr16(A1T6L, PTR(menu_layer_line_table));
    wr8(A1B6, 0x7E);
    wr8(DASB6, 0x7E);
    wr8(DMAP7, BYTE_TWICE);
    wr8(BBAD7, 0x0E);
    wr16(A1T7L, PTR(menu_list_scroll_table));
    wr8(A1B7, 0x7E);
    wr8(DASB7, 0x7E);
    set8(menu_table_channels, CHANNELS_6_7);
}

/*
 * @routine C3:4E2D MenuListScrollTable
 * WHAT IT DOES: Builds the per-line table that scrolls a skill list to its first row.
 * HOW: Copies the table C3:4E7F to $7E:9849. Its middle entries, a count of lines and a word
 * each, get 16 lines added for every row at $49; the head and the end are copied as they are.
 * WAITS: no.
 * Entry: the first row at $49. Exit: carry set.
 */
bool MenuListScrollTable(void)
{
    enum { LIST_FROM = 0x12, LIST_END = VER(0x5A, 0x63), TABLE_END = VER(0x5E, 0x67) };
    u16 at = rd16(zero_word);
    u16 scroll;

    do {
        wr8(menu_list_scroll_table + at, rd8(menu_list_scroll_table_rom + at));
        at++;
    } while (at != LIST_FROM);
    do {
        wr8(menu_list_scroll_table + at, rd8(menu_list_scroll_table_rom + at));
        at++;
        scroll = (u8)(rd8(menu_list_map_row) << 4);
        scroll = (u16)(scroll + rd16(menu_list_scroll_table_rom + at));
        wr16(menu_list_scroll_table + at, scroll);
        at = (u16)(at + 2);
    } while (at != LIST_END);
    do {
        wr8(menu_list_scroll_table + at, rd8(menu_list_scroll_table_rom + at));
        at++;
    } while (at != TABLE_END);
    return true;
}

/*
 * @routine C3:4EDD MenuMemberRecord
 * WHAT IT DOES: Gives the address of the record of the member on view.
 * HOW: The list of four addresses at $6D.
 * WAITS: no.
 * Entry: the member at $28. Exit: Y is the address.
 */
u16 MenuMemberRecord(void)
{
    u16 member = (u8)(rd8(menu_chosen_number) << 1);

    return rd16(DP(menu_member_records, member));
}

/*
 * @routine C3:4EE5 MenuSkillsMemberData
 * WHAT IT DOES: Draws the member's states, two strokes, his level, hit and magic points and the
 * esper he wears.
 * HOW: The record's address goes to $67, where the drawing routines take it.
 * WAITS: no.
 * Entry: the member at $28. Exit: nothing.
 */
void MenuSkillsMemberData(void)
{
    wr16(menu_member_record, MenuMemberRecord());
    MenuAilmentsDraw(VER(0x4F50, 0x4748), VER(0x42DD, 0x42DB));
    (void)MenuTextHere(VER(0x5CD1, 0x6333));
    (void)MenuTextHere(VER(0x5CD5, 0x6337));
    (void)MenuVitals(VER(0x4F12, 0x55E1));
    (void)MenuSkillsMemberEsper();
}

/*
 * @routine C3:4F08 MenuSkillsMemberEsper
 * WHAT IT DOES: Writes the name of the esper the member wears.
 * HOW: Attribute and place, then the common routine.
 * WAITS: no.
 * Entry: the record's address at $67. Exit: carry as the text leaves it.
 */
bool MenuSkillsMemberEsper(void)
{
    wr8(menu_text_attribute, TEXT_USABLE);
    return MenuEsperNameDraw(VER(0x421D, 0x41DB));
}
