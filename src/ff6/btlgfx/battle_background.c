/* Loading a battle's background: its tiles, its two screen maps and its colours. */
#include "ff6.h"

enum {
    RECORD_BYTES = 6,        /* three tile sets, two screen maps, colours */
    NOTHING = 0xFF,          /* a record's byte for no tile set or no map */
    TWICE_AS_LONG = 0x80,    /* a tile set's flag: 8192 bytes, not 4096 */
    RIPPLES = 0x80,          /* the colour byte's flag */
    UNPACK_BANK = 0x7F,
    UNPACK_PLACE = 0xC400,
    PACKED_BANK = 0xE7,      /* banks from here on hold packed tile sets */
    MAP_BYTES = 0x0800,
    DMA_STARTED = 0x80,      /* what C1:1A2B leaves in the accumulator */
    VRAM_TILES_1 = 0x1000,
    VRAM_TILES_2 = 0x1800,
    VRAM_TILES_3 = 0x4800,
    VRAM_MAP_1 = 0x6000,
    VRAM_MAP_2 = 0x6400
};

/*
 * @routine C1:1BD1 BattleGfxLoadNextBackground
 * WHAT IT DOES: Brings in the next background beside the one on the screen, for the
 * battles that travel from one background to another.
 * HOW: Raises $E9DE, by which the loaders put tiles, map and colours into second places,
 * and leaves out the second map.
 * WAITS: for frames, while the pieces are sent.
 * Entry: the background's number, $FF for none. Exit: as C1:1BE2.
 */
u16 BattleGfxLoadNextBackground(u16 background)
{
    wr8(background_keep_map_2, 0);
    wr8(background_is_next, 0);
    inc8(background_is_next);
    return BattleGfxLoadBackgroundInBattle(background);
}

/*
 * @routine C1:1BDC BattleGfxLoadOtherBackground
 * WHAT IT DOES: Replaces the battle background while the battle is on the screen, both
 * maps too.
 * HOW: Clears $E9DF and runs on into C1:1BDF.
 * WAITS: for frames, while the pieces are sent.
 * Entry: the background's number, $FF for none. Exit: nothing.
 */
void BattleGfxLoadOtherBackground(u8 background)
{
    wr8(background_keep_map_2, 0);
    (void)BattleGfxChangeBackgroundPart(background);
}

/*
 * @routine C1:1BDF BattleGfxChangeBackgroundPart
 * WHAT IT DOES: Replaces the battle background; the caller's $E9DF, when it is not 0,
 * keeps the second map as it is.
 * HOW: Clears $E9DE and runs on into C1:1BE2.
 * WAITS: for frames, while the pieces are sent.
 * Entry: the background's number, $FF for none. Exit: as C1:1BE2.
 */
u16 BattleGfxChangeBackgroundPart(u16 background)
{
    wr8(background_is_next, 0);
    return BattleGfxLoadBackgroundInBattle(background);
}

/* Where a record's colours begin, 96 bytes to a set, and whether the background ripples. */
static u16 find_colours(u16 a, u16 colour_byte)
{
    u16 set;

    wr8(background_wave_on, rd8(battle_background_records + colour_byte) & RIPPLES);
    set = W(HI(a), rd8(battle_background_records + colour_byte) & (u8)~RIPPLES);
    set = (u16)(set << 5);
    wr16(display_scratch_10, set);
    set = (u16)(set << 1);
    set += rd16(display_scratch_10);
    return set;
}

/* What C1:03E2 leaves in the accumulator: its choice for $800D, or the background's number. */
static u8 left_by_scroll_choice(void)
{
    u8 background = rd8(battle_background_shown);

    if (background == 0x0F || background == 0x2C) {
        return 0x0A;
    }
    return background == 0x2E ? 0x0B : background;
}

/*
 * @routine C1:1BE2 BattleGfxLoadBackgroundInBattle
 * WHAT IT DOES: Loads a background's tiles, maps and colours while the battle is on the
 * screen.
 * HOW: The record of six bytes at E7:0000 names three tile sets, two maps and the colours
 * with the ripple flag. $E9DC tells the loaders to send through the frame interrupt,
 * $E9DD that the third tile set is sent 32 bytes short, so that the empty tile behind it
 * lives. A next background ($E9DE) gets only the first 32 of its 48 colours, in palettes
 * of their own. Colours go to the live palettes and to their clean copy. Last, the lines'
 * scroll table is chosen by the background on record at $ECB8.
 * WAITS: for frames, while the pieces are sent.
 * Entry: the background's number, $FF to load nothing. Exit: the accumulator as C1:03E2
 * leaves it; the callers want its high byte, 0.
 */
