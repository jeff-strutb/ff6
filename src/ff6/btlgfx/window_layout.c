/* Putting the battle's menu windows together in work RAM from the texts already drawn. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    PARTY_LINES = 4,
    TECH_LEVELS = 8,

    /* Blocks of drawn text, as the list at C2:DF9E numbers them. */
    BLOCK_ENEMY_NAMES = 0,
    BLOCK_PARTY_NAMES = 1,
    BLOCK_PARTY_HP = 2,
    BLOCK_PARTY_GAUGES = 3,
    BLOCK_ROW = 4,              /* and the three after it: the word in one of four rows */
    BLOCK_DEFEND = 8,           /* the same */
    BLOCK_SIDE_HP = 0x0C,
    BLOCK_SIDE_GAUGES = 0x0D,
    BLOCK_TECH_GAUGE = 0x0E,
    BLOCK_ROW_SHORT = 0x0F,
    BLOCK_DEFEND_SHORT = 0x10,

    /* Screen maps to send, as the list at C1:4746 numbers them. */
    MAP_PARTY = 0,
    MAP_COMMANDS = 1,
    MAP_SIDE = 2,

    TEXT_COMMANDS = 0x04,
    TEXT_COMMANDS_SHORT = 0x1F,
    TEXT_COMMANDS_OTHER = 0x20,

    NAME_WHITE = 0x21,
    NAME_YELLOW = 0x29,

    /* The second place a window is drawn in, one map row down. */
    SIDE_MAP = PTR(frame_map) + 0x40
};

/*
 * @routine C1:468C BattleGfxClearPartyMap
 * WHAT IT DOES: Clears the map the party's window is drawn in.
 * HOW: Tile $1EE.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearPartyMap(void)
{
    BattleGfxFillPartyMap(0x01EE);
}

/*
 * @routine C1:468F BattleGfxFillPartyMap
 * WHAT IT DOES: Fills the map the party's window is drawn in with one tile.
 * HOW: $280 bytes from $5855.
 * WAITS: no.
 * Entry: the map word; $0000 is zero. Exit: nothing.
 */
void BattleGfxFillPartyMap(u16 y)
{
    u16 at = rd16(zero_word);

    do {
        wr16(party_window_map + at, y);
        at += 2;
    } while (at != 0x0280);
}

/*
 * @routine C1:46D7 BattleGfxCopyTextBlock
 * WHAT IT DOES: Copies a block of drawn text into a window's map.
 * HOW: Line by line; the text's lines follow each other, the map's are 32 tiles apart.
 * WAITS: no.
 * Entry: $0010 from, $0012 to, $0014 bytes to a line, $0016 lines; $0000 is zero.
 * Exit: 0; $0010 and $0012 have moved past the block.
 */
u16 BattleGfxCopyTextBlock(void)
{
    enum { MAP_ROW_BYTES = 0x40 };
    u8 lines = rd8(display_scratch_4);

    do {
        u8 at = rd8(zero_word);

        do {
            u16 cell = rd16(AT(WORK_RAM, rd16(display_scratch_1)) + at);

            wr16(AT(WORK_RAM, rd16(display_scratch_2)) + at, cell);
            at += 2;
        } while (at != rd8(display_scratch_3));
        wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + rd16(display_scratch_3)));
        wr16(display_scratch_2, (u16)(rd16(display_scratch_2) + MAP_ROW_BYTES));
    } while (--lines != 0);
    return 0;
}

/*
 * @routine C1:4701 BattleGfxPlaceTextBlock
 * WHAT IT DOES: Puts one of the listed blocks of drawn text into its window.
 * HOW: Four words from C2:DF9E, from, to, width and height, go to $0010 for the copying.
 * WAITS: no.
 * Entry: the block's number; the high byte of A is 0; $0000 is zero.
 * Exit: the block's number again.
 */
u16 BattleGfxPlaceTextBlock(u16 a)
{
    enum { ENTRY_BYTES = 8 };
    u16 entry = W(HI(a), a << 3);
    u16 i = rd16(zero_word);
    u16 after;

    do {
        wr8(display_scratch_1 + i, rd8(text_blocks + entry));
        entry++;
        i++;
    } while (i != ENTRY_BYTES);
    after = BattleGfxCopyTextBlock();
    return W(HI(after), LO(a));
}

/*
 * @routine C1:471B BattleGfxSendPartyMap
 * WHAT IT DOES: Gives the map at $5855 as the next to go to video memory.
 * HOW: Runs into the general routine.
 * WAITS: until the map before it has been sent.
 * Entry: which of four places in video memory. Exit: 0.
 */
u16 BattleGfxSendPartyMap(u16 a)
{
    return BattleGfxSendWindowMap(a, PTR(party_window_map));
}

/*
 * @routine C1:471E BattleGfxSendWindowMap
 * WHAT IT DOES: Gives a drawn map as the next to go to video memory.
 * HOW: Notes length, target and source. The caller raises $7BBB, and the interrupt then
 * sends it a row at a time.
 * WAITS: until the map before it has been sent.
 * Entry: A the entry of the list at C1:4746, Y where in work RAM the map is. Exit: 0.
 */
