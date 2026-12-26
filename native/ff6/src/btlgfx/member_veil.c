/* member_veil.c: Kefka as only the player sees him in the battle with General Leo: half see-through, behind the shadow
 * that the General is fighting. When it falls he fades away, and the original's scene brings him in.
 *
 * Every other dot of his figure is left out, in the next frame the others: together that is half of him and half of
 * the ground. While he fades fewer and fewer are left.
 */
#include "battle/kefkas_side.h"
#include "btlgfx/btlgfx_party.h"

enum { DOTS_EACH_WAY = 4, STEPS = DOTS_EACH_WAY * DOTS_EACH_WAY, HALF = STEPS / 2, FRAMES_A_STEP = 4 };
enum { VEIL_TILES = 1024, TILES_IN_ROW = 16, TILES_WIDE = 2, SPRITES_OF_HIS = 2 };      /* where enemy_beside.c has tiles for
                                                                                           two enemies who are never here */

/* Which of sixteen dots are left with so many steps: those with less than that. */
static const u8 order[DOTS_EACH_WAY][DOTS_EACH_WAY] = {
    { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
};

static u8 frames_left;

void member_veil_start(void)
{
    frames_left = HALF * FRAMES_A_STEP;
}

static Tile thinned(Tile tile, u8 left, bool other_half)
{
    for (u8 line = 0; line < 8; line++) {
        for (u8 dot = 0; dot < 8; dot++) {
            u8 place = order[line % DOTS_EACH_WAY][dot % DOTS_EACH_WAY];

            if ((place + (other_half ? HALF : 0)) % STEPS >= left) {
                tile.dots[line][dot] = 0;
            }
        }
    }
    return tile;
}

void BattleGfxVeilMember(Sprite *sprites)
{
    u8 left;

    if (BattleShadowIsDown() && frames_left > 0) {
        frames_left--;
    }
    left = (u8)((frames_left + FRAMES_A_STEP - 1) / FRAMES_A_STEP);
    for (u8 n = 0; n < SPRITES_OF_HIS; n++) {
        for (u8 i = 0; i < TILES_WIDE * TILES_WIDE; i++) {
            u16 at = (u16)(i % TILES_WIDE + i / TILES_WIDE * TILES_IN_ROW);
            Tile tile = thinned(*tile_at(&battle_sprite_tiles, sprites[n].tile + at), left, (battle_frames & 1) != 0);

            tiles_write(&battle_sprite_tiles, (u32)(VEIL_TILES + n * TILES_WIDE + at), &tile, 1);
        }
        sprites[n].tile = (u16)(VEIL_TILES + n * TILES_WIDE);
    }
}
