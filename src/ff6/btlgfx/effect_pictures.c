/* Screen effects that bring in a picture of their own: colours for the espers' pictures,
   the clean start for mode 7, and the packed pictures of three attacks. */
#include "ff6.h"

enum { PALETTE = 0x20 };                    /* bytes of 16 colours */

/* 16 colours of the picture drawn last, to a palette and to the copy that goes with it. */
static void load_picture_colours(u32 palette, u32 copy)
{
    u16 from = rd16(picture_colours);

    for (u16 i = 0; i != PALETTE; i++) {
        u8 value = rd8(enemy_palette_colours + (u16)(from + i));

        wr8(palette + i, value);
        wr8(copy + i, value);
    }
}

/*
 * @routine C2:FA77 BattleGfxPictureColoursLow
 * WHAT IT DOES: Loads the colours of an esper's picture that lies at the start of video
 * memory.
 * HOW: 32 bytes from the enemies' colours at D2:7820, to the palette at $7E60 and its copy.
 * WAITS: no.
 * Entry: $6169 the offset of the colours. Exit: nothing.
 */
void BattleGfxPictureColoursLow(void)
{
    load_picture_colours(layer_palettes, layer_palettes_copy);
}

/*
 * @routine C2:FA8E BattleGfxPictureColoursHigh
 * WHAT IT DOES: Loads the colours of an esper's picture that lies from $2400 of video
 * memory on.
 * HOW: As C2:FA77, to the palette at $7F60 and its copy.
 * WAITS: no.
 * Entry: $6169 the offset of the colours. Exit: nothing.
 */
void BattleGfxPictureColoursHigh(void)
{
    load_picture_colours(animation_palette_half_a, battle_colours_kept + 352);
}

/*
 * @routine C2:F02D BattleGfxClearForPlane
 * WHAT IT DOES: Makes the layers' maps empty and mode 7 straight, before a picture is
 * shown in mode 7.
 * HOW: The first $800 bytes of four maps in bank $7F get empty tile $3F. Layer 1 goes off
 * the main screen. The matrix is set to no turn and full size, its middle to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxClearForPlane(void)
{
    enum { EMPTY = 0x003F, ONE = 0x0100, LAYER_1 = 0x01 };

    for (u16 at = 0; at != 0x0800; at += 2) {
        wr16(layer1_frame_maps + at, EMPTY);
        wr16(layer1_frame_maps + 2048 + at, EMPTY);
        wr16(layer1_frame_maps + 4096 + at, EMPTY);
        wr16(layer1_frame_maps + 6144 + at, EMPTY);
    }
    clear8(battle_main_layers, LAYER_1);
    wr16(mode7_values, ONE);
    wr16(mode7_values + 6, ONE);
    wr16(mode7_values + 2, 0);
    wr16(mode7_values + 4, 0);
    wr16(mode7_values + 8, 0);
    wr16(mode7_values + 10, 0);
}

/* Unpacks a block of bank $D8 to $AE3F of bank $7E. */
static void unpack_to_buffer(u16 from)
{
    wr8(unpack_source + 2, 0xD8);
    wr16(unpack_source, from);
    wr8(unpack_target + 2, 0x7E);
    wr16(unpack_target, VER(0xAE3F, 0xAE0F));
    (void)BattleGfxUnpack();
}

/*
 * @routine C2:EC61 BattleGfxShowPlanePicture
 * WHAT IT DOES: Puts one of the three packed mode 7 pictures into video memory.
 * HOW: Unpacks all three pictures' tiles from D8:D000 and turns 63 of the wanted ones into
 * mode 7's form, then unpacks the maps from D8:DAF2 and spreads the wanted one, 32 by 32
 * tiles, over the even bytes of a map 128 wide at $7F:C400. The $2000 bytes from there on
 * go to the start of video memory. Of the main screen only layer 2 and the sprites stay.
 * $E9F0, the scale of the spinning picture, starts at $FF; $E9EE keeps the animation
 * slots from being settled; two effect records are drawn for each figure.
 * WAITS: for the frames the transfer takes.
 * Entry: where the unpacked tiles are, and the map's offset. Exit: nothing.
 */
void BattleGfxShowPlanePicture(u16 tiles, u16 map)
{
    enum { TILES = 63, ROWS = 32, ROW_BYTES = 0x40, SPRITES_AND_LAYER_2 = 0x12 };
    enum { BUILT_AT = 0xC400 };

    unpack_to_buffer(0xD000);
    wr8(plane_spin_scale, 0);
    dec8(plane_spin_scale);
    wr8(battle_main_layers, rd8(battle_main_layers) & SPRITES_AND_LAYER_2);
    wr8(display_scratch_3, TILES);
    (void)BattleGfxTilesForMode7(0x7E, tiles);
    unpack_to_buffer(0xDAF2);

    wr16(display_scratch_1, BUILT_AT);
    wr8(display_scratch_2, ROWS);
    do {
        for (u16 column = 0; column != ROW_BYTES; column += 2) {
            u8 tile = rd8(tile_work_buffer + map);

            wr8(AT(0x7F, rd16(display_scratch_1)) + column, tile);
            map++;
        }
        wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + 0x0100));
    } while (dec8(display_scratch_2) != 0);
    wr16(display_scratch_1, 0x2000);
    BattleGfxSendInPiecesFar(0x007F, BUILT_AT, 0);
    inc8(effect_slots_settled);
    BattleGfxTwoEffectRecords();
}

