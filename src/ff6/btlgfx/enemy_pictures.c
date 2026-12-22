/* Enemy pictures: unpacked from ROM into work RAM and sent to video memory, as tiles or for mode 7. */
#include "ff6.h"

/* Tiles are put together at $AE3F in work RAM, 16 to a row of 512 bytes. The mode 7
   picture is made at $7F:C400: the map in the low bytes, the pixels in the high ones,
   128 squares or 256 bytes to a row. */
enum {
    WORK_RAM = 0x7E,
    PICTURE_RAM = 0x7F,
    PICTURE_ENTRY = 5,    /* bytes of a picture's entry at D2:7000 */
    MODE7_ROW = 0x100,
    MODE7_BLANK = 0x3F,   /* the last tile, which stays empty */
    TILE_BYTES = 0x20
};

/* Sends the picture in work RAM to video memory. The high byte of A goes along. */
static u16 send_tiles(u16 a, u16 bytes, u16 vram)
{
    wr16(display_scratch_1, bytes);
    return BattleGfxSendInPieces(W(HI(a), WORK_RAM), PTR(tile_work_buffer), vram);
}

/* Draws a picture into work RAM; what A holds afterwards. */
static u16 draw_picture(u16 picture)
{
#if JP
    return BattleGfxDrawPicture(picture, picture);
#else
    return BattleGfxDrawPictureKeepNumber(picture);
#endif
}

/*
 * @routine C1:2360 BattleGfxMapMode7Picture
 * WHAT IT DOES: Unpacks an enemy's tiles and lays them out as a mode 7 map at its usual
 * place, one row down from the top.
 * HOW: Runs on into BattleGfxLayMode7Map with $7F:C500.
 * WAITS: no.
 * Entry: the picture's data is set up by BattleGfxFindSinglePicture. Exit: nothing.
 */
void BattleGfxMapMode7Picture(void)
{
    BattleGfxLayMode7Map(0xC500);
}

/*
 * @routine C1:2363 BattleGfxLayMode7Map
 * WHAT IT DOES: Unpacks an enemy's tiles side by side and writes a mode 7 map that puts
 * them where they belong in the picture.
 * HOW: The picture's template says bit by bit which squares hold a tile. Each one that
 * does is unpacked and gets the next tile number, each other one the blank tile. Unlike
 * the drawing for normal modes, empty squares take no room among the tiles. $18 is the
 * next tile number, $1A the place in the map row, $1C the tiles of this row, $61 where
 * the row's tiles go. The map uses every other byte, as mode 7 has it.
 * WAITS: no.
 * Entry: y = the map's place in bank $7F. Exit: nothing.
 */
void BattleGfxLayMode7Map(u16 y)
{
    wr16(display_scratch_3, y);
    wr8(display_scratch_4, PICTURE_RAM);
    wr8(display_scratch_5, 0);
    wr16(display_scratch_6, 0);
    do {
        u16 tile_place = rd16(zero_word);
        u16 row_bytes, map;

        wr8(display_scratch_7, 0);
        do {
            bool filled = BattleGfxNextShapeBit(0);
            u16 square;
            u8 tile = MODE7_BLANK;

            if (filled) {
                tile_place = BattleGfxCopyTile(tile_place).y;
            }
            square = rd16(display_scratch_6);
            if (filled) {
                tile = rd8(display_scratch_5);
            }
            map = rd24(display_scratch_3) & 0xFFFF;
            wr8((rd24(display_scratch_3) & 0xFF0000) + map + square, tile);
            wr16(display_scratch_6, square + 2);
            if (filled) {
                inc8(display_scratch_5);
                inc8(display_scratch_7);
            }
        } while (dec8(picture_columns_left) != 0);

        wr8(shape_bits_left, 0);
        wr8(picture_columns_left, rd8(picture_width));
        row_bytes = rd8(display_scratch_7) * TILE_BYTES;
        wr16(display_scratch_7, row_bytes);
        wr16(display_scratch_3, rd16(display_scratch_3) + MODE7_ROW);
        wr16(enemy_picture_row_at, rd16(enemy_picture_row_at) + row_bytes);
        wr16(display_scratch_6, 0);
    } while (dec8(picture_height) != 0);
}

