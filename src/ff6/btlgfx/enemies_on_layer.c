/* Drawing the enemies as part of a background layer, for effects that work on layers. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    ENEMY_TABLE = 12,       /* bytes of a table with two for each of six enemies */
    ROW_BYTES = 0x40,       /* a row of 32 tile words */
    COLUMNS = 0x20,
    ROWS = 0x13,
    MAP_BYTES = COLUMNS * ROWS * 2,
    MAP_VRAM = 0x0C00,
    TURNED = 0x4000,        /* a tile word's bit: mirrored left to right */
    PALETTE_BYTES = 0x20
};

/* Moves a byte in memory one bit right and tells whether the bit that fell out was set. */
static bool take_low_bit(u32 mask)
{
    u8 bits = rd8(mask);

    wr8(mask, bits >> 1);
    return bits & 1;
}

/*
 * @routine C1:1E3C BattleGfxFlaggedEnemies
 * WHAT IT DOES: Makes a mask of the enemies whose flag at $80F4 is set.
 * HOW: Bit 0 of each enemy's flag goes in at the top of $0024 and moves down, enemy 0
 * ending at bit 0.
 * WAITS: no.
 * Entry: nothing. Exit: the mask at $0024.
 */
void BattleGfxFlaggedEnemies(void)
{
    u16 i;
    u8 flag, mask = 0;

    wr8(display_scratch_11, 0);
    for (i = 0; i != ENEMY_TABLE; i += 2) {
        flag = rd8(enemy_facing + 1 + i);
        mask = (flag >> 1) | rd8(display_scratch_11);
        mask = (u8)(mask >> 1 | (flag & 1) << 7);
        wr8(display_scratch_11, mask);
    }
    wr8(display_scratch_11, mask >> 2);
}

/*
 * @routine C1:1E55 BattleGfxClearEnemyLayerFar
 * WHAT IT DOES: Empties the enemies' layer, for callers in other banks.
 * HOW: Calls C1:1E59.
 * WAITS: for frames, while the map is sent.
 * Entry: nothing. Exit: as C1:1F1A.
 */
u16 BattleGfxClearEnemyLayerFar(void)
{
    return BattleGfxClearEnemyLayer();
}

/*
 * @routine C1:1E59 BattleGfxClearEnemyLayer
 * WHAT IT DOES: Empties the layer the enemies may be drawn on, on the screen too.
 * HOW: Clears the drawn map and sends it.
 * WAITS: for frames, while the map is sent.
 * Entry: nothing. Exit: as C1:1F1A.
 */
u16 BattleGfxClearEnemyLayer(void)
{
    return BattleGfxSendEnemyLayer(BattleGfxClearLayerMap());
}

/*
 * @routine C1:1E5F BattleGfxDrawEnemiesOnLayerFar
 * WHAT IT DOES: Draws chosen enemies into the layer's map, for callers in other banks.
 * HOW: Calls C1:1E63.
 * WAITS: no.
 * Entry: a bit for each enemy wanted. Exit: as C1:1E89.
 */
u16 BattleGfxDrawEnemiesOnLayerFar(u8 wanted)
{
    return BattleGfxDrawEnemiesOnLayer(wanted);
}

/*
 * @routine C1:1E63 BattleGfxDrawEnemiesOnLayer
 * WHAT IT DOES: Draws chosen enemies into the map of a background layer, in work RAM only.
 * HOW: Sets the scrolling back, clears the map and leaves out the enemies that are not
 * there ($201E), not shown ($61AB) or masked by $E9E6. The Japanese version does the same
 * without the routine the American one runs on into, which there looks at $6191 as well.
 * WAITS: no.
 * Entry: a bit for each enemy wanted. Exit: as C1:1E89.
 */
u16 BattleGfxDrawEnemiesOnLayer(u8 wanted)
{
    BattleGfxFillScrollDown();
    (void)BattleGfxClearLayerMap();
#if JP
    wanted &= rd8(enemies_in_battle);
    wanted &= rd8(enemies_shown);
    wanted &= rd8(enemies_not_vanished);
    wr8(display_scratch_11, wanted);
    return BattleGfxDrawMaskOnLayer();
#else
    return BattleGfxDrawShownOnLayer(wanted);
#endif
}

/*
 * @routine C1:1E6D BattleGfxDrawFlaggedOnLayer
 * WHAT IT DOES: Draws the enemies whose flag at $80F4 is set into the layer's map.
 * HOW: As C1:1E63 with that mask, and $6191 has a say here in both versions.
 * WAITS: no.
 * Entry: nothing. Exit: as C1:1E89.
 */
u16 BattleGfxDrawFlaggedOnLayer(void)
{
    u8 wanted;

    BattleGfxFillScrollDown();
    (void)BattleGfxClearLayerMap();
    BattleGfxFlaggedEnemies();
    wanted = rd8(display_scratch_11);
    wanted &= rd8(VER(enemies_not_hidden, enemies_in_battle));
    return BattleGfxDrawShownOnLayer(wanted);
}

