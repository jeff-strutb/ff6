/* Unpacking the tiles of an animation and sending them to video memory. */
#include "ff6.h"

enum {
    LIST_BANK = 0xD2,       /* lists of tiles; the tiles themselves are in $D3 and $D8 */
    FOUR_COLOUR_BANK = 0xD8,
    FOUR_COLOUR_TILES = 0x7000,
    EIGHT_COLOUR_TILES = 0xD30000,
    WORK = 0xE400,          /* in bank $7F, where the tiles are built */
    WORK_BANK = 0x7F,
    TILE_NUMBER = 0x3FFF,   /* of an entry in a list */
    TILE_MIRRORED = 0x4000,
    TILE_UPSIDE_DOWN = 0x8000
};

/*
 * @routine C1:A1AE BattleGfxSendSpriteTiles
 * WHAT IT DOES: Sends the tiles of a spell's sprites to video memory.
 * HOW: 128 tiles to word address $2400.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: the first word of the animation's header. Exit: nothing.
 */
void BattleGfxSendSpriteTiles(u16 header)
{
    wr16(display_scratch_1, header);
    wr16(display_scratch_4, 0x0080);
    wr16(display_scratch_6, 0x2400);
    (void)BattleGfxSendAnimationTiles();
}

/*
 * @routine C1:A1BD BattleGfxSendWeaponTiles
 * WHAT IT DOES: Sends the tiles of a weapon's sprites to video memory.
 * HOW: 96 tiles to word address $2600.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: the first word of the animation's header. Exit: nothing.
 */
void BattleGfxSendWeaponTiles(u16 header)
{
    wr16(display_scratch_1, header);
    wr16(display_scratch_4, 0x0060);
    wr16(display_scratch_6, 0x2600);
    (void)BattleGfxSendAnimationTiles();
}

/*
 * @routine C1:A1CC BattleGfxSendLayer3Tiles
 * WHAT IT DOES: Sends the tiles of an animation on layer 3 to video memory.
 * HOW: 128 four colour tiles to word address $5000.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: the first word of the animation's header. Exit: 0 in the high byte.
 */
u16 BattleGfxSendLayer3Tiles(u16 header)
{
    wr16(display_scratch_1, header);
    wr16(display_scratch_4, 0x0080);
    wr16(display_scratch_6, 0x5000);
    return BattleGfxSendFourColourTiles(rd8(display_scratch_1 + 1));
}

/*
 * @routine C1:A1DD BattleGfxSendLayer1Tiles
 * WHAT IT DOES: Sends the tiles of an animation on layer 1 to video memory.
 * HOW: 160 tiles to word address 0.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: the first word of the animation's header. Exit: 0 in the high byte.
 */
u16 BattleGfxSendLayer1Tiles(u16 header)
{
    wr16(display_scratch_1, header);
    wr16(display_scratch_4, 0x00A0);
    wr16(display_scratch_6, 0x0000);
    return BattleGfxSendAnimationTiles();
}

/* Points $0010 at the animation's list of tiles, `base` further on. Bit 6 of the header's
   first byte is bit 14 of the list's place, the second byte, `list`, gives the rest, 64
   bytes a step. */
static void find_list(u8 list, u16 base)
{
    u16 place;

    wr8(display_scratch_1 + 1, list);
    wr8(display_scratch_1, (rd8(display_scratch_1) >> 6) & 1);
    place = rd16(display_scratch_1);
    wr16(display_scratch_1, (W(LO(place), HI(place)) << 6) + base);
    wr8(display_scratch_2, LIST_BANK);
}

/* Points $0026 at the place to build the tiles. */
static void find_work(void)
{
    wr8(display_scratch_13, WORK_BANK);
    wr16(display_scratch_12, WORK);
}

static u16 list_entry(u16 bits)
{
    return rd16(rd24(display_scratch_1)) & bits;
}

/* Two bytes of the tile's data, mirrored if this tile is. */
static u16 tile_bytes(void)
{
    return BattleGfxMirrorTileBytes(rd16(rd24(display_scratch_10)));
}

static void put_line(u16 i, u16 v)
{
    wr16(rd24(display_scratch_12) + i, v);
}

/* Adds to the 32 bits at $0022, the pointer to the tile's data. */
static void add_to_data(u32 amount)
{
    bool carry = false;
    u16 low = add16(rd16(display_scratch_10), (u16)amount, &carry);

    wr16(display_scratch_10, low);
    wr16(display_scratch_11, rd16(display_scratch_11) + (u16)(amount >> 16) + carry);
}

/* Shifts the pointer's upper half up, with this bit coming in. */
static void shift_data_high(u16 bit)
{
    wr16(display_scratch_11, (u16)(rd16(display_scratch_11) << 1) | bit);
}

static void next_tile(u16 size)
{
    wr16(display_scratch_12, rd16(display_scratch_12) + size);
    inc16(display_scratch_1);
    inc16(display_scratch_1);
}

