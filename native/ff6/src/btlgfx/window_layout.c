/* window_layout.c: the battle's windows put together from the texts that are drawn, and sent to the text layer. */
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

u8 battle_main_layers, battle_sub_layers;
u8 menu_main_layers, menu_sub_layers;
Cell party_window_map[PARTY_MAP_ROWS][SCREEN_COLUMNS];
Cell side_window_map[SIDE_MAP_ROWS][SCREEN_COLUMNS];

/* Where the parts of a window are in its map. The words Row and Def. stand level with the command the cursor is on. */
enum {
    COLUMN_WORDS = 2,                   /* enemies' names, conditions, the SwdTech scale */
    COLUMN_PARTY_NAMES = 14, COLUMN_HP = 21, COLUMN_GAUGES = 25,
    COLUMN_ROW = 1, COLUMN_ROW_SHORT = 2, COLUMN_DEFEND = 7, COLUMN_DEFEND_SHORT = 14
};

/* The windows' places in the text layer's map: rows from WINDOW_ROWS on. */
enum { PAGE_PARTY = WINDOW_ROWS, PAGE_COMMANDS = WINDOW_ROWS + 8, PAGE_SIDE = WINDOW_ROWS + 16 };

/*
 * @routine C1:468C BattleGfxClearPartyMap
 * WHAT IT DOES: Clears the map the main window is put together in.
 */
void BattleGfxClearPartyMap(void)
{
    BattleGfxFillPartyMap((Cell){ .tile = EMPTY_LETTER });
}

/*
 * @routine C1:468F BattleGfxFillPartyMap
 * WHAT IT DOES: Fills the map the main window is put together in with one cell.
 */
void BattleGfxFillPartyMap(Cell cell)
{
    for (unsigned row = 0; row < PARTY_MAP_ROWS; row++) {
        for (unsigned column = 0; column < SCREEN_COLUMNS; column++) {
            party_window_map[row][column] = cell;
        }
    }
}

/*
 * @routine C1:46D7 BattleGfxCopyTextBlock
 * @routine C1:4701 BattleGfxPlaceTextBlock
 * WHAT IT DOES: Copies a block of drawn text into a window's map. What is over its upper or lower edge is left out.
 */
static void place_block(const Cell *from, u8 width, u8 rows, Cell (*map)[SCREEN_COLUMNS], u8 column, s8 first_row)
{
    for (u8 i = 0; i < rows; i++) {
        s16 row = (s16)(first_row + i);

        for (u8 x = 0; x < width && row >= 0 && row < SIDE_MAP_ROWS; x++) {
            map[row][column + x] = from[i * width + x];
        }
    }
}

#define PLACE_BLOCK(block, map, column, row) \
    place_block((block)[0], (u8)(sizeof (block)[0] / sizeof(Cell)), (u8)(sizeof (block) / sizeof (block)[0]), (map), \
                (column), (row))

static void place_party_names(Cell (*map)[SCREEN_COLUMNS])
{
    PLACE_BLOCK(drawn_party_names, map, COLUMN_PARTY_NAMES, 0);
}

static void place_hp_and_gauges(Cell (*map)[SCREEN_COLUMNS])
{
    PLACE_BLOCK(drawn_party_hp, map, COLUMN_HP, 0);
    PLACE_BLOCK(drawn_party_gauges, map, COLUMN_GAUGES, 0);
}

/*
 * @routine C1:471E BattleGfxSendWindowMap
 * @routine C1:471B BattleGfxSendPartyMap
 * WHAT IT DOES: Has a window that is put together go to the text layer's map, a row a frame.
 */
static void BattleGfxSendWindowMap(Cell (*map)[SCREEN_COLUMNS], u8 page)
{
    window_send = (WindowSend){ .cells = map[0], .map = &battle_map_3, .row = page, .rows_left = WINDOW_SEND_ROWS };
}

/* A window still on its way goes to its end at once, before its map is changed for the next one. */
static void finish_window_send(void)
{
    if (window_send.rows_left != 0) {
        battle_map_put(window_send.map, window_send.column, window_send.row, SCREEN_COLUMNS, WINDOW_SEND_ROWS,
                       window_send.cells);
        window_send.rows_left = 0;
    }
}

/*
 * @routine C1:4756 BattleGfxLayoutPartyMap
 * WHAT IT DOES: Puts the battle's main window together: enemies, names, hit points and gauges; and has it sent.
 */
void BattleGfxLayoutPartyMap(void)
{
    finish_window_send();
    PLACE_BLOCK(drawn_enemy_names, party_window_map, COLUMN_WORDS, 0);
    place_party_names(party_window_map);
    place_hp_and_gauges(party_window_map);
    BattleGfxSendWindowMap(party_window_map, PAGE_PARTY);
}

/*
 * @routine C1:478E BattleGfxColorName
 * WHAT IT DOES: Gives the drawn name on one line of the party window another colour.
 */
static void BattleGfxColorName(u8 palette, u8 line)
{
    for (unsigned row = 2u * line; row < 2u * line + 2; row++) {
        for (unsigned i = 0; i < sizeof drawn_party_names[row] / sizeof(Cell); i++) {
            drawn_party_names[row][i].palette = palette;
            drawn_party_names[row][i].priority = 1;
        }
    }
}

/*
 * @routine C1:477D BattleGfxMarkActingName
 * WHAT IT DOES: Turns all four names white and gives the one on a line, if it is not NO_ACTING_LINE, another colour.
 */
