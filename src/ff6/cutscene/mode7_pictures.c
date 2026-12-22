/* Turning ordinary tiles and maps into mode 7 ones, for the march's ground and the shrinking picture. */
#include "ff6.h"

/*
 * Mode 7 wants one word for each cell: the map's tile number in the low byte, one tile dot in the high
 * byte, the two having nothing to do with each other. They are put together at $7F:B800, 16 KB for half of
 * the video memory's 32 KB, and sent from there.
 */
enum {
    PIECE_SIDE = 32,        /* tiles across and down in a piece of map */
    MAP_ROW = 128 * 2,      /* bytes a row of the 128 cell map takes */
    WORK_BANK = 0x7F,
    PICTURE_PLACE = 0xB800
};

/* The top bit of a byte, which is shifted out of it. */
static u8 shift_out(u32 place)
{
    u8 bits = rd8(place);

    wr8(place, (u8)(bits << 1));
    return bits >> 7;
}

/* The next dot of a tile row whose four planes are at $F1, $F2, $EF and $F0, lowest first. */
static u8 next_dot(void)
{
    u8 dot = shift_out(cutscene_scratch_5 + 1);

    dot = (u8)(dot << 1 | shift_out(cutscene_scratch_5));
    dot = (u8)(dot << 1 | shift_out(cutscene_scratch_6 + 1));
    return (u8)(dot << 1 | shift_out(cutscene_scratch_6));
}

/* Takes up the four planes of the tile row at the pointer in $E7. */
static void take_tile_row(void)
{
    wr16(cutscene_scratch_6, rd16(rd24(cutscene_source)));
    wr16(cutscene_scratch_5, rd16(rd24(cutscene_source) + 0x10));
}

/* Copies one block of a map set, found through the list of offsets in bank DF, to $7F. */
static void fetch_tiles(u32 offset_low, u32 offset_bank, u16 base, u16 to)
{
    enum { BASE_BANK = 0xDF };
    bool carry = false;

    wr16(cutscene_source, add16(rd16(offset_low), base, &carry));
    wr8(cutscene_source + 2, add8(rd8(offset_bank), BASE_BANK, &carry));
    wr16(cutscene_target, to);
    wr8(cutscene_scratch_4, WORK_BANK);
    wr16(cutscene_scratch_5, 0x0800);
    CutsceneCopyWords();
}

/* Sends the finished picture words to video memory. */
static void send_picture(u16 size, u16 vram_place)
{
    wr16(cutscene_source, PICTURE_PLACE);
    wr8(cutscene_source + 2, WORK_BANK);
    wr8(cutscene_scratch_4, 0);
    wr8(cutscene_scratch_4 + 1, 0);
    wr16(cutscene_target, size);
    CutsceneVideoCopy(vram_place);
}

/* Copies the tile numbers of 32 cells to every other byte of a row of the picture words. The row's place
   is at $E7 and goes on by a row; $E1 counts. Hands back where the next row is read. */
static u16 lay_map_row(u32 map, u16 from)
{
    u16 to;

    wr8(cutscene_scratch_1 + 1, PIECE_SIDE);
    to = rd16(cutscene_source);
    do {
        wr8(mode7_picture_words + to, rd8(map + from));
        from++;
        to += 2;
    } while (dec8(cutscene_scratch_1 + 1) != 0);
    wr16(cutscene_source, (u16)(rd16(cutscene_source) + MAP_ROW));
    return from;
}

