/* The maps of animations that are drawn on background layers. */
#include "ff6.h"

enum {
    FRAME_BANK = 0xD1,      /* where the frames' lists are */
    LAYER1_MAPS = 0xC400,   /* in bank $7F: layer 1's frames */
    LAYER3_MAPS = 0xE400,   /* layer 3's */
    MAP_ROWS = 0x20,        /* bytes of a map row: 16 tiles */
    LAYER3_FLAGS = 0x30,    /* map flags: in front, palette 4 */
    TILE_MIRRORED = 0x40
};

/*
 * @routine C1:9EC3 BattleGfxClearLayer1MapsFar
 * WHAT IT DOES: Empties layer 1's animation maps, for callers in the other bank.
 * HOW: A far door to the routine of this bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearLayer1MapsFar(void)
{
    (void)BattleGfxClearLayer1Maps();
}

/*
 * @routine C1:9EC7 BattleGfxClearLayer1Maps
 * WHAT IT DOES: Empties the work RAM where layer 1's animation frames are laid out.
 * HOW: 8 KB from $7F:C400 on, filled with the empty tile $2EE, four places at a time.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearLayer1Maps(void)
{
    enum { EMPTY = 0x02EE };

    for (u16 i = 0; i != 0x0800; i += 2) {
        wr16(layer1_frame_maps + i, EMPTY);
        wr16(layer1_frame_maps + 2048 + i, EMPTY);
        wr16(layer1_frame_maps + 4096 + i, EMPTY);
        wr16(layer1_frame_maps + 6144 + i, EMPTY);
    }
    return 0;
}

/*
 * @routine C1:9EEB BattleGfxClearLayer3Maps
 * WHAT IT DOES: Empties the work RAM where layer 3's animation frames are laid out.
 * HOW: 5 KB from $7F:E400 on, filled with the empty tile $1EE, four places at a time.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearLayer3Maps(void)
{
    enum { EMPTY = 0x01EE };

    for (u16 i = 0; i != 0x0500; i += 2) {
        wr16(layer3_frame_maps + i, EMPTY);
        wr16(layer3_frame_maps + 1280 + i, EMPTY);
        wr16(layer3_frame_maps + 2560 + i, EMPTY);
        wr16(layer3_frame_maps + 3840 + i, EMPTY);
    }
    return 0;
}

/*
 * @routine C1:9F0F BattleGfxFaceMapsByTarget
 * WHAT IT DOES: Decides whether the animation's maps are mirrored, going by the target.
 * HOW: Finds the target in $0012 and goes on into the common part.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: nothing.
 */
void BattleGfxFaceMapsByTarget(u16 kept)
{
    u16 high = BattleGfxWhoIsAimedAt(BattleGfxWhoActs(kept)) & 0xFF00;
    u8 target = rd8(display_scratch_2);

    BattleGfxFaceMaps(high | target, (target & 0x80) != 0);
}

/*
 * @routine C1:9F19 BattleGfxFaceMapsByActor
 * WHAT IT DOES: Decides whether the animation's maps are mirrored, going by who acts.
 * HOW: Finds the actor in $0010 and goes on into the common part.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, 0. Exit: nothing.
 */
void BattleGfxFaceMapsByActor(u16 kept)
{
    u16 high = BattleGfxWhoActs(kept) & 0xFF00;
    u8 actor = rd8(display_scratch_1);

    BattleGfxFaceMaps(high | actor, (actor & 0x80) != 0);
}

/*
 * @routine C1:9F1E BattleGfxFaceMaps
 * WHAT IT DOES: Mirrors the animation's maps when a battler looks to the right.
 * HOW: Party member: $7B10 is not 0. Enemy: bit 0 of $80F3 and of $617E are alike.
 * Mirrored means $10 in $0028, the second half of the column table, and the tile's
 * mirror bit in $0029; else both are 0.
 * WAITS: no.
 * Entry: the battler, and whether bit 7 of his number is set, an enemy. Exit: nothing.
 */
void BattleGfxFaceMaps(u16 battler, bool is_enemy)
{
    bool mirrored;

    if (is_enemy) {
        u16 enemy = W(HI(battler), ((LO(battler) & 0x7F) - 4) * 2);
        u8 facing = rd8(enemy_facing + enemy);
        mirrored = ((facing ^ rd8(enemy_mirror_now + enemy)) & 1) == 0;
    } else {
        mirrored = rd8(member_facing_right + battler) != 0;
    }
    wr8(display_scratch_13, mirrored ? 0x10 : 0);
    wr8(display_scratch_13 + 1, mirrored ? TILE_MIRRORED : 0);
}