/*
 * @routine C1:23CC BattleGfxPreparePicture
 * WHAT IT DOES: Gets everything ready to unpack one picture into work RAM.
 * HOW: Clears the work RAM, finds the picture's entry and reads its template.
 * WAITS: no.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxPreparePicture(u16 x)
{
    wr16(display_scratch_1, x);
    (void)BattleGfxClearPictureBuffer();
    BattleGfxFindSinglePicture();
    (void)BattleGfxReadPictureSize();
}

/*
 * @routine C1:23D7 BattleGfxSendMode7Picture
 * WHAT IT DOES: Turns the 63 tiles in work RAM into mode 7 pixels and sends them, with
 * their map, to the start of video memory.
 * HOW: C2:C027 writes the pixels into the high bytes at $7F:C400, between the map's low
 * bytes; then 8 KB go out at once.
 * WAITS: for the frame interrupt, which takes the 8 KB a kilobyte a frame.
 * Entry: the tiles at $AE3F, the map at $7F:C400. Exit: nothing.
 */
void BattleGfxSendMode7Picture(void)
{
    u16 a;

    wr8(display_scratch_3, MODE7_BLANK);
    a = BattleGfxTilesForMode7(WORK_RAM, PTR(tile_work_buffer));
    wr16(display_scratch_1, 0x2000);
    (void)BattleGfxSendInPieces(W(HI(a), PICTURE_RAM), 0xC400, 0x0000);
}

/*
 * @routine C1:23F4 BattleGfxShowMode7Enemy
 * WHAT IT DOES: Puts an enemy's picture into video memory for mode 7, so that it can be
 * turned and scaled.
 * HOW: Prepares it, lays the map, sends both.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowMode7Enemy(u16 x)
{
    BattleGfxPreparePicture(x);
    BattleGfxMapMode7Picture();
    BattleGfxSendMode7Picture();
}

/* Takes one square of the mode 7 map elsewhere and leaves a blank one. */
static void move_square(u32 from, u32 to)
{
    wr8(to, rd8(from));
    wr8(from, MODE7_BLANK);
}

/*
 * @routine C1:23FE BattleGfxShowMode7EnemyFolded
 * WHAT IT DOES: Like BattleGfxShowMode7Enemy, for a picture whose right half belongs
 * under its left half.
 * HOW: Lays the map six rows down, at $7F:CA00, then moves the eight squares from the
 * ninth on in each of the first four rows to the start of the four rows below.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowMode7EnemyFolded(u16 x)
{
    BattleGfxPreparePicture(x);
    BattleGfxLayMode7Map(0xCA00);
    for (u16 square = 0; square != 0x10; square += 2) {
        move_square(layer1_frame_maps + 1552 + square, layer1_frame_maps + 2560 + square);
        move_square(layer1_frame_maps + 1808 + square, layer1_frame_maps + 2816 + square);
        move_square(layer1_frame_maps + 2064 + square, layer1_frame_maps + 3072 + square);
        move_square(layer1_frame_maps + 2320 + square, layer1_frame_maps + 3328 + square);
    }
    BattleGfxSendMode7Picture();
}

/*
 * @routine C1:2446 BattleGfxShowPictureLowFar
 * WHAT IT DOES: Draws an enemy's picture and sends 6 KB of it to the start of video
 * memory; for calls from other banks.
 * HOW: The two versions name the near routine differently, it does the same.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowPictureLowFar(u16 x)
{
#if JP
    BattleGfxShowPicture(x);
#else
    BattleGfxShowPictureLow(x);
#endif
}

/*
 * @routine C1:244A BattleGfxShowPicture
 * WHAT IT DOES: Draws an enemy's picture in work RAM and sends it to video memory. In
 * the US version 5 KB go to $2400; in the Japanese version this is the routine for the
 * other place, 6 KB to $0000.
 * HOW: Draws, then runs on into BattleGfxSendPictureTiles.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowPicture(u16 x)
{
    u16 a = draw_picture(x);

    BattleGfxSendPictureTiles(a, VER(0x1400, 0x1800), VER(0x2400, 0x0000));
}

#if !JP
/*
 * @routine C1:2455 BattleGfxShowPictureLow
 * WHAT IT DOES: Draws an enemy's picture and sends 6 KB of it to the start of video memory.
 * HOW: Draws, then runs on into BattleGfxSendPictureTiles.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowPictureLow(u16 x)
{
    u16 a = BattleGfxDrawPictureKeepNumber(x);

    BattleGfxSendPictureTiles(a, 0x1800, 0x0000);
}
#endif

/*
 * @routine C1:245E BattleGfxSendPictureTiles
 * WHAT IT DOES: Sends the picture in work RAM to video memory.
 * HOW: Hands place and size to the sender. The Japanese version always sends to $0000.
 * WAITS: for the frame interrupt, a kilobyte a frame.
 * Entry: a = high byte always 0, x = how many bytes, y = where to in video memory (US).
 * Exit: nothing.
 */
