/*
 * The enemy that is drawn from a battle background, and how it crumbles away.
 *
 * Its picture is 16 by 16 tiles, $2000 bytes at $7E:AE3F, shown by sprites. To crumble, it
 * gives up a few points of every tile at a time to an empty picture of the same size at
 * $7F:C400, which the first layer shows at the same place and which slides down line by
 * line. The bottom row starts, the others follow. While $9A is set, the interrupt sends both
 * pictures to video memory without end, an eighth each frame.
 */
#include "ff6.h"

enum {
    LAYER_BANK = 0x7F,
    ROW_BYTES = 0x200,    /* a row of 16 tiles of 32 bytes */
    TILE_BYTES = 0x20,
    ROWS = 0x10,
    DUST_ROW_LAST = 0xE200 /* the bottom row of the picture at $7F:C400 */
};

/*
 * @routine C2:A88F BattleGfxSendCrumblePart
 * WHAT IT DOES: Sends an eighth of the two pictures of a crumbling enemy to video memory.
 * HOW: Only while $9A is set. The frame count picks one of eight parts of 2 KB: four of the
 * sprites' picture in bank $7E, four of the layer's in $7F. C2:E4C3 has their places in
 * video memory, C2:E4D3 the sources, C2:E4E3 the banks. DMA channel 7 does it.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the indexes. Exit: that byte with 0 below
 * it when nothing is sent, else $0080.
 */
u16 BattleGfxSendCrumblePart(u16 a)
{
    enum { PART_BYTES = 0x0800, CHANNEL_7 = 0x80 };
    u16 part, entry;

    if (rd8(enemy_crumbling) == 0) {
        return W(HI(a), 0);
    }
    part = W(HI(a), rd8(battle_clock) & 0x07);
    wr8(A1B7, rd8(crumble_part_bank + part));
    entry = W(HI(a), LO(part << 1));
    wr16(VMADDL, rd16(crumble_part_vram + entry));
    wr16(A1T7L, rd16(crumble_part_from + entry));
    wr16(DAS7L, PART_BYTES);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(MDMAEN, CHANNEL_7);
    return CHANNEL_7;
}

/*
 * @routine C2:A942 BattleGfxSinkCrumbling
 * WHAT IT DOES: Moves the first enemy a line down, three times out of four, and the first
 * layer with it, once the crumbling is under way.
 * HOW: From step 12 of the 90 on. The counter $ECEE goes from 4 down; the time it runs out
 * nothing moves.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSinkCrumbling(void)
{
    enum { FIRST_STEP = 0x000C, REST_EVERY = 4 };

    if (rd16(crumble_step) < FIRST_STEP) {
        return;
    }
    if (dec8(crumble_sink_rest) == 0) {
        wr8(crumble_sink_rest, REST_EVERY);
        return;
    }
    dec16(animation_a_scroll_y);
    inc16(enemy_top_y);
}

/*
 * @routine C2:A961 BattleGfxWaitWhileCrumbling
 * WHAT IT DOES: Lets a number of frames pass, with the display's short step in each.
 * HOW: The original jumps back to its own start.
 * WAITS: for as many frames as the low byte of A says, 256 for 0.
 * Entry: a the number; its high byte goes on to the frame step.
 * Exit: the high byte from the last frame step, the low byte 0.
 */
u16 BattleGfxWaitWhileCrumbling(u16 a)
{
    u8 left = LO(a);

    do {
        a = BattleGfxFrameStepFar(W(HI(a), left));
        left--;
        a = W(HI(a), left);
    } while (left != 0);
    return a;
}

/* Empties the start of the layer's picture in bank $7F. */
static void clear_dust(u16 bytes)
{
    for (u16 i = 0; i != bytes; i += 2) {
        wr16(layer1_frame_maps + i, 0);
    }
}

/* A map for the first layer in which 16 by 16 tiles lie in order at the upper left. */
static void build_dust_map(void)
{
    enum { FIRST_TILE = 0x2C00, COLUMNS = 0x10, REST_OF_ROW = 0x20, END = 0x0400 };
    u16 at = 0;
    u16 tile;

    wr16(display_scratch_2, FIRST_TILE);
    do {
        wr16(display_scratch_1, COLUMNS);
        tile = rd16(display_scratch_2);
        do {
            wr16(layer1_frame_maps + at, tile);
            at += 2;
            tile++;
        } while (dec16(display_scratch_1) != 0);
        wr16(display_scratch_2, tile);
        at += REST_OF_ROW;
    } while (at != END);
}

