/* Bringing in the enemies' pictures and colours when a battle opens or its enemies change. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    ENEMIES = 6,
    TILE_BYTES = 0x20,       /* a tile of 16 colours */
    TILE_ROW_BYTES = 0x0200, /* 16 tiles */
    FEW_COLOURS = 0x80,      /* $81AC: tiles of 8 colours, 24 bytes each */
    LARGE_SHAPE = 0x40,      /* $81AC: a shape of 16 by 16 tiles, not 8 by 8 */
    NO_ENEMY = 0xFFFF,
    BIG_ENEMY = 0x0106
};

/* The low byte of the shape row that is being read off: one place, 48 bytes lower in the
   Japanese version like its neighbours. */
#define SHAPE_ROW_LOW VER(shape_row_low, member_colours_plain + 162)

/*
 * @routine C1:2014 BattleGfxClearPictureBuffer
 * WHAT IT DOES: Clears the 8192 bytes at $AE3F where enemies' tiles are put together.
 * HOW: Both halves side by side.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxClearPictureBuffer(void)
{
    u16 i;

    for (i = 0; i != 0x1000; i++) {
        wr8(tile_work_buffer + i, 0);
        wr8(tile_work_buffer + 4096 + i, 0);
    }
    return 0;
}

/*
 * @routine C1:2023 BattleGfxCentrePicture
 * WHAT IT DOES: Works out how far into an enemy's tile space a replacing picture begins, so
 * that it stands in the middle at the foot of the old one.
 * HOW: The old picture's width and height in tiles look up two tables, C2:BB70 for the
 * tiles to skip across and C2:BB92 for the rows; both are in bytes and are added at $0026.
 * WAITS: no.
 * Entry: the enemy's number at $81A7; the high byte of A, always 0, goes into the index.
 * Exit: the offset at $0026.
 */
void BattleGfxCentrePicture(u16 a)
{
    u16 enemy = W(HI(a), (u8)(rd8(picture_enemy) << 1));
    u16 size, offset;

    size = rd16(enemy_size_tiles + enemy);
    wr16(display_scratch_10, size);
    wr16(display_scratch_12, rd16(changed_picture_across + (u16)((size & 0x00FF) << 1)));
    size = rd16(display_scratch_10 + 1) & 0x00FF;
    offset = rd16(changed_picture_down + (u16)(size << 1));
    offset += rd16(display_scratch_12);
    wr16(display_scratch_12, offset);
}

/*
 * @routine C1:204E BattleGfxFindPicture
 * WHAT IT DOES: Looks up an enemy's picture: where its tiles are in ROM, its shape and its
 * palette, and where in the buffer the tiles go.
 * HOW: The record of five bytes at D2:7000 by the enemy's number: the tiles' place in units
 * of eight bytes and in bit 15 whether they have few colours; then the large shape's flag,
 * the shape number's ninth bit and the ten bit palette number, high byte first; then the
 * shape's low byte. $62C2 marks an enemy that has been changed into something else: it gets
 * the record at $0816 and its old size places it. Where the tiles go and how large they may
 * be is in a list for the formation's layout at $2000, four bytes to an enemy.
 * WAITS: no.
 * Entry: the enemy's place in the formation, 0 to 5. Exit: $81A8 to $81AC the record, $0061
 * the tiles' destination, $0064 their source, $8256 the largest width and height, $8254 0,
 * the palette's number in the list at $8117.
 */