/*
 * @routine C1:9F47 BattleGfxMakeLayer3Maps
 * WHAT IT DOES: Lays out all frames of layer 3's animation as maps.
 * HOW: Finds the way they look, empties the maps, and hands the common part the place
 * $7F:E400 and the flags for palette 4 in front.
 * WAITS: no.
 * Entry: the animation's header in $7AEA; the high byte of `kept` is 0. Exit: 0.
 */
u16 BattleGfxMakeLayer3Maps(u16 kept)
{
    BattleGfxFaceMapsByActor(kept);
    (void)BattleGfxClearLayer3Maps();
    wr8(display_scratch_2, FRAME_BANK);
    wr8(display_scratch_4, 0x7F);
    wr8(display_scratch_14, LAYER3_FLAGS);
    return BattleGfxLayOutFrames(LAYER3_MAPS);
}

/*
 * @routine C1:9F5E BattleGfxMakeLayer1Maps
 * WHAT IT DOES: Lays out all frames of layer 1's animation as maps.
 * HOW: Empties the maps and hands the common part the place $7F:C400. Which way they
 * look was decided before.
 * WAITS: no.
 * Entry: map flags for every tile; the animation's header in $7AEA. Exit: 0.
 */
u16 BattleGfxMakeLayer1Maps(u8 flags)
{
    (void)BattleGfxClearLayer1Maps();
    wr8(display_scratch_2, FRAME_BANK);
    wr8(display_scratch_4, 0x7F);
    wr8(display_scratch_14, flags);
    return BattleGfxLayOutFrames(LAYER1_MAPS);
}

/*
 * @routine C1:9F70 BattleGfxLayOutFrames
 * WHAT IT DOES: Turns an animation's frames from their packed list into maps of 16 by 16
 * tiles of 16 dots, $200 bytes each.
 * HOW: A frame's list goes from its pointer in D4:DF3C to the next frame's. It holds two
 * bytes a tile, in bank $D1: column and row, then the number (its low three bits are the
 * column in the tile sheet, the next three the row) with the two mirror bits on top. Two
 * $FF bytes end a frame early. The column goes through a table whose second half runs
 * backwards, for mirrored maps.
 * WAITS: no.
 * Entry: where in bank $7F the maps go; $7AEA the header, $0028 and $0029 the mirroring,
 * $002A flags for every tile. Exit: 0.
 */
u16 BattleGfxLayOutFrames(u16 maps)
{
    wr16(display_scratch_3, maps);
    wr8(frames_and_tiles, rd8(frames_and_tiles) & 0x3F);
    do {
        u16 frame = rd16(first_frame) * 2;

        wr16(display_scratch_1, rd16(frame_pointers + frame));
        wr16(display_scratch_6, rd16(frame_pointers + 2 + frame));
        for (;;) {
            u16 at = rd16(display_scratch_1);
            u16 cell;
            u8 place, column, tile;

            if (at == rd16(display_scratch_6)) {
                break;
            }
            place = rd8(rd24(display_scratch_1));
            if (place == 0xFF && rd8(rd24(display_scratch_1) + 1) == 0xFF) {
                break;
            }
            column = (place >> 4) + rd8(display_scratch_13);
            wr8(display_scratch_10, rd8(frame_columns + column));
            wr8(display_scratch_10 + 1, 0);
            cell = (rd8(rd24(display_scratch_1)) & 0x0F) * MAP_ROWS;
            cell += rd16(display_scratch_10);
            inc16(display_scratch_1);

            wr8(display_scratch_11, (rd8(rd24(display_scratch_1)) & 0x07) << 1);
            tile = (rd8(rd24(display_scratch_1)) & 0x38) << 2;
            tile += rd8(display_scratch_11);
            wr8(rd24(display_scratch_3) + cell, tile);
            cell++;
            tile = rd8(rd24(display_scratch_1)) & 0xC0;
            tile ^= rd8(display_scratch_13 + 1);
            tile |= rd8(display_scratch_14);
            wr8(rd24(display_scratch_3) + cell, tile);
            wr16(display_scratch_1, rd16(display_scratch_1) + 1);
        }
        wr16(display_scratch_3, rd16(display_scratch_3) + 0x0200);
        inc16(first_frame);
    } while (dec8(frames_and_tiles) != 0);
    return 0;
}
