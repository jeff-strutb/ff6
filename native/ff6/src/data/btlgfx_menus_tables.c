/* btlgfx_menus_tables.c: the sections of btlgfx_menus_tables.h. */
#include "data/btlgfx_menus_tables.h"

const u8 (*esper_names)[8];
const u8 (*dance_names)[VER(12, 8)];
const u8 (*monster_names)[VER(10, 8)];
const u8 *spell_row_text;
const u8 *lore_row_text;
const u8 *magitek_row_text;
const u8 *dance_row_text;
const u8 *rage_row_text;
const u8 *item_row_text;
const u8 *item_pair_row_text;
const u8 *esper_row_text;
const u8 (*menu_step_lists)[4];
const MenuHandPlace *control_hand_places;
const MenuHandPlace *command_hand_places;
const MenuHandPlace *cross_hand_places;
const u8 *spell_hand_columns;
const u8 *hand_menu_columns;
const u8 *tools_hand_columns;
const u8 *item_menu_columns;
const u8 *rage_hand_columns;
const u8 *dance_hand_columns;
const u8 *lore_hand_columns;
const u8 *list_hand_rows;
const u8 *magitek_targeting;
const u8 *magitek_attacks_full;
const u8 *magitek_attacks_short;
const u8 (*slot_reels)[REEL_SYMBOLS];
const Cell *slot_picture_cells;
const u8 *slot_luck_masks;
const Cell (*label_cells)[7];
const u8 (*gauge_tiles)[4];
const u8 *tech_figure_colors;
const Tile *small_letters;

void data_bind_btlgfx_menus(void)
{
    DATA_BIND(esper_names, "esper_names", ESPER_NAMES);
    DATA_BIND(dance_names, "dance_names", DANCE_NAMES);
    DATA_BIND(monster_names, "monster_names", MONSTER_NAMES);
    DATA_BIND(spell_row_text, "spell_row_text", ROW_CODES);
    DATA_BIND(lore_row_text, "lore_row_text", ROW_CODES);
    DATA_BIND(magitek_row_text, "magitek_row_text", ROW_CODES);
    DATA_BIND(dance_row_text, "dance_row_text", ROW_CODES);
    DATA_BIND(rage_row_text, "rage_row_text", ROW_CODES);
    DATA_BIND(item_row_text, "item_row_text", ROW_CODES);
    DATA_BIND(item_pair_row_text, "item_pair_row_text", ROW_CODES);
    DATA_BIND(esper_row_text, "esper_row_text", ROW_CODES);
    DATA_BIND(menu_step_lists, "menu_step_lists", MENU_STEP_LISTS);
    DATA_BIND(control_hand_places, "control_hand_places", 4);
    DATA_BIND(command_hand_places, "command_hand_places", 4);
    DATA_BIND(cross_hand_places, "cross_hand_places", 4);
    DATA_BIND(spell_hand_columns, "spell_hand_columns", 3);
    DATA_BIND(hand_menu_columns, "hand_menu_columns", 2);
    DATA_BIND(tools_hand_columns, "tools_hand_columns", 2);
    DATA_BIND(item_menu_columns, "item_menu_columns", 2);
    DATA_BIND(rage_hand_columns, "rage_hand_columns", 2);
    DATA_BIND(dance_hand_columns, "dance_hand_columns", 2);
    DATA_BIND(lore_hand_columns, "lore_hand_columns", 2);
    DATA_BIND(list_hand_rows, "list_hand_rows", 4);
    DATA_BIND(magitek_targeting, "magitek_targeting", MAGITEK_ATTACKS);
    DATA_BIND(magitek_attacks_full, "magitek_attacks_full", MAGITEK_ATTACKS);
    DATA_BIND(magitek_attacks_short, "magitek_attacks_short", MAGITEK_ATTACKS);
    DATA_BIND(slot_reels, "slot_reels", REELS);
    DATA_BIND(slot_picture_cells, "slot_picture_cells", SLOT_SYMBOLS);
    DATA_BIND(slot_luck_masks, "slot_luck_masks", SLOT_SYMBOLS);
    DATA_BIND(label_cells, "label_cells", LABEL_ROWS);
    DATA_BIND(gauge_tiles, "gauge_tiles", GAUGE_FILLINGS);
    DATA_BIND(tech_figure_colors, "tech_figure_colors", TECH_FIGURE_COLOURS);
    DATA_BIND(small_letters, "small_letters", SMALL_LETTERS);
}
