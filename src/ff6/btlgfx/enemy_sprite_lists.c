/* The enemies' sprites laid out ahead of the battle, for all four ways they can be mirrored. */
#include "ff6.h"

enum {
    ENEMIES = 6,
    SPRITES = 17,              /* the most to an enemy, the end mark's place counted */
    LIST_BYTES = SPRITES * 4,  /* one enemy's list */
    LISTS_BYTES = ENEMIES * LIST_BYTES,
    LIST_END = 0xFF
};

/*
 * Turns one place of every sprite over against the enemy's size: `size` is the enemies'
 * widths or heights in 8 dots, two bytes apart, `from` the place in the first sprite of
 * the plain lists, and `to` and `to_both` where it goes in the lists mirrored that way and
 * mirrored both ways. $12 counts the sprites of an enemy, $14 the enemies.
 */
static void mirror_places(u32 size, u32 from, u32 to, u32 to_both)
{
    wr8(display_scratch_3, 0);
    wr8(display_scratch_2, 1);
    for (u16 i = rd16(zero_word); i != LISTS_BYTES; i += 4) {
        u8 place;

        if (dec8(display_scratch_2) == 0) {
            u8 enemy;

            wr8(display_scratch_2, SPRITES);
            enemy = rd8(display_scratch_3);
            wr8(display_scratch_1, (u8)(rd8(size + (u8)(enemy << 1)) << 3));
            inc8(display_scratch_3);
        }
        place = rd8(from + i);
        if (place != LIST_END) {
            place = (u8)(-place - 0x20);
            place += rd8(display_scratch_1);
        }
        wr8(to + i, place);
        wr8(to_both + i, place);
    }
}

/*
 * @routine C1:3E6F BattleGfxBuildEnemySprites
 * WHAT IT DOES: Makes the lists of 32 dot sprites that draw the six enemies: plain,
 * mirrored across, mirrored down and both.
 * HOW: The enemies' layout in video memory, $2000, picks six streams from the table at
 * C2:C4A4: where the enemy's picture begins, then numbers of 32 dot blocks up to one with
 * bit 7 set. A block's four bytes at C2:B9E7 are its place, tile and attributes. The
 * plain lists at $8259 are copied to the other three, whose places are then turned over
 * by each enemy's width and height at $812F. Last, the sprites of each enemy are counted
 * into $88B9. The lists should first be filled with $FF, but a TDC straight after the
 * value is loaded makes it 0; the end marks save it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBuildEnemySprites(void)
{
    enum { POINTERS_BYTES = ENEMIES * 2 };
    u16 layout, list;
    u8 v;

    for (u16 i = 0; i != LISTS_BYTES; i++) {
        wr8(enemy_sprites_plain + i, 0);
        wr8(enemy_sprites_mirrored + i, 0);
        wr8(enemy_sprites_upturned + i, 0);
        wr8(enemy_sprites_both + i, 0);
    }

    wr8(display_scratch_10, rd8(formation_layout));
    wr8(display_scratch_11, POINTERS_BYTES);
    layout = BattleGfxMultiplyBytes();
    layout = W(HI(layout), rd8(display_scratch_12));
    wr8(display_scratch_1, rd8(enemy_block_streams + layout));
    wr8(display_scratch_1 + 1, rd8(enemy_block_streams + 1 + layout));
    wr8(display_scratch_2, BANK(enemy_block_streams));
    wr16(display_scratch_3, PTR(enemy_sprites_plain));
    wr8(display_scratch_4, ENEMIES);
    do {
        u16 to;

        wr16(display_scratch_5, rd16(rd24(display_scratch_1))); /* the picture's corner: across, down */
        inc16(display_scratch_1);
        inc16(display_scratch_1);
        to = rd16(zero_word);
        for (;;) {
            u16 block;

            v = rd8(rd24(display_scratch_1));
            if ((v & 0x80) != 0) {
                break;
            }
            block = (u8)(v << 2);
            v = rd8(enemy_blocks + block);
            v -= rd8(display_scratch_5);
            wr8(AT(0x7E, rd16(display_scratch_3)) + to, v);
            to++;
            v = rd8(enemy_blocks + 1 + block);
            v -= rd8(display_scratch_5 + 1);
            wr8(AT(0x7E, rd16(display_scratch_3)) + to, v);
            to++;
            v = rd8(enemy_blocks + 2 + block);
            wr8(AT(0x7E, rd16(display_scratch_3)) + to, v);
            to++;
            v = rd8(enemy_blocks + 3 + block);
            wr8(AT(0x7E, rd16(display_scratch_3)) + to, v);
            to++;
            inc16(display_scratch_1);
        }
        wr8(AT(0x7E, rd16(display_scratch_3)) + to, v);
        inc16(display_scratch_1);
        wr16(display_scratch_3, rd16(display_scratch_3) + LIST_BYTES);
    } while (dec8(display_scratch_4) != 0);

    for (u16 i = rd16(zero_word); i != LISTS_BYTES; i++) {
        v = rd8(enemy_sprites_plain + i);
        wr8(enemy_sprites_mirrored + i, v);
        wr8(enemy_sprites_upturned + i, v);
        wr8(enemy_sprites_both + i, v);
    }
    mirror_places(enemy_size_tiles, enemy_sprites_plain, enemy_sprites_mirrored, enemy_sprites_both);
    mirror_places(enemy_size_tiles + 1, enemy_sprites_plain + 1, enemy_sprites_upturned + 1, enemy_sprites_both + 1);

    for (u16 enemy = 0; enemy != ENEMIES; enemy++) {
        list = (u16)(enemy * 2);
        wr8(display_scratch_1, rd8(enemy_sprite_layouts + list));
        wr8(display_scratch_1 + 1, rd8(enemy_sprite_layouts + 1 + list));
        wr8(display_scratch_2, SPRITES);
        wr8(enemy_sprite_count + enemy, 0);
        do {
            if (rd8(AT(0x7E, rd16(display_scratch_1))) == LIST_END) {
                break;
            }
            inc8(enemy_sprite_count + enemy);
            wr16(display_scratch_1, rd16(display_scratch_1) + 4);
        } while (dec8(display_scratch_2) != 0);
    }
}