void BattleGfxSendPictureTiles(u16 a, u16 x, u16 y)
{
#if JP
    y = 0x0000;
#endif
    (void)send_tiles(a, x, y);
}

/*
 * @routine C1:2468 BattleGfxShowPicture18F
 * WHAT IT DOES: Draws picture $18F and sends its first 2 KB to $2000 of video memory.
 * HOW: Like the others, with number, place and size fixed.
 * WAITS: for the frame interrupt, two kilobytes.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxShowPicture18F(void)
{
    u16 a = draw_picture(0x018F);

    (void)send_tiles(a, 0x0800, 0x2000);
}

/*
 * @routine C1:247F BattleGfxShowPictureHighFar
 * WHAT IT DOES: Draws an enemy's picture and sends 5 KB of it to $2400 of video memory;
 * for calls from other banks.
 * HOW: The two versions name the near routine differently, it does the same.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowPictureHighFar(u16 x)
{
#if JP
    BattleGfxShowPictureHigh(x);
#else
    BattleGfxShowPicture(x);
#endif
}

#if JP
/*
 * @routine_jp C1:245C BattleGfxShowPictureHigh
 * WHAT IT DOES: Draws an enemy's picture and sends 5 KB of it to $2400 of video memory.
 * HOW: What C1:244A does in the US version.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: x = number of the picture. Exit: nothing.
 */
void BattleGfxShowPictureHigh(u16 x)
{
    u16 a = BattleGfxDrawPicture(x, x);

    (void)send_tiles(a, 0x1400, 0x2400);
}
#endif

#if !JP
/*
 * @routine C1:2483 BattleGfxDrawPictureKeepNumber
 * WHAT IT DOES: Draws an enemy's picture in work RAM and has its number handed back,
 * which one caller compares afterwards.
 * HOW: Runs on into BattleGfxDrawPicture, which pulls the number pushed here.
 * WAITS: no.
 * Entry: x = number of the picture. Exit: what the drawing leaves in A.
 */
u16 BattleGfxDrawPictureKeepNumber(u16 x)
{
    return BattleGfxDrawPicture(x, x);
}
#endif

/*
 * @routine C1:2484 BattleGfxDrawPicture
 * WHAT IT DOES: Draws an enemy's picture in work RAM: clears the room, finds the
 * picture, reads its template and unpacks its tiles.
 * HOW: The number goes to $10 for BattleGfxFindSinglePicture. The US version pulls the number its
 * caller pushed back into X; the Japanese one does not.
 * WAITS: no.
 * Entry: x = number of the picture, s1 = the number once more (US).
 * Exit: A as the unpacking leaves it.
 */
u16 BattleGfxDrawPicture(u16 x, u16 s1)
{
    (void)s1;
    wr16(display_scratch_1, x);
    (void)BattleGfxClearPictureBuffer();
    BattleGfxFindSinglePicture();
    return BattleGfxBuildPicture(BattleGfxReadPictureSize());
}