/* An eight colour tile is 24 bytes: two planes line by line, then the third alone. */
static void build_eight_colours(void)
{
    /* Eight times the number is cut to 16 bits before it is made 24 times, so numbers
       from $2000 on come out $30000 bytes too low. */
    u16 eight;
    u8 turn;

    wr16(display_scratch_11, 0);
    eight = list_entry(TILE_NUMBER) << 3;
    shift_data_high(0);     /* four times the number still fits 16 bits */
    wr16(display_scratch_10, eight);
    shift_data_high(eight >> 15);
    add_to_data((u16)(eight << 1));
    add_to_data(EIGHT_COLOUR_TILES);
    wr16(display_scratch_3, list_entry(TILE_MIRRORED));
    turn = list_entry(TILE_UPSIDE_DOWN) != 0 ? 0x0E : 0;
    for (u8 i = 0; i != 0x10; i += 2) {
        put_line(i ^ turn, tile_bytes());
        add_to_data(2);
    }
    for (u8 i = 0; i != 0x10; i += 2) {
        put_line(0x10 + (i ^ turn), tile_bytes() & 0x00FF);
        if (inc16(display_scratch_10) == 0) {
            inc16(display_scratch_11);
        }
    }
}

/* A four colour tile's 16 bytes. Hands back whether it stands on its head. */
static bool build_four_colours(void)
{
    bool upside_down;
    u8 turn;

    wr16(display_scratch_10, (list_entry(TILE_NUMBER) << 4) + FOUR_COLOUR_TILES);
    wr16(display_scratch_3, list_entry(TILE_MIRRORED));
    upside_down = list_entry(TILE_UPSIDE_DOWN) != 0;
    turn = upside_down ? 0x0E : 0;
    for (u8 i = 0; i != 0x10; i += 2) {
        put_line(i ^ turn, tile_bytes());
        inc16(display_scratch_10);
        inc16(display_scratch_10);
    }
    return upside_down;
}

/* Sends the tiles that were built to the place in video memory at $001A. */
static u16 send_tiles(u16 bytes)
{
    wr16(display_scratch_1, bytes);
    return BattleGfxSendInPieces(WORK_BANK, WORK, rd16(display_scratch_6));
}

/*
 * @routine C1:A1EC BattleGfxSendAnimationTiles
 * WHAT IT DOES: Builds an animation's tiles in work RAM and sends them to video memory.
 * HOW: The animation has a list in bank $D2, a word for each tile: its number with the
 * two mirror bits on top. Bit 7 of the header tells the kind. Clear: eight colours, 24
 * bytes from $D3:0000 on, whose third plane's bytes are spread to words. Set: four
 * colours, 16 bytes from $D8:7000 on, with the other two planes 0, and the list $C000
 * further on. A tile that stands on its head is built from its last line to its first.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: $0010 the header's first word, $0016 how many tiles, $001A where they go.
 * Exit: 0 in the high byte.
 */
u16 BattleGfxSendAnimationTiles(void)
{
    u8 kind = rd8(display_scratch_1);
    u8 list = rd8(display_scratch_1 + 1);
    u16 tiles;

    if (!(kind & 0x80)) {
        find_list(list, 0);
        find_work();
        tiles = rd16(display_scratch_4);
        do {
            build_eight_colours();
            next_tile(0x20);
        } while (dec16(display_scratch_4) != 0);
        return send_tiles(tiles << 5);
    }

    find_list(list, 0xC000);
    wr8(display_scratch_11, FOUR_COLOUR_BANK);
    find_work();
    tiles = rd16(display_scratch_4);
    do {
        bool upside_down = build_four_colours();
        for (u8 i = 0; i != 0x10; i += 2) {
            put_line(0x10 + (upside_down ? i ^ 0x0E : i), 0);
            if (upside_down) {
                inc16(display_scratch_10);    /* of no use, nothing more is read */
            }
        }
        next_tile(0x20);
    } while (dec16(display_scratch_4) != 0);
    return send_tiles(tiles << 5);
}

/*
 * @routine C1:A3C5 BattleGfxSendFourColourTiles
 * WHAT IT DOES: Builds an animation's four colour tiles and sends them to video memory.
 * HOW: As the routine before does its second kind, but the tiles stay 16 bytes.
 * WAITS: yes, frame by frame while they are sent.
 * Entry: the header's second byte, its first in $0010; $0016 how many tiles, $001A where
 * they go. Exit: 0 in the high byte.
 */
u16 BattleGfxSendFourColourTiles(u8 list)
{
    u16 tiles;

    find_list(list, 0xC000);
    wr8(display_scratch_11, FOUR_COLOUR_BANK);
    find_work();
    tiles = rd16(display_scratch_4);
    do {
        (void)build_four_colours();
        next_tile(0x10);
    } while (dec16(display_scratch_4) != 0);
    return send_tiles(tiles << 4);
}

/*
 * @routine C1:A46D BattleGfxMirrorTileBytes
 * WHAT IT DOES: Mirrors one line of a tile, two planes at a time, if the tile asks for it.
 * HOW: Turns the bits of each of the two bytes round: the bytes are swapped, then all 16
 * bits go out at the top of $0018 and in at the top of the result.
 * WAITS: no.
 * Entry: the two bytes; $0014 not 0 to mirror them. Exit: the two bytes.
 */
u16 BattleGfxMirrorTileBytes(u16 line)
{
    u16 mirrored = 0;

    if (rd16(display_scratch_3) == 0) {
        return line;
    }
    wr16(display_scratch_5, W(LO(line), HI(line)));
    for (u8 i = 0; i != 16; i++) {
        u16 left = rd16(display_scratch_5);
        wr16(display_scratch_5, left << 1);
        mirrored = (mirrored >> 1) | (left & 0x8000);
    }
    return mirrored;
}