void BattleGfxFindPicture(u16 a)
{
    enum { CHANGED_RECORD = 0x0816, LAYOUT_BANK = 0xC2 };
    u16 enemy, record, v;
    u8 bits, changed;
    bool c;

    wr8(picture_enemy, LO(a));
    enemy = W(HI(a), (u8)(LO(a) << 1));
    wr16(display_scratch_12, 0);
    record = (u16)(rd16(formation_enemy_numbers + enemy) << 2);
    record += rd16(formation_enemy_numbers + enemy);
    v = rd16(enemy_pictures + 2 + record);
    wr16(display_scratch_4, W(LO(v), HI(v)) & 0x03FF);

    v = rd8(picture_enemy);
    changed = rd8(enemy_changed + v);
    if (changed != 0) {
        BattleGfxCentrePicture(changed);
        record = CHANGED_RECORD;
    }

    wr16(picture_tiles_at, rd16(enemy_pictures + record) & 0x7FFF);
    wr8(picture_flags, rd8(enemy_pictures + 1 + record) & FEW_COLOURS);
    bits = rd8(enemy_pictures + 2 + record) >> 1;
    bits |= rd8(picture_flags);
    wr8(picture_flags, bits);
    wr8(picture_shape + 1, bits >> 5 & 1);
    wr8(picture_shape, rd8(enemy_pictures + 4 + record));

    wr16(display_scratch_1, (u8)(rd8(picture_enemy) << 2));
    wr8(display_scratch_3, LAYOUT_BANK);
    v = (u8)(rd8(formation_layout) << 1);
    v = rd16(formation_layout_addresses + v);
    v += rd16(display_scratch_1);
    wr16(display_scratch_2, v);
    c = false;
    v = add16(rd16(rd24(display_scratch_2)), PTR(tile_work_buffer), &c);
    v = add16(v, rd16(display_scratch_12), &c);
    wr16(enemy_picture_row_at, v);
    inc16(display_scratch_2);
    inc16(display_scratch_2);
    wr16(picture_width_limit, rd16(rd24(display_scratch_2)));

    wr16(enemy_picture_tiles, (u16)(rd16(picture_tiles_at) << 3));
    wr16(picture_read_place, 0);
    wr16(enemy_palette_numbers + enemy, rd16(display_scratch_4));
    wr8(enemy_picture_tiles + 2, rd8(picture_tiles_at + 1) >> 5);
    BattleGfxAddPictureBase();
}

/*
 * @routine C1:20FF BattleGfxAddPictureBase
 * WHAT IT DOES: Makes a picture's offset into its address in ROM.
 * HOW: Adds E9:7000, where the enemies' tiles begin, to the three bytes at $0064.
 * WAITS: no.
 * Entry: the offset in place. Exit: the address there.
 */
void BattleGfxAddPictureBase(void)
{
    enum { ENEMY_TILES = 0xE97000 };
    bool c = false;

    wr8(enemy_picture_tiles, add8(rd8(enemy_picture_tiles), LO(ENEMY_TILES), &c));
    wr8(enemy_picture_tiles + 1, add8(rd8(enemy_picture_tiles + 1), HI(ENEMY_TILES), &c));
    wr8(enemy_picture_tiles + 2, add8(rd8(enemy_picture_tiles + 2), BANK(ENEMY_TILES), &c));
}

/*
 * @routine C1:2113 BattleGfxReadEnemyShape
 * WHAT IT DOES: Reads an enemy's shape and keeps its size.
 * HOW: The size goes to $812F, two bytes to an enemy, and a byte of the enemy's own from the
 * table at CF:3600, which is added to its lower edge, to $8057. Enemy $106 is always 16 by
 * 14 tiles. An enemy that was changed into something else ($62C2) keeps the size it had.
 * WAITS: no.
 * Entry: the enemy's place in the formation at $8258. Exit: 0, or for a changed enemy its
 * mark.
 */
u16 BattleGfxReadEnemyShape(void)
{
    enum { BIG_SIZE = 0x0E10 };
    u16 a = BattleGfxReadShape();
    u16 place, enemy, number;
    u8 changed;

    place = W(HI(a), rd8(picture_enemy_loop));
    changed = rd8(enemy_changed + place);
    if (changed != 0) {
        return W(HI(a), changed);
    }
    enemy = W(HI(a), (u8)(rd8(picture_enemy_loop) << 1));
    wr8(enemy_size_tiles + enemy, rd8(picture_width));
    wr8(enemy_size_tiles + 1 + enemy, rd8(picture_height));
    number = rd16(formation_enemy_numbers + enemy);
    if (number == BIG_ENEMY) {
        wr16(enemy_size_tiles + enemy, BIG_SIZE);
    }
    wr16(enemy_foot_offset + enemy, rd16(enemy_foot_offsets + number) & 0x00FF);
    return 0;
}

/*
 * @routine C1:2153 BattleGfxReadShape
 * WHAT IT DOES: Fetches the shape of an enemy's picture, one bit for each tile that is not
 * empty, and measures it.
 * HOW: Shapes are 8 rows of 8 bits, or 16 rows of 16 for the large ones, in bank $D2 from
 * the addresses at D2:A820 and D2:A822. Each row becomes a word at $822D, its first byte
 * the left half. The height is the number of rows before the first empty one, the width
 * the last column any row uses; neither may be more than $8257 and $8256 allow. A shape
 * without a single tile would keep the column left at $0012.
 * WAITS: no.
 * Entry: the shape's number at $81AA, its flags at $81AC. Exit: the width at $8251 and
 * $8252, and in A; the height at $8253; the reading place at $824D and $824E set to 0.
 */
