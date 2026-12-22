/* mode7_tiles.c: ordinary tiles as those that mode 7 shows. */
#include "btlgfx/btlgfx_enemies.h"

/*
 * @routine C2:C027 BattleGfxTilesForMode7
 * WHAT IT DOES: Puts tiles of 16 colours among the turned layer's, from its first one on.
 * HOW: A dot that is not see-through gets one of the 16 colours that the layer's animations have.
 */
void BattleGfxTilesForMode7(const Tile *tiles, u8 count)
{
    for (u8 n = 0; n < count; n++) {
        Tile *to = tile_at(&battle_plane_tiles, n);

        for (unsigned row = 0; row < 8; row++) {
            for (unsigned dot = 0; dot < 8; dot++) {
                u8 colour = tiles[n].dots[row][dot];

                to->dots[row][dot] = colour != 0 ? (u8)(COLOURS_LAYER + colour) : 0;
            }
        }
    }
    tiles_changed(&battle_plane_tiles, 0, count);
}
