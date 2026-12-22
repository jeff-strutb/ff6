/* animation_tiles.c: the tiles of an animation, put together from its list and sent. */
#include "btlgfx/btlgfx_anim_player.h"

enum { SPRITE_TILES = 128, WEAPON_TILES = 96, WEAPON_FIRST = 96, LAYER_1_TILES = 160, LAYER_3_TILES = 128 };

/* The tiles on their way. They stay as they are until all are sent. */
static Tile work[LAYER_1_TILES];

/* The first tiles of a list, each turned as the list says. */
static void take_tiles(u32 list, u16 count)
{
    for (u16 n = 0; n < count; n++) {
        const TileUse *use = &anim_tile_list[list + n];
        const Tile *from = &anim_tiles[use->tile];

        for (u8 row = 0; row < 8; row++) {
            const u8 *dots = from->dots[use->vflip ? 7 - row : row];

            for (u8 dot = 0; dot < 8; dot++) {
                work[n].dots[row][dot] = dots[use->hflip ? 7 - dot : dot];
            }
        }
    }
}

/* A list of tiles for layer 1 or the sprites. */
static Flow send_tiles(const AnimPictures *pictures, u16 first, u16 count)
{
    enum { START, SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        take_tiles(pictures->tiles, count);
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendTiles(first, work, count) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:A1AE BattleGfxSendSpriteTiles
 * @routine C1:A1EC BattleGfxSendAnimationTiles
 * @routine C1:A46D BattleGfxMirrorTileBytes
 * WHAT IT DOES: Sends the tiles of a spell's sprites.
 */
Flow BattleGfxSendSpriteTiles(const AnimPictures *pictures)
{
    return send_tiles(pictures, TILES_SPRITES + SPRITE_TILES_ANIMATION, SPRITE_TILES);
}

/*
 * @routine C1:A1BD BattleGfxSendWeaponTiles
 * WHAT IT DOES: Sends the tiles of a weapon's sprites.
 */
Flow BattleGfxSendWeaponTiles(const AnimPictures *pictures)
{
    return send_tiles(pictures, TILES_SPRITES + WEAPON_FIRST, WEAPON_TILES);
}

/*
 * @routine C1:A1DD BattleGfxSendLayer1Tiles
 * WHAT IT DOES: Sends the tiles of an animation on layer 1.
 */
Flow BattleGfxSendLayer1Tiles(const AnimPictures *pictures)
{
    return send_tiles(pictures, TILES_ANIMATION, LAYER_1_TILES);
}

/*
 * @routine C1:A1CC BattleGfxSendLayer3Tiles
 * @routine C1:A3C5 BattleGfxSendFourColourTiles
 * WHAT IT DOES: Sends the tiles of an animation on layer 3.
 */
Flow BattleGfxSendLayer3Tiles(const AnimPictures *pictures)
{
    enum { START, SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        take_tiles(pictures->layer_3_tiles, LAYER_3_TILES);
        step->at = SENDING;
        // fall through
    case SENDING:
        if (BattleGfxSendLetters(LETTERS_ANIMATION, work, LAYER_3_TILES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