u16 BattleGfxSendWindowMap(u16 a, u16 y)
{
    u16 entry;

    while (rd8(window_send_asked) != 0) {
        BattleGfxWaitFrame();
    }
    entry = W(HI(a), a << 2);
    wr16(window_send_bytes, rd16(window_map_transfers + entry));
    wr16(window_send_vram, rd16(window_map_transfers + 2 + entry));
    wr16(window_send_from, y);
    return 0;
}

/*
 * @routine C1:4756 BattleGfxLayoutPartyMap
 * WHAT IT DOES: Puts the battle's main window together: enemies, names, hit points and
 * gauges.
 * HOW: The first four blocks, then the map is made ready to go to $7800.
 * WAITS: until the map before it has been sent.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxLayoutPartyMap(void)
{
    u16 a = 0;

    for (u8 block = BLOCK_ENEMY_NAMES; block <= BLOCK_PARTY_GAUGES; block++) {
        a = BattleGfxPlaceTextBlock(W(HI(a), block));
    }
    return BattleGfxSendPartyMap(MAP_PARTY);
}

/*
 * @routine C1:477D BattleGfxMarkActingName
 * WHAT IT DOES: Turns all four names white and gives one another color.
 * HOW: Attributes $21 for every line, then those given for the one.
 * WAITS: no.
 * Entry: A the attributes, X the line. Exit: the attributes.
 */
u16 BattleGfxMarkActingName(u8 a, u16 x)
{
    for (u8 line = 0; line != PARTY_LINES; line++) {
        BattleGfxColorName(NAME_WHITE, line);
    }
    BattleGfxColorName(a, LO(x));
    return a;
}

/*
 * @routine C1:478E BattleGfxColorName
 * WHAT IT DOES: Gives the drawn name on one line other attributes.
 * HOW: Writes the high byte of the name's 14 cells, both rows; the table at C1:476A says
 * where each name starts.
 * WAITS: no.
 * Entry: A the attributes, its high byte 0; X the line. Exit: nothing.
 */
void BattleGfxColorName(u16 a, u8 x)
{
    enum { NAME_CELLS = 14 };
    u16 at = W(HI(a), rd8(name_offsets + W(HI(a), x & 3)));

    wr8(display_scratch_2, NAME_CELLS);
    do {
        wr8(drawn_party_names + 1 + at, LO(a));
        at += 2;
    } while (dec8(display_scratch_2) != 0);
}

/* Puts the four commands of the member with the open menu into the loaded text: number and
   color. An entry of the member's list is three bytes; bit 7 of the second one turns the
   command gray. `step` is what lies between two commands in the text. Then draws the text. */
static u16 draw_commands(u16 a, u32 commands, u32 flags, u32 code_at, u32 color_at, u8 step)
{
    enum { COMMANDS = 4, ENTRY_BYTES = 3 };
    u16 member = rd16(menu_member);
    u16 entry = W(HI(a), rd8(member_commands_at + member));
    u8 at = 0;

    do {
        u8 gray;

        wr8(code_at + at, rd8(commands + entry));
        gray = BattleGfxGrayBit(rd8(flags + entry));
        set8(color_at + at, gray);
        entry += ENTRY_BYTES;
        at += step;
    } while (at != COMMANDS * step);
    a = BattleGfxDrawWindowText(at);
    return BattleGfxSendPartyMap(W(HI(a), MAP_COMMANDS));
}

/* Marks the name of the member with the open menu and puts the names into the window. */
static u16 mark_and_place_names(void)
{
    struct r_a16_x16 acting = BattleGfxFindActingLine();
    u16 a = BattleGfxMarkActingName(NAME_YELLOW, acting.x);

    return BattleGfxPlaceTextBlock(W(HI(a), BLOCK_PARTY_NAMES));
}

/*
 * @routine C1:47A9 BattleGfxDrawCommandWindow
 * WHAT IT DOES: Draws the command window of the member whose turn it is.
 * HOW: There are three. The usual one has the names beside it with the member's in yellow
 * and lists his four commands from $202E. With the short command setting ($2F2E) they are
 * laid out as a cross and the names stay as they are. A member asked for with the other
 * kind of menu ($62CC) gets the commands at $205E. The map then goes to $7900.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is passed on. Exit: 0.
 */