/* Every row whose time has come loses the next points; the rows go from the bottom up. */
static void crumble_rows(void)
{
    enum { MASKS = 0x18, MASK_BYTES = 0x10, SOLID_ROW_LAST = VER(0xCC3F, 0xCC0F) };
    u8 stage;
    u16 from;

    wr16(display_scratch_1, SOLID_ROW_LAST);
    wr16(display_scratch_2, DUST_ROW_LAST);
    wr8(display_scratch_3, LAYER_BANK);
    for (u16 row = 0; row != ROWS; row++) {
        if (rd8(crumble_row_wait + row) != 0) {
            dec8(crumble_row_wait + row);
        } else {
            stage = rd8(crumble_row_stage + row);
            if (stage < MASKS) {
                from = stage * 2;
                for (u16 i = 0; i != MASK_BYTES; i++) {
                    wr8(crumble_mask + i, rd8(crumble_masks + from));
                    from++;
                }
                BattleGfxCrumbleRow();
                inc8(crumble_row_stage + row);
            }
        }
        wr16(display_scratch_1, rd16(display_scratch_1) - ROW_BYTES);
        wr16(display_scratch_2, rd16(display_scratch_2) - ROW_BYTES);
    }
}

/*
 * @routine C2:A96B BattleGfxEnemyCrumbles
 * WHAT IT DOES: Lets the enemy that is drawn from a background crumble to dust and sink,
 * then darkens the screen.
 * HOW: See the head of this file. The first enemy's sprite palette becomes the layer's, a
 * map of the 256 tiles goes to $4800 in video memory, the layer's picture is emptied, and
 * row n is told to begin 4n steps after the bottom one. Each of the 90 steps takes four
 * frames, in which the dust falls four lines and the whole sinks up to two, and then moves
 * the next points over. At step $4A the sound program gets order $82. At the end the
 * brightness $E9F9 is counted down, 16 frames for each level. $9A and $628B, which keeps the
 * menus shut, stay set.
 * WAITS: for some 500 frames, and 16 more for each level of brightness.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEnemyCrumbles(void)
{
    enum {
        PALETTE_BYTES = 0x20, OFF_SCREEN = 0xFFFF, MIDDLE = 0xFFF0,
        MAP_BYTES = 0x1000, MAP_VRAM = 0x4800, PICTURE_BYTES = 0x2000,
        SPRITES_AND_LAYERS_2_3 = 0x16, ALL_LAYERS = 0x17,
        BIG_TILES_1_AND_3 = 0x50, MAP_AT_4800 = 0x4A,
        SOUND_STEP = 0x4A, STEPS = 0x5A, FRAMES_A_LEVEL = 0x10
    };
    u16 a, step;
    u8 v;

    inc8(enemy_crumbling);
    inc8(menus_forbidden);
    wr16(menu_queue_place, OFF_SCREEN);
    wr16(menu_queue_place + 2, OFF_SCREEN);
    wr8(crumble_sink_rest, 1);
    inc8(depth_order_ready);
    wr8(battle_main_layers, SPRITES_AND_LAYERS_2_3);
    for (u16 i = 0; i != PALETTE_BYTES; i++) {
        wr8(layer_palettes + i, rd8(enemy_palettes + i));
    }

    clear_dust(MAP_BYTES);
    build_dust_map();
    wr16(animation_a_scroll_x, MIDDLE);
    wr16(layer1_middle_x, MIDDLE);
    wr16(animation_a_scroll_y, MIDDLE);
    wr16(layer1_middle_y, MIDDLE);
    wr16(layer1_map_x, 0);
    wr16(layer1_map_y, 0);
    wr16(display_scratch_1, MAP_BYTES);
    BattleGfxSendInPiecesFar(LAYER_BANK, PTR(layer1_frame_maps), MAP_VRAM);
    clear8(battle_mode_top, BIG_TILES_1_AND_3);
    wr8(battle_layer1_map_reg, MAP_AT_4800);
    wr16(crumble_step, 0);
    clear_dust(PICTURE_BYTES);
    v = 0;
    for (u16 row = 0; row != ROWS; row++) {
        wr8(crumble_row_wait + row, v);
        wr8(crumble_row_stage + row, 0);
        v += 4;
    }
    a = BattleGfxWaitWhileCrumbling(8);
    wr8(battle_main_layers, ALL_LAYERS);
    a = W(HI(a), ALL_LAYERS);

    do {
        (void)BattleGfxFrameStepFar(a);
        BattleGfxSinkCrumbling();
        a = BattleGfxDustFallsLine();
        (void)BattleGfxFrameStepFar(a);
        a = BattleGfxDustFallsLine();
        (void)BattleGfxFrameStepFar(a);
        BattleGfxSinkCrumbling();
        a = BattleGfxDustFallsLine();
        (void)BattleGfxFrameStepFar(a);
        (void)BattleGfxDustFallsLine();

        crumble_rows();
        a = 0;
        step = inc16(crumble_step);
        if (step == SOUND_STEP) {
            inc8(sound_command_busy);
            wr8(sound_command, 0x82);
            wr8(sound_operand_1, 0xC0);
            wr8(sound_operand_2, 0);
            SoundDoorRequest();
            wr8(sound_command_busy, 0);
        }
    } while (step != STEPS);

    a = BattleGfxWaitWhileCrumbling(0x80);
    if (rd8(battle_brightness) != 0) {
        do {
            a = BattleGfxWaitWhileCrumbling(W(HI(a), FRAMES_A_LEVEL));
        } while (dec8(battle_brightness) != 0);
    }
}

/*
 * @routine C2:AAF8 BattleGfxDustFallsLine
 * WHAT IT DOES: Moves the picture at $7F:C400, 16 by 16 tiles, one line down.
 * HOW: Column by column, each from its bottom tile up. In a tile, every word but the last
 * moves on by one line; then the first line of both halves, which hold two bit planes each,
 * comes from the last line of the tile above. The top tile takes it from the 512 bytes
 * before the picture.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxDustFallsLine(void)
{
    enum { LINE_7_ABOVE = DUST_ROW_LAST - ROW_BYTES + 0x0E, OTHER_PLANES = 0x10 };
    u16 column, tile, above;

    wr16(display_scratch_5, 0);
    do {
        wr16(display_scratch_1, DUST_ROW_LAST + rd16(display_scratch_5));
        wr16(display_scratch_3, LINE_7_ABOVE + rd16(display_scratch_5));
        wr16(display_scratch_4, ROWS);
        do {
            tile = rd16(display_scratch_1);
            above = rd16(display_scratch_3);
            wr16(display_scratch_2, tile + 2);
            for (s16 i = TILE_BYTES - 4; i >= 0; i -= 2) {
                wr16(AT(LAYER_BANK, tile + 2) + (u16)i, rd16(AT(LAYER_BANK, tile) + (u16)i));
            }
            wr16(AT(LAYER_BANK, tile), rd16(AT(LAYER_BANK, above)));
            wr16(AT(LAYER_BANK, tile) + OTHER_PLANES, rd16(AT(LAYER_BANK, above) + OTHER_PLANES));
            wr16(display_scratch_1, tile - ROW_BYTES);
            wr16(display_scratch_3, above - ROW_BYTES);
        } while (dec16(display_scratch_4) != 0);
        column = rd16(display_scratch_5) + TILE_BYTES;
        wr16(display_scratch_5, column);
    } while (column != ROW_BYTES);
    return 0;
}

/*
 * @routine C2:AB5A BattleGfxCrumbleRow
 * WHAT IT DOES: Moves some points of a row of 16 tiles from one picture into another.
 * HOW: The eight words at $ECDC are a mask for the lines of a half tile, the same for both
 * halves and all tiles. Where it has 0, the bits of the row at $10 go into the row at $12
 * and are cleared; where it has 1 they stay.
 * WAITS: no.
 * Entry: $10 a row in bank $7E, $12 a row with its bank. Exit: nothing. X is kept.
 */