/*
 * @routine C1:1E7B BattleGfxDrawShownOnLayer
 * WHAT IT DOES: Leaves out the enemies that are not to be seen and draws the others.
 * HOW: The American version masks with $201E, $61AB and $E9E6, the Japanese one, which
 * comes here from C1:1E6D alone, with $61AB, $E9E6 and $6191.
 * WAITS: no.
 * Entry: a bit for each enemy wanted. Exit: as C1:1E89.
 */
u16 BattleGfxDrawShownOnLayer(u8 wanted)
{
    wanted &= rd8(VER(enemies_in_battle, enemies_shown));
    wanted &= rd8(VER(enemies_shown, enemies_not_vanished));
    wanted &= rd8(VER(enemies_not_vanished, enemies_not_hidden));
    wr8(display_scratch_11, wanted);
    return BattleGfxDrawMaskOnLayer();
}

/* Gives each enemy in the mask at $0022 a palette of the layer, the next one free. */
static void copy_enemy_palettes(void)
{
    u16 i, from, to;
    u8 slot;

    wr8(display_scratch_1, 0);
    for (i = 0; i != ENEMY_TABLE; i += 2) {
        if (take_low_bit(display_scratch_10)) {
            slot = rd8(display_scratch_1);
            wr8(enemy_layer_looks + i, slot);
            to = (u8)(slot << 5);
            from = (u8)(rd8(enemy_sprite_flags + i) >> 1 << 5);
            wr8(display_scratch_2, PALETTE_BYTES);
            do {
                wr8(layer_palettes + to, rd8(enemy_palettes + from));
                from++;
                to++;
            } while (dec8(display_scratch_2) != 0);
            inc8(display_scratch_1);
        }
    }
}

/*
 * @routine C1:1E89 BattleGfxDrawMaskOnLayer
 * WHAT IT DOES: Draws the enemies in a mask into the layer's map: palettes first, then
 * their tiles.
 * HOW: An enemy's 32 bytes of colours go from the sprites' copy at $7F00 to the layer's
 * palettes from 3 on, in the order they come. A tile word's high byte is that palette, the
 * enemy's priority bit at $8100 and tiles from $300 up; its first tile is byte 2 of its
 * sprite layout, whose address is in the table at C2:C474.
 * WAITS: no.
 * Entry: a bit for each enemy at $0024. Exit: 0.
 */
u16 BattleGfxDrawMaskOnLayer(void)
{
    u16 i, a = 0;
    u8 bits;

    wr8(display_scratch_10, rd8(display_scratch_11));
    copy_enemy_palettes();
    for (i = 0; i != ENEMY_TABLE; i += 2) {
        if (take_low_bit(display_scratch_11)) {
            wr8(display_scratch_3, rd8(enemy_left_x + i) >> 3);
            wr8(display_scratch_4, rd8(enemy_top_y + i) >> 3);
            wr8(display_scratch_1, rd8(enemy_size_tiles + i));
            wr8(display_scratch_2, rd8(enemy_size_tiles + 1 + i));
            bits = (u8)(rd8(enemy_layer_looks + i) + 3);
            wr8(display_scratch_10, (u8)(bits << 2));
            bits = rd8(enemy_layer_looks + 1 + i);
            bits |= rd8(display_scratch_10);
            wr8(display_scratch_5 + 1, bits | 3);
            wr8(display_scratch_12, rd8(enemy_sprite_layouts + i));
            wr8(display_scratch_12 + 1, rd8(enemy_sprite_layouts + 1 + i));
            wr8(display_scratch_5, rd8(AT(WORK_RAM, rd16(display_scratch_12)) + 2));
            a = BattleGfxDrawEnemyOnLayer(i);
        }
    }
    return a;
}

/*
 * @routine C1:1F16 BattleGfxSendEnemyLayerFar
 * WHAT IT DOES: Sends the layer's map to video memory, for callers in other banks.
 * HOW: Calls C1:1F1A.
 * WAITS: for frames, while the map is sent.
 * Entry: the high byte of A is passed on. Exit: as C1:1F1A.
 */
u16 BattleGfxSendEnemyLayerFar(u16 a)
{
    return BattleGfxSendEnemyLayer(a);
}

/*
 * @routine C1:1F1A BattleGfxSendEnemyLayer
 * WHAT IT DOES: Sends the layer's map, 19 rows of 32 tiles, to video memory.
 * HOW: Through the frame interrupt, to $0C00.
 * WAITS: for frames, while the map is sent.
 * Entry: the high byte of A is passed on. Exit: as C1:198D.
 */
u16 BattleGfxSendEnemyLayer(u16 a)
{
    wr16(display_scratch_1, MAP_BYTES);
    return BattleGfxSendInPieces(W(HI(a), WORK_RAM), PTR(enemy_layer_map), MAP_VRAM);
}

/*
 * @routine C1:1F2A BattleGfxFitEnemyToLayer
 * WHAT IT DOES: Works out where in the layer's map an enemy goes and cuts off what would
 * stick out right or below.
 * HOW: $0010 and $0012 are its width and height, $0014 and $0016 its column and row, all in
 * tiles. The cut width goes to $001E, the cut height back to $0012, the address of its
 * corner to $001A; both widths and the column are doubled for the map's words.
 * WAITS: no.
 * Entry: the four numbers in place. Exit: as said. X is kept.
 */