u16 BattleGfxDrawCommandWindow(u16 a)
{
    u16 member = rd16(menu_member);

    if (rd8(menu_kind + member) != 0) {
        a = mark_and_place_names();
        a = BattleGfxLoadText(W(HI(a), TEXT_COMMANDS_OTHER));
        return draw_commands(a, control_commands, control_commands + 1, VER(fixed_text_codes + 4, fixed_text_codes + 5), fixed_text_codes + VER(2, 3), VER(8, 9));
    }
    if (rd8(command_menu_short) != 0) {
        a = BattleGfxLoadText(W(HI(a), TEXT_COMMANDS_SHORT));
        return draw_commands(a, member_commands, member_commands + 1, fixed_text_codes + 5, fixed_text_codes + 3, 9);
    }
    a = mark_and_place_names();
    a = BattleGfxLoadText(W(HI(a), TEXT_COMMANDS));
    return draw_commands(a, member_commands, member_commands + 1, fixed_text_codes + 5, fixed_text_codes + 3, 8);
}

/*
 * @routine C1:486F BattleGfxLayoutTechWindow
 * WHAT IT DOES: Puts the SwdTech window together, with the figures of the techniques that
 * are known in white and the rest in gray.
 * HOW: Colors the eight drawn figures from the run of attributes at C2:A860, begun the
 * sooner the fewer are known ($2020 is that number less one), and places hit points,
 * gauges and scale. The map goes to $7A00.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is 0. Exit: 0.
 */
u16 BattleGfxLayoutTechWindow(u16 a)
{
    u16 color;

    (void)rd16(menu_member);
    color = W(HI(a), TECH_LEVELS - 1 - rd8(swordtechs_beyond_first));
    for (u16 figure = 0; figure != TECH_LEVELS; figure++) {
        wr8(swordtech_bar_upper + 1 + figure * 2, rd8(tech_figure_colors + color));
        color++;
    }
    a = BattleGfxPlaceTextBlock(BLOCK_SIDE_HP);
    a = BattleGfxPlaceTextBlock(W(HI(a), BLOCK_SIDE_GAUGES));
    a = BattleGfxPlaceTextBlock(W(HI(a), BLOCK_TECH_GAUGE));
    return BattleGfxSendWindowMap(W(HI(a), MAP_SIDE), SIDE_MAP);
}

/* The window beside the commands: hit points, gauges and one word, level with the command
   the cursor is on, or in its one place when the short command setting is on. */
static u16 layout_side_window(u16 a, u8 word_short, u8 word_first)
{
    u8 word;

    a = BattleGfxPlaceTextBlock(W(HI(a), BLOCK_SIDE_HP));
    a = BattleGfxPlaceTextBlock(W(HI(a), BLOCK_SIDE_GAUGES));
    if (rd8(command_menu_short) != 0) {
        word = word_short;
    } else {
        u16 member = rd16(menu_member);

        word = (u8)(rd8(command_cursor + member) + word_first);
    }
    a = BattleGfxPlaceTextBlock(W(HI(a), word));
    return BattleGfxSendWindowMap(W(HI(a), MAP_SIDE), SIDE_MAP);
}

/*
 * @routine C1:48A1 BattleGfxLayoutDefendWindow
 * WHAT IT DOES: Puts the small window with the word Def. together.
 * HOW: Block 8 and on by the cursor's row, or block $10 with the short command setting.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is passed on. Exit: nothing.
 */
void BattleGfxLayoutDefendWindow(u16 a)
{
    (void)layout_side_window(a, BLOCK_DEFEND_SHORT, BLOCK_DEFEND);
}

/*
 * @routine C1:48C8 BattleGfxLayoutRowWindow
 * WHAT IT DOES: Puts the small window with the word Row together.
 * HOW: Block 4 and on by the cursor's row, or block $0F with the short command setting.
 * WAITS: until the map before it has been sent.
 * Entry: the high byte of A is passed on. Exit: 0.
 */
u16 BattleGfxLayoutRowWindow(u16 a)
{
    return layout_side_window(a, BLOCK_ROW_SHORT, BLOCK_ROW);
}

/*
 * @routine C1:48EF BattleGfxResetSideMap
 * WHAT IT DOES: Makes the side windows' map like the main window's again.
 * HOW: Copies 512 bytes from $5855.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxResetSideMap(void)
{
    move_up(AT(WORK_RAM, SIDE_MAP), party_window_map, 0x0200);
    return 0;
}

/*
 * @routine C1:4EBF BattleGfxSetMenuColorMath
 * WHAT IT DOES: Sets on which layers color arithmetic works in the 72 lines from $8BF1, in
 * the menu's part of the screen.
 * HOW: Every fourth byte of the table that HDMA carries to the registers from TMW on; the
 * third of each four is CGADSUB. The callers give $83, first and second layer, or $82, the
 * second alone; both subtract.
 * WAITS: no.
 * Entry: the byte; $0000 is zero. Exit: nothing; A is kept.
 */
void BattleGfxSetMenuColorMath(u8 a)
{
    enum { PART_BYTES = 0x48 };
    u16 at = rd16(zero_word);

    do {
        wr8(battle_line_arithmetic + 606 + at, a);
        wr8(battle_line_arithmetic + 678 + at, a);
        wr8(battle_line_arithmetic + 750 + at, a);
        wr8(battle_line_arithmetic + 822 + at, a);
        at += 4;
    } while (at != PART_BYTES);
}