u16 BattleGfxLoadBackgroundInBattle(u16 a)
{
    u16 record, colour, to;
    u8 skip, v;

    wr8(background_by_frames, 0);
    inc8(background_by_frames);
    wr8(background_tiles_short, 0);
    if (LO(a) != NOTHING) {
        wr8(display_scratch_10, LO(a));
        wr8(display_scratch_11, RECORD_BYTES);
        a = BattleGfxMultiplyBytes();
        record = rd16(display_scratch_12);
        a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_1);
        record++;
        a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_2);
        record++;
        inc8(background_tiles_short);
        a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_3);
        record++;
        a = BattleGfxLoadBackgroundMap(a, record, VRAM_MAP_1);
        record++;
        skip = rd8(background_keep_map_2);
        if (skip == 0) {
            skip = rd8(background_is_next);
            if (skip == 0) {
                a = BattleGfxLoadBackgroundMap(W(HI(a), skip), record, VRAM_MAP_2);
            }
        }
        record++;
        colour = find_colours(a, record);
        a = 0;
        if (rd8(background_is_next) != 0) {
            for (to = 0; to != 0x40; to++) {
                v = rd8(battle_background_colours + colour);
                wr8(layer_palettes + to, v);
                wr8(layer_palettes_copy + to, v);
                colour++;
            }
        } else {
            for (to = 0; to != 0x60; to++) {
                v = rd8(battle_background_colours + colour);
                wr8(background_palettes + to, v);
                wr8(background_palettes_copy + to, v);
                colour++;
            }
        }
    }
    BattleGfxPickBackgroundScroll();
    return W(HI(a), left_by_scroll_choice());
}

/*
 * @routine C1:1C7B BattleGfxLoadBackgroundMap
 * WHAT IT DOES: Loads one of a background's screen maps into video memory.
 * HOW: The record's byte picks a packed map, which is unpacked to $7F:C400. The map of a
 * next background ($E9DE) has 6 taken from each entry's high byte, which moves it to the
 * tiles 512 further on and to other palettes, and goes to its own place $65A0, 19 rows of
 * it. Otherwise 2048 bytes go where the caller says, at once or through the interrupt
 * ($E9DC).
 * WAITS: for frames when it goes through the interrupt.
 * Entry: X is the byte's place in E7:0000, Y the place in video memory. Exit: the last
 * value used. X and Y are kept.
 */
u16 BattleGfxLoadBackgroundMap(u16 a, u16 record_byte, u16 to)
{
    u16 map, i;
    u8 number = rd8(battle_background_records + record_byte);
    u8 v;

    if (number == NOTHING) {
        return W(HI(a), number);
    }
    map = W(HI(a), (u8)(number << 1));
    wr8(unpack_source, rd8(background_map_addresses + map));
    wr8(unpack_source + 1, rd8(background_map_addresses + 1 + map));
    wr8(unpack_source + 2, BANK(background_map_addresses));
    BattleGfxUnpackToBuffer();
    a = BattleGfxUnpack();

    if (rd8(background_is_next) != 0) {
        for (i = 0; i != MAP_BYTES; i += 2) {
            v = rd8(layer1_frame_maps + 1 + i);
            wr8(layer1_frame_maps + 1 + i, (u8)(v + 2 - 8));
        }
        wr16(display_scratch_1, 0x04C0);
        return BattleGfxSendInPieces(UNPACK_BANK, UNPACK_PLACE, 0x65A0);
    }
    if (rd8(background_by_frames) == 0) {
        wr16(battle_nmi_scratch_6, MAP_BYTES);
        BattleGfxSendToVideo(UNPACK_BANK, UNPACK_PLACE, to);
        return W(HI(a), DMA_STARTED);
    }
    wr16(display_scratch_1, MAP_BYTES);
    return BattleGfxSendInPieces(W(HI(a), UNPACK_BANK), UNPACK_PLACE, to);
}