void BattleGfxFitEnemyToLayer(void)
{
    u16 at;
    u8 end;
    bool c = false;

    wr8(display_scratch_8, rd8(display_scratch_1));
    end = rd8(display_scratch_3);
    end += rd8(display_scratch_1);
    if (end >= COLUMNS) {
        wr8(display_scratch_8, (u8)(COLUMNS - rd8(display_scratch_3)));
    }
    end = rd8(display_scratch_4);
    end += rd8(display_scratch_2);
    if (end >= ROWS) {
        wr8(display_scratch_2, (u8)(ROWS - rd8(display_scratch_4)));
    }
    wr8(display_scratch_1 + 1, 0);
    wr8(display_scratch_2 + 1, 0);
    wr8(display_scratch_3 + 1, 0);
    wr8(display_scratch_4 + 1, 0);
    wr8(display_scratch_8 + 1, 0);
    wr8(display_scratch_9 + 1, 0);
    at = (u16)(rd16(display_scratch_4) * ROW_BYTES);
    wr16(display_scratch_3, (u16)(rd16(display_scratch_3) << 1));
    at = add16(at, rd16(display_scratch_3), &c);
    at = add16(at, PTR(enemy_layer_map), &c);    /* the first sum never carries */
    wr16(display_scratch_6, at);
    wr16(display_scratch_1, (u16)(rd16(display_scratch_1) << 1));
    wr16(display_scratch_8, (u16)(rd16(display_scratch_8) << 1));
}

/* Draws the rows of an enemy, the tile numbers going up or down along a row. */
static void draw_rows(u16 step)
{
    u16 tile, x;

    do {
        x = 0;
        tile = rd16(display_scratch_5);
        do {
            wr16(AT(WORK_RAM, rd16(display_scratch_6)) + x, tile);
            tile += step;
            x += 2;
        } while (x != rd16(display_scratch_8));
        wr16(display_scratch_5, (u16)(rd16(display_scratch_5) + 0x10));
        wr16(display_scratch_6, (u16)(rd16(display_scratch_6) + ROW_BYTES));
    } while (dec16(display_scratch_2) != 0);
}

/*
 * @routine C1:1F77 BattleGfxDrawEnemyOnLayer
 * WHAT IT DOES: Draws one enemy into the layer's map.
 * HOW: Its tiles stand in a square 16 wide, so each row begins 16 tiles further on. One
 * that is turned round is drawn from the right end of each row back, every tile mirrored.
 * An enemy cut to no width or height at all is not caught.
 * WAITS: no.
 * Entry: X is the enemy times 2; width, height, column and row at $0010 to $0016, the
 * first tile word at $0018. Exit: 0. X is kept.
 */
u16 BattleGfxDrawEnemyOnLayer(u16 enemy)
{
    u8 facing;
    u16 tile;

    BattleGfxFitEnemyToLayer();
    facing = rd8(enemy_facing + enemy);
    facing ^= rd8(enemy_mirror_now + enemy);
    if (facing & 1) {
        tile = (u16)((rd16(display_scratch_1) >> 1) - 1);
        tile += rd16(display_scratch_5);
        wr16(display_scratch_5, tile | TURNED);
        draw_rows(0xFFFF);
    } else {
        draw_rows(1);
    }
    return 0;
}

/*
 * @routine C1:1FE1 BattleGfxClearLayerMap1EE
 * WHAT IT DOES: Fills the layer's map in work RAM with empty tile $1EE.
 * HOW: Goes on in C1:1FF1.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearLayerMap1EE(void)
{
    return BattleGfxFillLayerMap(0x01EE, 0);
}

/*
 * @routine C1:1FEA BattleGfxClearLayerMap
 * WHAT IT DOES: Fills the layer's map in work RAM with empty tile $2EE.
 * HOW: Runs on into C1:1FF1.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearLayerMap(void)
{
    return BattleGfxFillLayerMap(0x02EE, 0);
}

/*
 * @routine C1:1FF1 BattleGfxFillLayerMap
 * WHAT IT DOES: Fills the layer's map of 19 rows with one tile word.
 * HOW: Eight parts of 152 bytes at a time.
 * WAITS: no.
 * Entry: the tile word, and where in each part to begin, 0. Exit: 0.
 */
u16 BattleGfxFillLayerMap(u16 tile, u16 from)
{
    enum { PART = 0x98 };

    do {
        wr16(enemy_layer_map + from, tile);
        wr16(enemy_layer_map + 152 + from, tile);
        wr16(enemy_layer_map + 304 + from, tile);
        wr16(enemy_layer_map + 456 + from, tile);
        wr16(enemy_layer_map + 608 + from, tile);
        wr16(enemy_layer_map + 760 + from, tile);
        wr16(enemy_layer_map + 912 + from, tile);
        wr16(enemy_layer_map + 1064 + from, tile);
        from += 2;
    } while (from != PART);
    return 0;
}
