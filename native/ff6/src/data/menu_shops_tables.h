/*
 * menu_shops_tables.h: what the shops sell, what the colosseum pays, its
 * arena and monsters, and the letters, texts and sprites of the screens of
 * menu/menu_shops.h; made by tools/convert/menu_shops.py.
 */
#ifndef FF6_MENU_SHOPS_TABLES_H
#define FF6_MENU_SHOPS_TABLES_H

#include "data/data.h"
#include "video/picture.h"

/* ---- the shops ---- */

enum { SHOPS = 128, SHOP_GOODS = 8 };
typedef enum ShopPriceRule {
    PRICE_SAME, PRICE_HALF_MORE, PRICE_DOUBLE, PRICE_HALF, PRICE_KIND_TO_WOMEN, PRICE_KIND_TO_MEN, PRICE_FOR_EDGAR
} ShopPriceRule;
typedef struct ShopRecord {
    u8 kind;                            /* what it says it sells: SHOPS_TEXT_KINDS and so many on, from 1; 0 nothing */
    u8 price_rule;                      /* ShopPriceRule */
    u8 goods[SHOP_GOODS];               /* items; NOTHING behind the last */
} ShopRecord;
_Static_assert(sizeof(ShopRecord) == 10, "ShopRecord");
extern const ShopRecord *shop_records;  /* SHOPS */

/* ---- the colosseum ---- */

/* What comes of betting an item. */
typedef struct ColosseumMatch {
    u16 rival;                          /* the monster */
    u16 prize;                          /* the item */
    bool prize_secret;                  /* shown as question marks */
    u8 unused[3];
} ColosseumMatch;
_Static_assert(sizeof(ColosseumMatch) == 8, "ColosseumMatch");
enum { ITEMS_TO_BET = 271 };
extern const ColosseumMatch *colosseum_matches;     /* by the item bet */

enum { ARENA_TILES = 256, ARENA_COLUMNS = 32, ARENA_ROWS = 22, ARENA_COLOURS = 48 };
extern const Tile *arena_tiles;
extern const Cell *arena_map;           /* row by row; tiles as they lie in menu_windows */
extern const u16 *arena_colours;        /* from COLOURS_WINDOWS on */

/* How the rivals look. Only the tiles with something in them are there, row by row from the top. */
typedef enum MonsterStand {
    MONSTER_FLOATS, MONSTER_STANDS, MONSTER_ROW_HIGHER, MONSTER_ROW_LOWER, MONSTER_THREE_ROWS_HIGHER
} MonsterStand;
enum { RIVALS = 262, MONSTER_SIDE = 16, MONSTER_COLOURS = 16 };
typedef struct RivalPicture {
    u32 first_tile;                     /* in rival_tiles */
    u8 side;                            /* tiles across and down, 8 or 16; 0: no match leads to this monster */
    u8 stand;                           /* MonsterStand */
    u16 rows[MONSTER_SIDE];             /* a bit for each tile that is there, bit 0 the leftmost */
    u16 colours[MONSTER_COLOURS];
} RivalPicture;
_Static_assert(sizeof(RivalPicture) == 72, "RivalPicture");
extern const RivalPicture *rival_pictures;      /* by the monster's number */
extern const Tile *rival_tiles;         /* any number */

/* ---- names ---- */

/* The letters a name may be made of, ten to a row. The second page that there is in Japanese begins at 100. */
enum { NAME_TABLE_COLUMNS = 10 };
#define NAME_TABLE_ROWS VER(7, 20)
extern const u8 *name_letters;

/* ---- the texts, each at its place ---- */

typedef enum ShopsText {
    SHOPS_TEXT_WEAPON, SHOPS_TEXT_ARMOUR, SHOPS_TEXT_ITEM, SHOPS_TEXT_RELICS, SHOPS_TEXT_VENDOR,    /* kinds 1 to 5 */
    SHOPS_TEXT_GP, SHOPS_TEXT_GP_OF_SUM, SHOPS_TEXT_CHOICE, SHOPS_TEXT_HELLO, SHOPS_TEXT_WHAT_TO_SELL,
    SHOPS_TEXT_HELP_YOURSELF, SHOPS_TEXT_HOW_MANY_TO_BUY, SHOPS_TEXT_HOW_MANY_TO_SELL, SHOPS_TEXT_BYE,
    SHOPS_TEXT_ONE_IS_PLENTY, SHOPS_TEXT_NEED_MONEY, SHOPS_TEXT_TOO_MANY,
    SHOPS_TEXT_OWNED, SHOPS_TEXT_WORN, SHOPS_TEXT_ATTACK, SHOPS_TEXT_DEFENCE, SHOPS_TEXT_STRENGTH_MARK,
    SHOPS_TEXT_COLOSSEUM, SHOPS_TEXT_CHOOSE_BET, SHOPS_TEXT_CHOOSE_FIGHTER, SHOPS_TEXT_NO_FIGHTER,
    SHOPS_TEXT_SECRET_PRIZE,
    SHOPS_TEXT_ARRANGE,
    SHOPS_TEXT_SAVE, SHOPS_TEXT_NEW_GAME,
    SHOPS_TEXT_SAVED_EMPTY,             /* one for each saved game, as those that follow */
    SHOPS_TEXT_SAVED_TIME = SHOPS_TEXT_SAVED_EMPTY + 3,
    SHOPS_TEXT_SAVED_COLON = SHOPS_TEXT_SAVED_TIME + 3,
    SHOPS_TEXT_SAVED_LEVEL = SHOPS_TEXT_SAVED_COLON + 3,
    SHOPS_TEXT_SAVED_STROKE = SHOPS_TEXT_SAVED_LEVEL + 3,
    SHOPS_TEXT_ASK_NAME = SHOPS_TEXT_SAVED_STROKE + 3       /* English */
} ShopsText;
#define SHOPS_TEXTS (SHOPS_TEXT_ASK_NAME + VER(1, 0))

/* ---- the lists of pictures ---- */

enum { WALKING_FIGURES = 23, FIGURE_CLOAKED = 0x0E, FIGURE_IMP = 0x0F, FIGURE_CLOAKED_OTHER = 0x16 };
typedef enum ShopsPictures {
    SHOPS_PICTURES_FIGURES,             /* by a character's pictures, those of the map: they stand */
    SHOPS_PICTURES_MOVING = SHOPS_PICTURES_FIGURES + WALKING_FIGURES,       /* and of the first 14 they move */
    SHOPS_PICTURES_PARTY = SHOPS_PICTURES_MOVING + 14,                      /* the mark over who is in the party */
    SHOPS_PICTURES_WEARS_IT, SHOPS_PICTURES_BETTER, SHOPS_PICTURES_WORSE, SHOPS_PICTURES_SAME,
    SHOPS_PICTURES_VERSUS,
    SHOPS_PICTURES_CARET,
    SHOPS_PICTURES_FIRST_PAGE, SHOPS_PICTURES_SECOND_PAGE,                  /* Japanese: marks of the pages */
} ShopsPictures;
#define SHOPS_PICTURES VER(SHOPS_PICTURES_FIRST_PAGE, SHOPS_PICTURES_SECOND_PAGE + 1)

#endif