#if !JP
/*
 * @routine C1:24C0 BattleGfxShowPictureOrNone
 * WHAT IT DOES: Draws an enemy's picture and sends it to the start of video memory; the
 * number $FFFF sends an empty picture.
 * HOW: Draws first in either case and clears the work RAM again for $FFFF.
 * WAITS: for the frame interrupt, eight kilobytes.
 * Entry: x = number of the picture, $FFFF for none. Exit: nothing.
 */
void BattleGfxShowPictureOrNone(u16 x)
{
    u16 a = BattleGfxDrawPictureKeepNumber(x);

    if (x == 0xFFFF) {
        BattleGfxShowEmptyPicture(x);
        return;
    }
    BattleGfxSendWholePicture(a);
}
#endif

/*
 * @routine C1:24C8 BattleGfxShowEmptyPicture
 * WHAT IT DOES: US: clears the picture in work RAM and sends the empty one. Japanese:
 * the entry from other banks that draws a picture and sends it, with no case for none.
 * HOW: Runs on into BattleGfxSendWholePicture.
 * WAITS: for the frame interrupt, eight kilobytes.
 * Entry: x = number of the picture (used by the Japanese version alone). Exit: nothing.
 */
void BattleGfxShowEmptyPicture(u16 x)
{
#if JP
    u16 a = BattleGfxDrawPicture(x, x);
#else
    u16 a = BattleGfxClearPictureBuffer();

    (void)x;
#endif
    BattleGfxSendWholePicture(a);
}

/*
 * @routine C1:24CB BattleGfxSendWholePicture
 * WHAT IT DOES: Sends all 8 KB of the picture in work RAM to the start of video memory.
 * HOW: Place and size for the sender.
 * WAITS: for the frame interrupt, eight kilobytes.
 * Entry: a = high byte always 0. Exit: nothing.
 */
void BattleGfxSendWholePicture(u16 a)
{
    (void)send_tiles(a, 0x2000, 0x0000);
}

/*
 * @routine C1:24DC BattleGfxReadPictureSize
 * WHAT IT DOES: Reads the picture's template and keeps its width and height in tiles at
 * $616B and $616C for whoever places the picture.
 * HOW: The template reader measures them.
 * WAITS: no.
 * Entry: the picture found. Exit: the height in the low byte of A.
 */
u16 BattleGfxReadPictureSize(void)
{
    u16 a = BattleGfxReadShape();
    u8 height;

    wr8(shown_picture_width, rd8(picture_width));
    height = rd8(picture_height);
    wr8(shown_picture_height, height);
    return W(HI(a), height);
}

/*
 * @routine C1:24EC BattleGfxFindSinglePicture
 * WHAT IT DOES: Takes a picture's entry apart: where its tiles are in ROM, how they are
 * packed, its colours and its template.
 * HOW: Entries of five bytes at D2:7000. The first word is the place of the tiles in
 * units of 8 bytes, its top bit says three bits a pixel instead of four. The next two
 * bytes, high one first, hold the number of the colours in their low ten bits, bit 6
 * of the high one is bit 8 of the template's number and bit 7 asks for a template of 16
 * by 16. The last byte is the rest of the template's number. The place to draw at comes
 * from the seventh list at C2:D01A, whose first entry is one picture alone. The US
 * version looks for number $FFFF, meaning none, but adds the number once more after
 * setting it to 0, so that it reads an entry far past the table; its caller throws that
 * picture away.
 * WAITS: no.
 * Entry: $10 = number of the picture. Exit: $61 = where to draw, $64 = 24-bit place of
 * the tiles, $81A8 to $81AC the entry, $8256 the greatest width and height.
 */