/*
 * @routine C2:EB35 BattleGfxEffectHBomb
 * WHAT IT DOES: Effect $75, for H-Bomb: the third packed picture in mode 7, and the
 * animation three times on each target.
 * HOW: The picture first, then two copies of the slots, three frames apart.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectHBomb(void)
{
    BattleGfxClearForPlane();
    BattleGfxShowPlanePicture(VER(0xBE3F, 0xBE0F), 0x0800);
    wr8(display_scratch_12, 3);
    BattleGfxCopyTargetSlots(2);
    BattleGfxSetEffectRecords(3);
}

/*
 * @routine C2:ED62 BattleGfxEffectOvercast
 * WHAT IT DOES: Effect $64, for Overcast: the first packed picture in mode 7.
 * HOW: Clears the maps, then shows it.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectOvercast(void)
{
    BattleGfxClearForPlane();
    BattleGfxShowPlanePicture(VER(0xAE3F, 0xAE0F), 0x0400);
}

/*
 * @routine C2:ECF6 BattleGfxEffectSouthernCross
 * WHAT IT DOES: Effect $63, for S. Cross: the second packed picture in mode 7, and twelve
 * pictures that start one after the other.
 * HOW: The third of the loose slots is copied into the first two slots of six figures.
 * Each of the twelve waits six frames more than the one before, and the first of each pair
 * gets its number raised by one.
 * WAITS: for the frames the picture takes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectSouthernCross(void)
{
    enum { FIGURE = 0x80, SIX_FIGURES = 0x0300, SLOT = 0x10, STEP = 6 };

    BattleGfxClearForPlane();
    BattleGfxShowPlanePicture(VER(0xB63F, 0xB60F), 0x0000);
    for (u16 figure = 0; figure != SIX_FIGURES; figure += FIGURE) {
        for (u16 i = 0; i != SLOT; i += 2) {
            u16 at = figure + i;
            u16 value = rd16(slot_82_kind + i);

            wr16(slot_kind + at, value);
            wr16(slot_1_kind + at, value);
            value = rd16(slot_82_start_x + i);
            wr16(slot_start_x + at, value);
            wr16(slot_1_start_x + at, value);
            value = rd16(slot_82_offset_x + i);
            wr16(slot_offset_x + at, value);
            wr16(slot_1_offset_x + at, value);
        }
    }
    wr8(display_scratch_1, 0);
    for (u16 figure = 0; figure != SIX_FIGURES; figure += FIGURE) {
        u8 delay = (u8)(rd8(display_scratch_1) + STEP);

        wr8(slot_countdown + figure, delay);
        delay += STEP;
        wr8(slot_1_countdown + figure, delay);
        wr8(display_scratch_1, delay);
        inc8(slot_copy_number + figure);
    }
}

/*
 * @routine C2:EDAC BattleGfxEffectQuasar
 * WHAT IT DOES: Effect $5F, for Quasar: layer 1's animation three times, in two colours,
 * added together with layer 3 to what is behind.
 * HOW: In two blocks of the maps at $7F:C400, eight tiles in each of five rows get palette
 * 4. The third loose slot is copied twice; the three wait 8, 16 and 24 frames.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEffectQuasar(void)
{
    enum { PALETTE_BITS = 0x1C, PALETTE_4 = 0x10, ROW = 0x20, BLOCK = 0xA0 };

    for (u16 row = 0; row != BLOCK; row += ROW) {
        u16 at = row;

        wr8(display_scratch_1, 8);
        do {
            u8 flags = rd8(layer1_frame_maps + 17 + at);

            wr8(layer1_frame_maps + 17 + at, (u8)((flags & ~PALETTE_BITS) | PALETTE_4));
            flags = rd8(layer1_frame_maps + 161 + at);
            wr8(layer1_frame_maps + 161 + at, (u8)((flags & ~PALETTE_BITS) | PALETTE_4));
            at += 2;
        } while (dec8(display_scratch_1) != 0);
    }
    BattleGfxCopyLooseSlot();
    wr8(slot_82_countdown, 8);
    wr8(slot_83_countdown, 16);
    wr8(slot_84_countdown, 24);
    BattleGfxBlend13With2Sprites();
}