/*
 * @routine F0:61FF CutsceneGroundLoad
 * WHAT IT DOES: Builds the march's ground, a mode 7 picture, and puts it in video memory.
 * HOW: Three blocks of 64 tiles from the field's map graphics are laid one after another at $7F:9800. The
 * picture is made in two halves, 128 tiles each and the same map in both, and each is sent as 16 KB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneGroundLoad(void)
{
    enum { TILES = 0x9800, HALF_TILES = 128, HALF = 0x4000 };

    CutsceneMarchGraphics();
    fetch_tiles(map_graphics_offsets + 102, map_graphics_offsets + 104, 0xDB00, 0x9800);
    fetch_tiles(map_graphics_offsets + 93, map_graphics_offsets + 95, 0xE300, 0xA000);
    fetch_tiles(map_graphics_offsets + 96, map_graphics_offsets + 98, 0xDB00, 0xA800);

    wr8(ground_tile_number, 0);
    wr8(ground_tile_number + 1, 0);
    wr8(cutscene_scratch_4, HALF_TILES);
    CutsceneGroundTiles(WORK_BANK, TILES);
    CutsceneGroundLayMap();
    send_picture(HALF, 0x0000);

    wr16(ground_tile_number, HALF_TILES);
    wr8(cutscene_scratch_4, HALF_TILES);
    CutsceneGroundTiles(WORK_BANK, TILES + 0x1000);
    CutsceneGroundLayMap();
    send_picture(HALF, 0x2000);
}

/*
 * @routine F0:62CC CutsceneCopyWords
 * WHAT IT DOES: Copies a block of memory.
 * HOW: Word by word from the pointer at $E7 to the one at $EB, as many bytes as $EF says. The number has to
 * be even and not 0.
 * WAITS: no.
 * Entry: $E7, $EB and $EF. Exit: nothing.
 */
void CutsceneCopyWords(void)
{
    u16 i = rd16(zero_word);

    do {
        u16 word = rd16(rd24(cutscene_source) + i);

        wr16(rd24(cutscene_target) + i, word);
        i += 2;
    } while (i != rd16(cutscene_scratch_5));
}

/*
 * @routine F0:62DD CutsceneGroundLayMap
 * WHAT IT DOES: Lays the ground's map: eight pieces of 32 by 32 tiles, four across and two down.
 * HOW: A table tells for each piece where in the unpacked maps it comes from and where it goes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneGroundLayMap(void)
{
    enum { PIECES = 8, PIECE_ENTRY = 4 };
    u16 piece;

    for (piece = 0; piece != PIECES * PIECE_ENTRY; piece += PIECE_ENTRY) {
        u16 from = rd16(ground_map_pieces + piece);

        wr16(cutscene_source, rd16(ground_map_pieces + piece + 2));
        CutsceneGroundLayPiece(from);
    }
}

/*
 * @routine F0:631B CutsceneGroundLayPiece
 * WHAT IT DOES: Lays one piece of the ground's map, 32 by 32 tiles.
 * HOW: The tile numbers go to every other byte, and each row starts a whole map row after the last.
 * WAITS: no.
 * Entry: where the piece starts, counted from $7F:0BC0; where it goes, counted from $7F:B800, in $E7.
 * Exit: nothing.
 */
void CutsceneGroundLayPiece(u16 from)
{
    wr8(cutscene_scratch_1, PIECE_SIDE);
    do {
        from = lay_map_row(march_ground_maps, from);
    } while (dec8(cutscene_scratch_1) != 0);
}

/*
 * @routine F0:6348 CutsceneGroundTiles
 * WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles, a byte to a dot, with a row of colours each.
 * HOW: A table gives every tile its row of colours, which goes into bits 4 and 5 of each dot; colour 0
 * stays 0, the see-through one. The dots go to every other byte of the picture words.
 * WAITS: no.
 * Entry: the bank and address of the tiles; the first tile's place in the table in $E4, the number of tiles
 * in $ED. Exit: nothing.
 */