/*
 * @routine C1:1CF5 BattleGfxLoadBackgroundTiles
 * WHAT IT DOES: Loads one of a background's tile sets into video memory.
 * HOW: The record's byte picks a 24-bit address from the table at E7:1650. Sets in banks
 * below $E7 lie there unpacked and are copied to $7F:C400, the others are unpacked to it.
 * Bit 7 of the byte says 8192 bytes, not 4096; $E9DD sends 32 bytes less. $E9DC sends
 * through the interrupt, and only then does a next background ($E9DE) go 8192 words
 * further on.
 * WAITS: for frames when it goes through the interrupt.
 * Entry: X is the byte's place in E7:0000, Y the place in video memory. Exit: the last
 * value used. X and Y are kept.
 */
u16 BattleGfxLoadBackgroundTiles(u16 a, u16 record_byte, u16 to)
{
    u16 set, i, bytes;
    u8 number = rd8(battle_background_records + record_byte);
    u8 bank;

    if (number == NOTHING) {
        return W(HI(a), number);
    }
    number &= (u8)~TWICE_AS_LONG;
    wr8(unpack_source, number);
    number = (u8)(number << 1);
    number += rd8(unpack_source);
    set = W(HI(a), number);
    wr8(unpack_source, rd8(background_tile_addresses + set));
    wr8(unpack_source + 1, rd8(background_tile_addresses + 1 + set));
    bank = rd8(background_tile_addresses + 2 + set);
    wr8(unpack_source + 2, bank);
    if (bank < PACKED_BANK) {
        for (i = 0; i != 0x2000; i += 2) {
            wr16(layer1_frame_maps + i, rd16(rd24(unpack_source) + i));
        }
        wr8(background_tiles_from + 2, UNPACK_BANK);
        wr16(background_tiles_from, UNPACK_PLACE);
        a = 0;
    } else {
        wr8(background_tiles_from + 2, UNPACK_BANK);
        wr16(background_tiles_from, UNPACK_PLACE);
        BattleGfxUnpackToBuffer();
        a = BattleGfxUnpack();
    }

    bytes = rd8(battle_background_records + record_byte) & TWICE_AS_LONG ? 0x2000 : 0x1000;
    if (rd8(background_tiles_short) != 0) {
        bytes -= 0x20;
        a = 0;
    }
    if (rd8(background_by_frames) == 0) {
        wr16(battle_nmi_scratch_6, bytes);
        i = rd16(background_tiles_from);
        BattleGfxSendToVideo(rd8(background_tiles_from + 2), i, to);
        return W(HI(a), DMA_STARTED);
    }
    wr16(display_scratch_1, bytes);
    if (rd8(background_is_next) != 0) {
        to += 0x2000;
        a = 0;
    }
    i = rd16(background_tiles_from);
    return BattleGfxSendInPieces(W(HI(a), rd8(background_tiles_from + 2)), i, to);
}

/*
 * @routine C1:1DAF BattleGfxLoadBackground
 * WHAT IT DOES: Loads the background of a battle that is about to open.
 * HOW: As C1:1BE2 with the background's number from $ECB8, but at once, the screen being
 * off, with both maps and the third tile set whole, and the colours into the live palettes
 * alone. Then clears the 16 words at $57F0 in video memory, an empty tile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadBackground(void)
{
    u16 a, record, colour, i;

    wr8(background_by_frames, 0);
    wr8(background_tiles_short, 0);
    wr8(background_is_next, 0);
    wr8(display_scratch_10, rd8(battle_background_shown));
    wr8(display_scratch_11, RECORD_BYTES);
    a = BattleGfxMultiplyBytes();
    record = rd16(display_scratch_12);
    a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_1);
    record++;
    a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_2);
    record++;
    a = BattleGfxLoadBackgroundTiles(a, record, VRAM_TILES_3);
    record++;
    a = BattleGfxLoadBackgroundMap(a, record, VRAM_MAP_1);
    record++;
    a = BattleGfxLoadBackgroundMap(a, record, VRAM_MAP_2);
    record++;
    colour = find_colours(a, record);
    for (i = 0; i != 0x60; i++) {
        wr8(background_palettes + i, rd8(battle_background_colours + colour));
        colour++;
    }
    wr16(VMADDL, 0x57F0);
    for (i = 0; i != 0x10; i++) {
        wr16(VMDATAL, 0);
    }
}

/*
 * @routine C1:1E2F BattleGfxUnpackToBuffer
 * WHAT IT DOES: Sets the unpacker's destination to the buffer at $7F:C400.
 * HOW: The three bytes at $00F6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxUnpackToBuffer(void)
{
    wr8(unpack_target, LO(UNPACK_PLACE));
    wr8(unpack_target + 1, HI(UNPACK_PLACE));
    wr8(unpack_target + 2, UNPACK_BANK);
}