void BattleGfxFindSinglePicture(void)
{
    enum { ONE_PICTURE = 6 };
    u16 number = rd16(display_scratch_1);
    u16 entry;
    u8 shape;

#if !JP
    if (number == 0xFFFF) {
        number = 0;
    }
#endif
    entry = number * (PICTURE_ENTRY - 1);
    entry += rd16(display_scratch_1);
    number = rd16(enemy_pictures + 2 + entry);
    wr16(picture_colours, (W(LO(number), HI(number)) & 0x03FF) << 4);
    wr16(picture_tiles_at, rd16(enemy_pictures + entry) & 0x7FFF);

    wr8(picture_flags, rd8(enemy_pictures + 1 + entry) & 0x80);
    shape = rd8(enemy_pictures + 2 + entry) >> 1;
    shape |= rd8(picture_flags);
    wr8(picture_flags, shape);
    wr8(picture_shape + 1, shape >> 5 & 1);
    wr8(picture_shape, rd8(enemy_pictures + 4 + entry));

    wr8(display_scratch_3, BANK(formation_layout_addresses));
    wr16(display_scratch_2, rd16(formation_layout_addresses + ONE_PICTURE * 2));
    wr16(enemy_picture_row_at, rd16(rd24(display_scratch_2)) + PTR(tile_work_buffer));
    inc16(display_scratch_2);
    inc16(display_scratch_2);
    wr16(picture_width_limit, rd16(rd24(display_scratch_2)));
    wr16(enemy_picture_tiles, rd16(picture_tiles_at) << 3);
    wr16(picture_read_place, 0);
    wr8(enemy_picture_tiles + 2, rd8(picture_tiles_at + 1) >> 5);
    BattleGfxAddPictureBase();
}

/*
 * @routine C1:2579 BattleGfxDrawFormation
 * WHAT IT DOES: Draws the pictures of all the enemies of a formation in work RAM.
 * HOW: Clears the room and the lists of their colours, then goes through the six places;
 * $FF in the high byte of an enemy's number means nobody. Each one's place comes from
 * the formation's layout. Afterwards C2:B532 swaps in a special picture for one enemy.
 * WAITS: no.
 * Entry: nothing. Exit: 6 in the low byte of A.
 */
u16 BattleGfxDrawFormation(void)
{
    enum { ENEMIES = 6, NOBODY = 0xFF };
    u16 a = 0;

    (void)BattleGfxClearPictureBuffer();
    for (u16 i = 0; i != ENEMIES * 2; i++) {
        wr8(enemy_palette_numbers + i, 0xFF);
        wr8(palettes_in_use + i, 0xFF);
    }
    wr8(picture_enemy_loop, 0);
    do {
        u16 enemy = W(HI(a), rd8(picture_enemy_loop) << 1);

        if (rd8(formation_enemy_numbers + 1 + enemy) != NOBODY) {
            BattleGfxFindPicture(W(HI(a), rd8(picture_enemy_loop)));
            a = BattleGfxReadEnemyShape();
            (void)BattleGfxBuildPicture(a);
            a = BattleGfxEnemyFromBackground(enemy);
        }
        inc8(picture_enemy_loop);
    } while (rd8(picture_enemy_loop) != ENEMIES);
    return W(HI(a), ENEMIES);
}

/*
 * @routine C1:25BE BattleGfxSendFormation
 * WHAT IT DOES: Sends the enemies' pictures to $3000 of video memory while the battle
 * runs.
 * HOW: 8 KB through the sender.
 * WAITS: for the frame interrupt, eight kilobytes.
 * Entry: a = high byte always 0. Exit: what the sender leaves.
 */
u16 BattleGfxSendFormation(u16 a)
{
    return send_tiles(a, 0x2000, 0x3000);
}

/*
 * @routine C1:25CE BattleGfxSendFormationAtOnce
 * WHAT IT DOES: Sends the enemies' pictures to $3000 of video memory in one go, for when
 * the screen is off.
 * HOW: One DMA of 8 KB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSendFormationAtOnce(void)
{
    wr16(battle_nmi_scratch_6, 0x2000);
    BattleGfxSendToVideo(WORK_RAM, PTR(tile_work_buffer), 0x3000);
}
