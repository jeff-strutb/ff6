/* character_graphics.c: the characters in the menu: the portrait of one who is named, and the figures as on the map. */
#include "data/field_objects_tables.h"
#include "data/menu_core_tables.h"
#include "menu/menu_core.h"

/*
 * @routine C3:6771 MenuNamePortraitTiles
 * WHAT IT DOES: Loads the portrait of the character being named, in the place of the first party member's.
 */
void MenuNamePortraitTiles(void)
{
    MenuSendPortrait(0, portrait_of_looks[menu_member->sprite]);
}

/*
 * @routine C3:678C MenuNamePortraitColours
 * WHAT IT DOES: Takes the colours for the portrait of the character being named.
 */
void MenuNamePortraitColours(void)
{
    MenuPaletteCopy(&picture.colours[COLOURS_PORTRAITS], portrait_palettes[portrait_of_looks[menu_member->sprite]]);
}

/*
 * @routine C3:6CE9 MenuLoadFigures
 * @routine C3:6D44 MenuSendTwoTiles
 * @routine C3:6D67 MenuClearTwoTiles
 * WHAT IT DOES: Loads one standing picture of each of 22 map figures, as two sprites of 16 dots: head and body in the
 * first, the feet in the upper half of the second, which is beside it in the tiles.
 */
void MenuLoadFigures(void)
{
    enum { TILE_ROW = 16 };

    for (unsigned i = 0; i < MENU_FIGURES; i++) {
        const MenuFigureTiles *figure = &menu_figures[i];

        tiles_write(&menu_sprites, figure->to, &object_tiles[figure->from[0]], 2);
        tiles_write(&menu_sprites, figure->to + TILE_ROW, &object_tiles[figure->from[1]], 2);
        tiles_write(&menu_sprites, figure->to + 2u, &object_tiles[figure->from[2]], 2);
        tiles_clear(&menu_sprites, figure->to + TILE_ROW + 2u, 2);
    }
}

/*
 * @routine C3:6D79 MenuLoadShopFigures
 * @routine C3:6DF8 MenuSendTile
 * WHAT IT DOES: Loads the map figures for a shop: 32 tiles to each pair of characters.
 */
void MenuLoadShopFigures(void)
{
    for (unsigned i = 0; i < SHOP_FIGURE_PAIRS * SHOP_FIGURE_TILES; i++) {
        if (menu_shop_figures[i] == SHOP_NO_TILE) {
            tiles_clear(&menu_sprites, SPRITES_FIGURES + i, 1);
        } else {
            tiles_write(&menu_sprites, SPRITES_FIGURES + i, &object_tiles[menu_shop_figures[i]], 1);
        }
    }
}
