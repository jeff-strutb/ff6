/* The monster on the colosseum's screen: its tiles, its place on the ground and its colours. */
#include <string.h>

#include "menu/menu_shops.h"

enum { MONSTER_TILE = 1, MONSTER_PALETTE = 3 };        /* tile 0 stays empty */

/*
 * @routine C3:AF46 MenuMonsterSend
 * @routine C3:B15A MenuMonsterColours
 * WHAT IT DOES: Finds the match for the item bet and brings in the monster's tiles and colours.
 */
void MenuMonsterSend(void)
{
    const RivalPicture *monster;
    unsigned row, tiles = 0;
    u16 left;

    MenuColosseumMatch();
    monster = &rival_pictures[colosseum.rival];
    for (row = 0; row < monster->side; row++) {
        for (left = monster->rows[row]; left != 0; left >>= 1) {
            tiles += left & 1;
        }
    }
    tiles_write(&menu_letters_1, MONSTER_TILE, &rival_tiles[monster->first_tile], tiles);
    memcpy(&picture.colours[MONSTER_PALETTE * MONSTER_COLOURS], monster->colours, sizeof monster->colours);
}

/* The rows of its square that are empty at the bottom. */
static int empty_rows(const RivalPicture *monster)
{
    int rows = 0;

    while (rows < monster->side && monster->rows[monster->side - 1 - rows] == 0) {
        rows++;
    }
    return rows;
}

/* The columns that are empty at the right. Of a large picture only the right half counts. */
static int empty_columns(const RivalPicture *monster)
{
    enum { COUNTED = 8 };
    int columns = 0;
    u16 filled = 0;
    unsigned row;

    for (row = 0; row < monster->side; row++) {
        filled |= monster->rows[row];
    }
    while (columns < COUNTED && !(filled >> (monster->side - 1 - columns) & 1)) {
        columns++;
    }
    return columns;
}

/*
 * @routine C3:B033 MenuMonsterPlace
 * @routine C3:B0D3 MenuMonsterFloats
 * @routine C3:B0E2 MenuMonsterRowHigher
 * @routine C3:B0EA MenuMonsterRowLower
 * @routine C3:B0EE MenuMonsterThreeRowsHigher
 * @routine C3:B0F8 MenuMonsterStands
 * WHAT IT DOES: Works out where the monster's picture goes, so that it stands on the ground and in the middle; some
 * float, or stand higher or lower.
 */
static void MenuMonsterPlace(const RivalPicture *monster, int *x, int *y)
{
    enum { SMALL_X = 4, SMALL_Y = 8, FLOATS_ABOVE = 3 };
    bool small = monster->side < MONSTER_SIDE;
    int down = empty_rows(monster);

    *x = (small ? SMALL_X : 0) + empty_columns(monster) / 2;
    *y = small ? SMALL_Y : 0;
    switch (monster->stand) {
    case MONSTER_FLOATS:
        *y = *y > FLOATS_ABOVE ? *y - FLOATS_ABOVE : 0;
        return;
    case MONSTER_ROW_HIGHER:
        down -= 1;
        break;
    case MONSTER_ROW_LOWER:
        down += 1;
        break;
    case MONSTER_THREE_ROWS_HIGHER:
        down -= 3;
        break;
    default:
        break;
    }
    if (down > 0) {
        *y += down;
    }
}

/*
 * @routine C3:AF00 MenuMonsterMap
 * WHAT IT DOES: Lays the monster's tiles into the first layer.
 */
void MenuMonsterMap(void)
{
    const RivalPicture *monster = &rival_pictures[colosseum.rival];
    u16 tile = MONSTER_TILE;
    int x, y;
    unsigned row, column;

    MenuMonsterPlace(monster, &x, &y);
    for (row = 0; row < monster->side; row++) {
        for (column = 0; column < monster->side; column++) {
            if (monster->rows[row] >> column & 1) {
                map_put(&menu_maps[LAYER_1], (u32)x + column, (u32)y + row,
                        (Cell){ .tile = tile, .palette = MONSTER_PALETTE, .priority = 1 });
                tile++;
            }
        }
    }
}