void BattleGfxCrumbleRow(void)
{
    u16 line = 0;
    u16 solid;

    /* The pointers are read afresh each time, as the rows may lie over them. */
    for (u16 i = 0; i != ROW_BYTES; i += 2) {
        wr16(display_scratch_6, rd16(crumble_mask + line) ^ 0xFFFF);
        solid = rd16(AT(0x7E, rd16(display_scratch_1)) + i);
        solid &= rd16(display_scratch_6);
        solid |= rd16(rd24(display_scratch_2) + i);
        wr16(rd24(display_scratch_2) + i, solid);
        solid = rd16(AT(0x7E, rd16(display_scratch_1)) + i);
        solid &= rd16(crumble_mask + line);
        wr16(AT(0x7E, rd16(display_scratch_1)) + i, solid);
        line = (line + 2) & 0x000F;
    }
}

/* A 24-bit pointer out of the list of background tile sets at E7:1650. */
static void point_to_tiles(u32 pointer, u16 entry)
{
    wr8(pointer, rd8(background_tile_addresses + entry));
    wr8(pointer + 1, rd8(background_tile_addresses + 1 + entry));
    wr8(pointer + 2, rd8(background_tile_addresses + 2 + entry));
}

/* Copies one tile to the picture. */
static void copy_tile(u32 pointer, u16 from)
{
    u16 to;

    wr16(display_scratch_2, 0x0010);
    to = rd16(display_scratch_1);
    do {
        wr16(tile_work_buffer + to, rd16(rd24(pointer) + from));
        from += 2;
        to += 2;
    } while (dec16(display_scratch_2) != 0);
    wr16(display_scratch_1, to);
}