void BattleGfxMarkActingName(u8 palette, u8 line)
{
    for (u8 other = 0; other < MEMBERS; other++) {
        BattleGfxColorName(TEXT_WHITE, other);
    }
    if (line != NO_ACTING_LINE) {
        BattleGfxColorName(palette, line);
    }
}

/*
 * @routine C1:47A9 BattleGfxDrawCommandWindow
 * WHAT IT DOES: Draws the command window of the member whose menu is open, and has it sent.
 * HOW: There are three. The usual one has the names beside it, the member's in yellow, and lists his four commands. In
 * the short form they are laid out as a cross and the names stay as they are. While he controls a monster its attacks
 * are listed in their place.
 */
void BattleGfxDrawCommandWindow(void)
{
    u8 member = open_menu_member;

    finish_window_send();
    place_hp_and_gauges(party_window_map);
    if (!menu_controls_enemy[member] && command_menu_short) {
        BattleGfxDrawCommandNames(COMMANDS_CROSS, member_commands[member], party_window_map[0]);
    } else {
        BattleGfxMarkActingName(TEXT_YELLOW, BattleGfxFindActingLine());
        place_party_names(party_window_map);
        if (menu_controls_enemy[member]) {
            BattleGfxDrawCommandNames(COMMANDS_CONTROLLED, controlled_attacks[member], party_window_map[0]);
        } else {
            BattleGfxDrawCommandNames(COMMANDS_LISTED, member_commands[member], party_window_map[0]);
        }
    }
    BattleGfxSendWindowMap(party_window_map, PAGE_COMMANDS);
}

/*
 * @routine C1:486F BattleGfxLayoutTechWindow
 * WHAT IT DOES: Puts the SwdTech window together, with the figures of the techniques that are known in white and the
 * rest in gray, and has it sent.
 * HOW: The colours are a run of white ones and then gray ones, begun the sooner the fewer techniques are known.
 */
void BattleGfxLayoutTechWindow(void)
{
    u8 colours_from = (u8)(SWORDTECH_CELLS - swordtechs_known);

    for (unsigned figure = 0; figure < SWORDTECH_CELLS; figure++) {
        Cell *cell = &drawn_tech_scale[1][SWORDTECH_COLUMN + figure];

        cell->palette = tech_figure_colors[colours_from + figure];
        cell->priority = 1;
    }
    finish_window_send();
    place_hp_and_gauges(side_window_map);
    PLACE_BLOCK(drawn_tech_scale, side_window_map, COLUMN_WORDS, 0);
    BattleGfxSendWindowMap(side_window_map, PAGE_SIDE);
}

/* The row a side window's word is drawn from: level with the command the cursor is on, whose line is two rows. The word
   stands in the second row of its block. With the short form of the command window it has one place. */
static s8 side_word_row(void)
{
    return command_menu_short ? -1 : (s8)(2 * menu_cursors[open_menu_member].command - 1);
}

/*
 * @routine C1:48A1 BattleGfxLayoutDefendWindow
 * WHAT IT DOES: Puts the small window with the word Def. together: hit points, gauges and the word; and has it sent.
 */
void BattleGfxLayoutDefendWindow(void)
{
    finish_window_send();
    place_hp_and_gauges(side_window_map);
    PLACE_BLOCK(drawn_word_defend, side_window_map, command_menu_short ? COLUMN_DEFEND_SHORT : COLUMN_DEFEND,
                side_word_row());
    BattleGfxSendWindowMap(side_window_map, PAGE_SIDE);
}

/*
 * @routine C1:48C8 BattleGfxLayoutRowWindow
 * WHAT IT DOES: The same for the word Row.
 */
void BattleGfxLayoutRowWindow(void)
{
    finish_window_send();
    place_hp_and_gauges(side_window_map);
    PLACE_BLOCK(drawn_word_row, side_window_map, command_menu_short ? COLUMN_ROW_SHORT : COLUMN_ROW, side_word_row());
    BattleGfxSendWindowMap(side_window_map, PAGE_SIDE);
}

/* The window with the members' conditions, for the choice of whom an item or a spell is for. */
void window_conditions_layout(void)
{
    finish_window_send();
    BattleGfxClearNameRows(&side_window_map[0][COLUMN_WORDS]);
    BattleGfxDrawConditions();
    PLACE_BLOCK(drawn_conditions, side_window_map, COLUMN_WORDS, 0);
    place_party_names(side_window_map);
    place_hp_and_gauges(side_window_map);
    BattleGfxSendWindowMap(side_window_map, PAGE_SIDE);
}

/*
 * @routine C1:48EF BattleGfxResetSideMap
 * WHAT IT DOES: Makes the side windows' map like the main window's again.
 */
void BattleGfxResetSideMap(void)
{
    for (unsigned row = 0; row < SIDE_MAP_ROWS; row++) {
        for (unsigned column = 0; column < SCREEN_COLUMNS; column++) {
            side_window_map[row][column] = party_window_map[row][column];
        }
    }
}

/*
 * @routine C1:4EBF BattleGfxSetMenuColorMath
 * WHAT IT DOES: Sets which layers are darkened in the windows' rows of the screen.
 */
void BattleGfxSetMenuColorMath(u8 layers)
{
    enum { WINDOW_LINES_END = BATTLE_PICTURE_LINES + 72 };

    for (unsigned line = BATTLE_PICTURE_LINES; line < WINDOW_LINES_END; line++) {
        line_blend[line].layers = layers;
        line_blend[line].subtract = true;
        line_blend[line].half = false;
    }
}

void window_layout_start(void)
{
    BattleGfxClearPartyMap();
    BattleGfxResetSideMap();
}