void CutsceneGroundTiles(u8 bank, u16 tiles)
{
    u16 to = 0;

    wr8(cutscene_source + 2, bank);
    wr16(cutscene_source, tiles);
    do {
        wr8(cutscene_pieces_left, 8);
        do {
            int left;

            take_tile_row();
            for (left = 8; left != 0; left--) {
                u8 dot = next_dot();

                if (dot != 0) {
                    u16 tile;
                    u8 colours;

                    wr8(cutscene_scratch_1, dot);
                    tile = rd16(ground_tile_number);
#if JP
                    colours = rd8(ground_tile_colours_jp + tile);
#else
                    colours = rd8(ground_tile_colours + tile);
#endif
                    dot = (u8)((colours << 4 & 0x30) | rd8(cutscene_scratch_1));
                }
                wr8(mode7_picture_words + 1 + to, dot);
                to += 2;
            }
            wr16(cutscene_source, (u16)(rd16(cutscene_source) + 2));
        } while (dec8(cutscene_pieces_left) != 0);
        inc16(ground_tile_number);
        wr16(cutscene_source, (u16)(rd16(cutscene_source) + 0x10));
    } while (dec8(cutscene_scratch_4) != 0);
}

/*
 * @routine F0:6BE5 CutsceneShrinkLoad
 * WHAT IT DOES: Builds the shrinking picture and puts it in video memory.
 * HOW: Unpacks tiles and map from D9:4E96 to $7F:0000, takes the first 62 tiles aside, turns 64 into mode 7
 * tiles (the last two are whatever follows), lays the map over them and sends 8 KB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkLoad(void)
{
    enum { PACKED = 0xD94E96, TILES = 0x9800 };

    wr16(cutscene_unpack_from, PTR(PACKED));
    wr8(cutscene_unpack_from + 2, BANK(PACKED));
    wr16(cutscene_unpack_to, 0x0000);
    wr8(cutscene_unpack_to + 2, WORK_BANK);
    (void)BattleGfxUnpack();

    wr16(cutscene_source, 0x0000);
    wr8(cutscene_source + 2, WORK_BANK);
    wr16(cutscene_target, TILES);
    wr8(cutscene_scratch_4, WORK_BANK);
    wr16(cutscene_scratch_5, 0x07C0);
    CutsceneCopyWords();

    wr8(cutscene_scratch_4, 64);
    CutsceneShrinkTiles(WORK_BANK, TILES);
    CutsceneShrinkLayMap();
    send_picture(0x2000, 0x0000);
}

/*
 * @routine F0:6C3D CutsceneShrinkLayMap
 * WHAT IT DOES: Lays the shrinking picture's map: 32 tiles across and 10 down, in the upper left corner.
 * HOW: Sets the tile numbers of 32 whole rows to 0 first. The map lies behind the tiles, at $7F:07C0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneShrinkLayMap(void)
{
    enum { ROWS = 10 };
    u16 from = 0;
    u16 i;

    for (i = 0; i != 32 * MAP_ROW; i += 2) {
        wr8(mode7_picture_words + i, 0);
    }
    wr16(cutscene_source, 0);
    wr8(cutscene_scratch_1, ROWS);
    do {
        from = lay_map_row(shrink_picture_map, from);
    } while (dec8(cutscene_scratch_1) != 0);
}

/*
 * @routine F0:6C7A CutsceneShrinkTiles
 * WHAT IT DOES: Turns tiles of 16 colours into mode 7 tiles, a byte to a dot.
 * HOW: As for the ground, but all tiles use the first row of colours.
 * WAITS: no.
 * Entry: the bank and address of the tiles; the number of tiles in $ED. Exit: nothing.
 */
void CutsceneShrinkTiles(u8 bank, u16 tiles)
{
    u16 to = 0;

    wr8(cutscene_source + 2, bank);
    wr16(cutscene_source, tiles);
    do {
        wr8(cutscene_pieces_left, 8);
        do {
            int left;

            take_tile_row();
            for (left = 8; left != 0; left--) {
                wr8(mode7_picture_words + 1 + to, next_dot());
                to += 2;
            }
            wr16(cutscene_source, (u16)(rd16(cutscene_source) + 2));
        } while (dec8(cutscene_pieces_left) != 0);
        wr16(cutscene_source, (u16)(rd16(cutscene_source) + 0x10));
    } while (dec8(cutscene_scratch_4) != 0);
}