/*
 * @routine C2:B532 BattleGfxEnemyFromBackground
 * WHAT IT DOES: Gives enemy $106 its picture, which is made of the tiles and the map of
 * battle background 50.
 * HOW: The background's six bytes at E7:012C name two tile sets and a map. The map is
 * unpacked to $7F:C400, and for its first 256 words the tile each names is copied to the
 * enemies' picture at $AE3F: from the first set for numbers below $100, from the second,
 * less $80, for the others. Any other enemy is left as it is.
 * WAITS: no.
 * Entry: x the enemy's place in the formation, times 2. Exit: 0.
 */
u16 BattleGfxEnemyFromBackground(u16 x)
{
    enum { ENEMY = 0x0106, BACKGROUND = 50 * 6, MAP_BYTES = 0x0200 };
    u16 a, entry, tile;

    if (rd16(formation_enemy_numbers + x) != ENEMY) {
        return 0;
    }
    wr16(display_scratch_12, BACKGROUND);
    entry = LO(rd8(battle_background_records + 3 + BACKGROUND) << 1);
    wr8(unpack_source, rd8(background_map_addresses + entry));
    wr8(unpack_source + 1, rd8(background_map_addresses + 1 + entry));
    wr8(unpack_source + 2, 0xE7);
    wr8(unpack_target, LO(layer1_frame_maps));
    wr8(unpack_target + 1, HI(layer1_frame_maps));
    wr8(unpack_target + 2, BANK(layer1_frame_maps));
    a = BattleGfxUnpack();

    wr8(display_scratch_10, rd8(battle_background_records + rd16(display_scratch_12)) & 0x7F);
    entry = rd8(display_scratch_10) * 3;
    point_to_tiles(unpack_source, W(HI(a), LO(entry)));
    wr8(display_scratch_10, rd8(battle_background_records + 2 + rd16(display_scratch_12)) & 0x7F);
    entry = rd8(display_scratch_10) * 3;
    point_to_tiles(unpack_target, W(HI(a), LO(entry)));

    wr16(display_scratch_1, 0);
    for (u16 i = 0; i != MAP_BYTES; i += 2) {
        tile = rd16(layer1_frame_maps + i) & 0x01FF;
        if (tile >= 0x0100) {
            tile = (tile & 0x00FF) - 0x0080;
            copy_tile(unpack_target, (u16)(tile << 5));
        } else {
            copy_tile(unpack_source, (u16)(tile << 5));
        }
    }
    return 0;
}
