/* menu_shops_tables.c: the tables of menu_shops_tables.h, bound to their sections. */
#include "data/menu_shops_tables.h"
#include "menu/menu_shops.h"

const ShopRecord *shop_records;
const ColosseumMatch *colosseum_matches;
const Tile *arena_tiles;
const Cell *arena_map;
const u16 *arena_colours;
const RivalPicture *rival_pictures;
const Tile *rival_tiles;
const u8 *name_letters;
MenuTexts shops_texts;
MenuPictures shops_pictures;

void data_bind_menu_shops(void)
{
    DATA_BIND(shop_records, "shop_records", SHOPS);
    DATA_BIND(colosseum_matches, "colosseum_matches", ITEMS_TO_BET);
    DATA_BIND(arena_tiles, "arena_tiles", ARENA_TILES);
    DATA_BIND(arena_map, "arena_map", ARENA_COLUMNS * ARENA_ROWS);
    DATA_BIND(arena_colours, "arena_colours", ARENA_COLOURS);
    DATA_BIND(rival_pictures, "rival_pictures", RIVALS);
    DATA_BIND(rival_tiles, "rival_tiles", 0);
    DATA_BIND(name_letters, "name_letters", NAME_TABLE_COLUMNS * NAME_TABLE_ROWS);
    menu_texts_bind(&shops_texts, "shops_texts", SHOPS_TEXTS);
    menu_pictures_bind(&shops_pictures, "shops_pictures", SHOPS_PICTURES);
}