u16 BattleGfxReadShape(void)
{
    enum { SHAPE_BYTES = 0x20 };
    u16 i, from, row, column;
    u8 size;

    for (i = 0; i != SHAPE_BYTES; i++) {
        wr8(shape_rows + i, 0);
    }
    if (!(rd8(picture_flags) & LARGE_SHAPE)) {
        from = (u16)(rd16(picture_shape) << 3);
        from += rd16(small_shapes_address);
        i = rd16(zero_word);    /* always 0, here and below */
        do {
            wr8(shape_rows + i, rd8(enemy_shape_bank + from));
            i += 2;
            from++;
        } while (i != 0x10);
    } else {
        from = (u16)(rd16(picture_shape) << 5);
        from += rd16(large_shapes_address);
        i = rd16(zero_word);
        do {
            wr8(shape_rows + i, rd8(enemy_shape_bank + from));
            i++;
            from++;
        } while (i != SHAPE_BYTES);
    }

    i = rd16(zero_word);
    wr16(display_scratch_1, 0);
    do {
        row = rd16(shape_rows + i);
        if (row == 0) {
            break;
        }
        wr16(display_scratch_1, row | rd16(display_scratch_1));
        i += 2;
    } while (i != SHAPE_BYTES);

    column = rd16(zero_word);
    row = rd16(display_scratch_1);
    wr16(display_scratch_1, W(LO(row), HI(row)));
    do {
        row = rd16(display_scratch_1);
        wr16(display_scratch_1, (u16)(row << 1));
        if (row & 0x8000) {
            wr16(display_scratch_2, column);
        }
        column++;
    } while (column != 0x10);

    size = LO(i) >> 1;
    if (size >= rd8(picture_height_limit)) {
        size = rd8(picture_height_limit);
    }
    wr8(picture_height, size);
    size = (u8)(rd8(display_scratch_2) + 1);
    if (size >= rd8(picture_width_limit)) {
        size = rd8(picture_width_limit);
    }
    wr8(picture_width, size);
    wr8(picture_columns_left, size);
    wr8(shape_bits_left, 0);
    wr8(shape_row_next, 0);
    return size;
}

/*
 * @routine C1:21FD BattleGfxNextShapeBit
 * WHAT IT DOES: Reads the next bit of an enemy's shape: is there a tile here?
 * HOW: Every 16 bits, or when $824D was set to 0 for a new row, the next word of the shape
 * is taken to $8250 (left half) and the byte before it; $824E is its place in the shape.
 * Both bytes shift left, and the bit that falls out is the answer.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: carry set for a tile.
 */
bool BattleGfxNextShapeBit(u16 a)
{
    u16 place;
    u8 left, bits, high;

    left = rd8(shape_bits_left);
    if (left == 0) {
        wr8(shape_bits_left, 0x10);
        place = W(HI(a), rd8(shape_row_next));
        wr8(shape_row_high, rd8(shape_rows + place));
        wr8(SHAPE_ROW_LOW, rd8(shape_rows + 1 + place));
        inc8(shape_row_next);
        inc8(shape_row_next);
    }
    dec8(shape_bits_left);
    bits = rd8(SHAPE_ROW_LOW);
    wr8(SHAPE_ROW_LOW, (u8)(bits << 1));
    high = rd8(shape_row_high);
    wr8(shape_row_high, (u8)(high << 1 | bits >> 7));
    return high >> 7;
}

/* Copies one word to where the pointer at $0010 stands and moves the pointer on. */
static void put_word(u16 word)
{
    wr16(AT(WORK_RAM, rd16(display_scratch_1)), word);
    inc16(display_scratch_1);
    inc16(display_scratch_1);
}

/*
 * @routine C1:2227 BattleGfxCopyTile
 * WHAT IT DOES: Copies an enemy's next tile from ROM into the buffer.
 * HOW: A tile of 16 colours is copied as it is, 32 bytes. One of 8 colours has 24: the
 * first 16 as they are, then eight single bytes that each get an empty byte for the fourth
 * plane. $8254 is how far into the picture the reading is.
 * WAITS: no.
 * Entry: Y is the tile's place in the row, the row begins at $0061. Exit: A is 0, Y the next
 * tile's place.
 */
struct r_a16_y16 BattleGfxCopyTile(u16 to)
{
    struct r_a16_y16 r;
    u16 from;

