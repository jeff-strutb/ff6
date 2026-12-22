/* menu_core_tables.c: the sections of menu_core_tables.h. */
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

const Tile (*portraits)[25];
const u16 (*portrait_palettes)[16];
const u8 *portrait_of_looks;
const MenuFigureTiles *menu_figures;
const u16 *menu_shop_figures;
const Tile *menu_letter_tiles;
const Tile *menu_plain_tiles;
const Tile *menu_sprite_tiles;
const u8 *menu_frame_tiles;
const u16 *menu_text_colours;
const u16 *menu_second_sprite_colours;
const u16 *menu_last_sprite_colours;
const u16 *menu_hand_colours;
const u8 *owned_word;
const HandLayout *menu_core_hand_layouts;
const HandPlace *menu_core_hand_places;
BlockSet menu_shading_sums;
BlockSet menu_shading_greys;
const LineRun *menu_status_lines;
const MaskRun *menu_mask_lines;
const HazeRun *ending_haze_lines;
#if JP
const TilesInRow *small_technique_tile_rows;
#endif
MenuPictures menu_core_pictures;

void data_bind_menu_core(void)
{
    DATA_BIND(portraits, "portraits", PORTRAITS);
    DATA_BIND(portrait_palettes, "portrait_palettes", PORTRAITS);
    DATA_BIND(portrait_of_looks, "portrait_of_looks", PORTRAIT_LOOKS);
    DATA_BIND(menu_figures, "menu_figures", MENU_FIGURES);
    DATA_BIND(menu_shop_figures, "menu_shop_figures", SHOP_FIGURE_PAIRS * SHOP_FIGURE_TILES);
    DATA_BIND(menu_letter_tiles, "menu_letter_tiles", MENU_LETTERS);
    DATA_BIND(menu_plain_tiles, "menu_plain_tiles", MENU_PLAIN_TILES);
    DATA_BIND(menu_sprite_tiles, "menu_sprite_tiles", MENU_SPRITE_TILES);
    DATA_BIND(menu_frame_tiles, "menu_frame_tiles", MENU_FRAME_TILES);
    DATA_BIND(menu_text_colours, "menu_text_colours", MENU_TEXT_COLOURS);
    DATA_BIND(menu_second_sprite_colours, "menu_second_sprite_colours", 16);
    DATA_BIND(menu_last_sprite_colours, "menu_last_sprite_colours", 4);
    DATA_BIND(menu_hand_colours, "menu_hand_colours", 4);
    DATA_BIND(owned_word, "owned_word", OWNED_LETTERS);
    DATA_BIND(menu_core_hand_layouts, "menu_core_hand_layouts", HAND_LAYOUTS);
    DATA_BIND(menu_core_hand_places, "menu_core_hand_places", HAND_PLACES);
    menu_shading_sums = data_blocks("menu_shading_sums", 3);
    menu_shading_greys = data_blocks("menu_shading_greys", 3);
    DATA_BIND(menu_status_lines, "menu_status_lines", 0);
    DATA_BIND(menu_mask_lines, "menu_mask_lines", 0);
    DATA_BIND(ending_haze_lines, "ending_haze_lines", 0);
#if JP
    DATA_BIND(small_technique_tile_rows, "small_technique_tile_rows", TECHNIQUE_TILE_ROWS);
#endif
    menu_pictures_bind(&menu_core_pictures, "menu_core_pictures", PICTURE_LISTS);
}
