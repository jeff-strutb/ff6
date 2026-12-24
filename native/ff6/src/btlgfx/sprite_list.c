/* sprite_list.c: the sprites of a frame: taken by who draws, cut off at the windows, shown. */
#include "btlgfx/btlgfx_party.h"

/* Behind the 512 tiles that are filled in there is room for copies of the pictures that are cut off, 16 tiles to a row:
   16 large ones and 64 small ones. */
enum {
    CUT_LARGE_TILES = 512, CUT_LARGE_PLACES = 16, CUT_LARGE_IN_ROW = 4,
    CUT_SMALL_TILES = 768, CUT_SMALL_PLACES = 64, CUT_SMALL_IN_ROW = 8,
    TILES_IN_ROW = 16
};
enum { SIDE_SPRITES = 672 };            /* the ghost train from end to end */

Sprite battle_sprites[SPRITES];
static Sprite spare_sprites[SPRITES];   /* for those who come when all places are taken */
static u8 next_place;                   /* $71 */
static Sprite side_sprites[SIDE_SPRITES], side_sprites_shown[SIDE_SPRITES];
static u16 side_sprite_count;           /* taken in this frame */
static u8 large_cut, small_cut;         /* places used in this frame */

/*
 * @routine C1:07A3 BattleGfxClearSprites
 * WHAT IT DOES: Takes the figures and effects of the last frame away before the next ones are drawn. The hands stay.
 */
void battle_sprites_clear(void)
{
    for (u8 place = SPRITES_FRAME; place < SPRITES_FRAME_END; place++) {
        battle_sprites[place] = (Sprite){ 0 };
    }
    next_place = SPRITES_FRAME;
    side_sprite_count = 0;
}

Sprite *battle_side_sprite_take(void)
{
    return side_sprite_count < SIDE_SPRITES ? &side_sprites[side_sprite_count++] : NULL;
}

Sprite *battle_sprites_take(u8 count)
{
    Sprite *taken = &battle_sprites[next_place];

    if (next_place + count > SPRITES_FRAME_END) {
        return spare_sprites;
    }
    next_place += count;
    return taken;
}

/* The tile `across` and `down` from a sprite's first one. */
static u16 tile_of_sprite(u16 first, u8 across, u8 down)
{
    return (u16)((first & ~0xFFu) | ((first + down * TILES_IN_ROW) & 0xF0) | ((first + across) & 0x0F));
}

/* Gives the sprite a copy of its picture of which only the rows above the windows are left. False when no room is
   left. */
static bool cut_picture(Sprite *sprite, u8 size, u8 rows)
{
    u8 tiles = size / 8;
    u16 to;

    if (sprite->large) {
        if (large_cut == CUT_LARGE_PLACES) {
            return false;
        }
        to = CUT_LARGE_TILES + large_cut / CUT_LARGE_IN_ROW * 4 * TILES_IN_ROW + large_cut % CUT_LARGE_IN_ROW * 4;
        large_cut++;
    } else {
        if (small_cut == CUT_SMALL_PLACES) {
            return false;
        }
        to = CUT_SMALL_TILES + small_cut / CUT_SMALL_IN_ROW * 2 * TILES_IN_ROW + small_cut % CUT_SMALL_IN_ROW * 2;
        small_cut++;
    }
    for (u8 down = 0; down < tiles; down++) {
        for (u8 across = 0; across < tiles; across++) {
            Tile tile = *tile_at(&battle_sprite_tiles, tile_of_sprite(sprite->tile, across, down));

            for (u8 line = 0; line < 8; line++) {
                u8 row = down * 8 + line;

                if ((sprite->vflip ? size - 1 - row : row) >= rows) {
                    for (u8 dot = 0; dot < 8; dot++) {
                        tile.dots[line][dot] = 0;
                    }
                }
            }
            tiles_write(&battle_sprite_tiles, to + down * TILES_IN_ROW + across, &tile, 1);
        }
    }
    sprite->tile = to;
    return true;
}

/*
 * Shows the sprites that were staged, none but the menus' hands in the windows' rows. What lies across the windows'
 * upper edge is drawn from a copy without its lower rows. In a tall picture the windows are further down, and the hands
 * with them (wide_layers_stand).
 */
void battle_sprites_show(void)
{
    int windows = BATTLE_PICTURE_LINES + picture.lowered_by;

    large_cut = 0;
    small_cut = 0;
    for (u8 place = 0; place < SPRITES; place++) {
        Sprite sprite = battle_sprites[place];
        u8 size = sprite.large ? picture.sprite_large : picture.sprite_small;

        if (sprite.shown && place < SPRITES_MENU_HANDS && sprite.y + size > windows) {
            sprite.shown = sprite.y < windows && cut_picture(&sprite, size, (u8)(windows - sprite.y));
        }
        if (place >= SPRITES_MENU_HANDS) {
            sprite.y = (s16)(sprite.y + picture.lowered_by);
        }
        picture.sprites[place] = sprite;
    }
    picture.side_sprites = side_sprites_shown;
    picture.side_sprite_count = 0;
    for (u16 n = 0; n < side_sprite_count; n++) {
        Sprite sprite = side_sprites[n];

        if (sprite.y + picture.sprite_small <= windows
            || (sprite.y < windows && cut_picture(&sprite, picture.sprite_small, (u8)(windows - sprite.y)))) {
            side_sprites_shown[picture.side_sprite_count++] = sprite;
        }
    }
}

void sprite_list_start(void)
{
    for (u8 place = 0; place < SPRITES; place++) {
        battle_sprites[place] = (Sprite){ 0 };
        spare_sprites[place] = (Sprite){ 0 };
    }
    next_place = SPRITES_FRAME;
    side_sprite_count = 0;
    large_cut = 0;
    small_cut = 0;
}