    wr16(display_scratch_1, (u16)(to + rd16(enemy_picture_row_at)));
    if (rd8(picture_flags) & FEW_COLOURS) {
        from = rd16(picture_read_place);
        wr16(picture_read_place, (u16)(from + 0x18));
        wr16(display_scratch_2, 8);
        do {
            put_word(rd16(rd24(enemy_picture_tiles) + from));
            from += 2;
        } while (dec16(display_scratch_2) != 0);
        wr16(display_scratch_2, 8);
        do {
            put_word(rd16(rd24(enemy_picture_tiles) + from) & 0x00FF);
            from++;
        } while (dec16(display_scratch_2) != 0);
    } else {
        from = rd16(picture_read_place);
        wr16(picture_read_place, (u16)(from + 0x20));
        wr16(display_scratch_2, 0x10);
        do {
            put_word(rd16(rd24(enemy_picture_tiles) + from));
            from += 2;
        } while (dec16(display_scratch_2) != 0);
    }
    r.a = 0;
    r.y = (u16)(to + TILE_BYTES);
    return r;
}

/*
 * @routine C1:2299 BattleGfxBuildPicture
 * WHAT IT DOES: Puts an enemy's picture together in the buffer, tile by tile.
 * HOW: Row by row, 16 tiles of space to a row: where the shape has a bit the next tile of
 * the picture is copied, elsewhere the space stays empty.
 * WAITS: no.
 * Entry: the shape and the size as C1:2153 leaves them, the high byte of A 0. Exit: 0.
 */
u16 BattleGfxBuildPicture(u16 a)
{
    struct r_a16_y16 r;
    u16 to;
    u8 width;

    do {
        to = rd16(zero_word);    /* always 0 */
        do {
            if (BattleGfxNextShapeBit(a)) {
                r = BattleGfxCopyTile(to);
                a = r.a;
                to = r.y;
            } else {
                to += TILE_BYTES;
                a = 0;
            }
        } while (dec8(picture_columns_left) != 0);
        wr8(shape_bits_left, 0);
        width = rd8(picture_width);
        wr8(picture_columns_left, width);
        wr16(enemy_picture_row_at, (u16)(rd16(enemy_picture_row_at) + TILE_ROW_BYTES));
        a = 0;
    } while (dec8(picture_height) != 0);
    return a;
}

/* Whether a palette is in the list of different ones, looking at the first `bytes` of it.
   `*at` is where it was found, or the end. */
static bool find_palette(u16 palette, u16 bytes, u16 *at)
{
    u16 i = rd16(zero_word);    /* always 0 */

    do {
        if (palette == rd16(palettes_in_use + i)) {
            *at = i;
            return true;
        }
        i += 2;
    } while (i != bytes);
    *at = i;
    return false;
}

/*
 * @routine C1:22D1 BattleGfxLoadEnemyPalettes
 * WHAT IT DOES: Loads the enemies' colours, each different palette once, and tells every
 * enemy which one is its own.
 * HOW: The numbers at $8117 are gathered without repeats at $8123. Only the first three of
 * them are loaded; an enemy whose palette is a fourth one gets the first. Each enemy's
 * bytes at $80DB, $80DC and $8100 become its palette times 2, $31 and $20. The colours, 32
 * bytes for two numbers of 16 each, go to the sprite palettes at $7F00.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadEnemyPalettes(void)
{
    enum { LOADED = 3 };
    u16 i, at, palette, from, to;

    wr16(display_scratch_1, 0);
    i = rd16(zero_word);
    do {
        palette = rd16(enemy_palette_numbers + i);
        if (palette != NO_ENEMY && !find_palette(palette, ENEMIES * 2, &at)) {
            at = rd16(display_scratch_1);
            wr16(palettes_in_use + at, palette);
            wr16(display_scratch_1, (u16)(at + 2));
        }
        i += 2;
    } while (i != ENEMIES * 2);

    i = rd16(zero_word);
    do {
        palette = rd16(enemy_palette_numbers + i);
        if (!find_palette(palette, LOADED * 2, &at)) {
            at = rd16(zero_word);
        }
        wr16(enemy_sprite_flags + i, at & 0xFFFE);
        wr16(enemy_layer + i, 0x0031);
        wr16(enemy_layer_looks + 1 + i, 0x0020);
        i += 2;
    } while (i != ENEMIES * 2);

    wr16(display_scratch_1, PTR(enemy_palettes));
    i = rd16(zero_word);
    do {
        from = (u16)(rd16(palettes_in_use + i) << 4);
        to = rd16(zero_word);
        do {
            wr16(AT(WORK_RAM, rd16(display_scratch_1)) + to, rd16(enemy_palette_colours + from));
            from += 2;
            to += 2;
        } while (to != 0x20);
        wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + 0x20));
        i += 2;
    } while (i != LOADED * 2);
}
