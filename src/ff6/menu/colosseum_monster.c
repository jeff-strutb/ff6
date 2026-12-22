/* The monster on the colosseum's screen: its tiles, its place on the ground and its colours. */
#include "ff6.h"

/*
 * A monster's picture is a stencil of 8 by 8 or 16 by 16 tiles, one bit a tile, and only the tiles
 * whose bit is set are kept in ROM, one after the other. The stencil's rows go to $7E:9D89, first row
 * last: one byte a row for a small picture, two for a large one. $99 is the stencil's bytes.
 */
enum { SMALL_BYTES = 8, LARGE_BYTES = 0x20, SMALL_SIDE = 8, LARGE_SIDE = 16 };
enum { TILE_WORDS = 16, PICTURE_BANK = 0xD2, MAP_ROW = 0x40, LARGE_PICTURE = 0x80 };

/*
 * @routine C3:AF00 MenuMonsterMap
 * WHAT IT DOES: Lays the monster's tiles into the first layer's tile map.
 * HOW: A square of 8 or 16 tiles a side, numbered on from tile 1 of palette 3, from the place at $91.
 * WAITS: no.
 * Entry: $91 is the place in work RAM, $99 the stencil's bytes. Exit: the carry
 * of the last step down, false for every place the picture has.
 */
bool MenuMonsterMap(void)
{
    enum { FIRST_TILE = 0x2C01, SMALL_TILES = 8, LARGE_TILES = 16 };
    bool passed;

    wr16(menu_scratch_bank_2, rd16(menu_saved_first_sum));
    if (rd8(menu_screen_value_1) == SMALL_BYTES) {
        wr16(menu_scratch_word_1, SMALL_TILES);
        wr16(menu_scratch_byte_1, SMALL_TILES);
    } else {
        wr16(menu_scratch_word_1, LARGE_TILES);
        wr16(menu_scratch_byte_1, LARGE_TILES);
    }
    wr8(menu_scratch_address_3, 0x7E);
    wr16(menu_scratch_address_1, FIRST_TILE);
    do {
        u16 left = rd16(menu_scratch_byte_1);
        u16 across = rd16(zero_word);

        do {
            u16 tile = rd16(menu_scratch_address_1);

            wr16(rd24(menu_scratch_bank_2) + across, tile);
            across = (u16)(across + 2);
            inc16(menu_scratch_address_1);
            left--;
        } while (left != 0);
        passed = false;
        wr16(menu_scratch_bank_2, add16(rd16(menu_scratch_bank_2), MAP_ROW, &passed));
    } while (dec16(menu_scratch_word_1) != 0);
    return passed;
}

/* The picture's place in ROM: $E9:7000 and 8 bytes for each step of the number at $E7. The high byte
   of the bank word, $F8, is whatever was there; only the low one is used. */
static void find_tiles(void)
{
    bool c = false;
    u16 sum;
    int turn;

    wr8(menu_digits, 0xE9);
    wr16(menu_scratch_word_3, 0x7000);
    wr16(menu_digits + 2, rd16(menu_scratch_address_1));
    wr16(menu_digits + 4, 0);
    for (turn = 0; turn < 3; turn++) {
        u16 low = rd16(menu_digits + 2);
        u16 high;

        wr16(menu_digits + 2, (u16)(low << 1));
        high = rd16(menu_digits + 4);
        wr16(menu_digits + 4, (u16)(high << 1 | low >> 15));
    }
    sum = rd16(menu_digits + 2);
    sum = add16(sum, rd16(menu_scratch_word_3), &c);
    wr16(menu_scratch_word_3, sum);
    sum = rd16(menu_digits + 4);
    sum = add16(sum, rd16(menu_digits), &c);
    wr16(menu_digits, sum);
}

/* The stencil's place in ROM, to $E0, and its bytes, to $E6 and $99. The number at $E9 gets its ninth
   bit from bit 6 of $F2. */
static void find_stencil(void)
{
    enum { SMALL_STENCILS_AT = 0xA820, LARGE_STENCILS_AT = 0xA822 };
    u8 bytes;
    u16 offset;

    if ((rd8(menu_scratch_word_1 + 1) & LARGE_PICTURE) == 0) {
        wr16(menu_scratch_byte_4, SMALL_STENCILS_AT);
        bytes = SMALL_BYTES;
    } else {
        wr16(menu_scratch_byte_4, LARGE_STENCILS_AT);
        bytes = LARGE_BYTES;
    }
    wr8(menu_scratch_row, bytes);
    wr8(menu_screen_value_1, bytes);
    wr8(menu_scratch_entry, PICTURE_BANK);
    wr8(menu_scratch_bank_1 + 1, (u8)((rd8(menu_scratch_word_1 + 1) & 0x40) >> 6));
    if ((rd8(menu_scratch_word_1 + 1) & LARGE_PICTURE) == 0) {
        offset = (u16)(rd16(menu_scratch_bank_1) << 3);
    } else {
        offset = (u16)(rd16(menu_scratch_bank_1) << 5);
    }
    wr16(menu_scratch_byte_1, (u16)(offset + rd16(rd24(menu_scratch_byte_4))));
    wr8(menu_scratch_byte_3, PICTURE_BANK);
}

/*
 * @routine C3:AF46 MenuMonsterSend
 * WHAT IT DOES: Finds the match for the item bet and sends the monster's tiles to video memory.
 * HOW: Five bytes for each monster at D2:7000: the tiles' place (its top bit: tiles of three planes
 * instead of four), the two bytes of the colours with bit 7 of the first for a large picture and bit 6
 * as the stencil's ninth bit, and the stencil's number. Goes through the stencil bit by bit, sending
 * the next tile for a 1 and an empty one for a 0, from $5010 on. Then works out where the picture
 * stands and sets its colours.
 * WAITS: no.
 * Entry: $0205 is the item bet. Exit: $91 is the picture's place, $99 the stencil's bytes.
 */
void MenuMonsterSend(void)
{
    enum { RECORD_BYTES = 5, THREE_PLANES = 0x80, TILES_TO = 0x5010 };
    u16 record, tile_at;

    MenuColosseumMatch();
    wr8(WRMPYA, rd8(menu_next_operand));
    wr8(WRMPYB, RECORD_BYTES);
    wr16(VMADDL, TILES_TO);
    record = rd16(RDMPYL);
    wr8(menu_scratch_address_1, rd8(enemy_pictures + record));
    wr8(menu_scratch_address_1 + 1, rd8(enemy_pictures + 1 + record));
    wr8(menu_scratch_word_1 + 1, rd8(enemy_pictures + 2 + record));
    wr8(menu_scratch_word_1, rd8(enemy_pictures + 3 + record));
    wr8(menu_scratch_bank_1, rd8(enemy_pictures + 4 + record));
    if ((rd8(menu_scratch_address_1 + 1) & THREE_PLANES) == 0) {
        wr8(menu_scratch_byte_6, 0);
    } else {
        wr8(menu_scratch_byte_6, 1);
        clear8(menu_scratch_address_1 + 1, THREE_PLANES);
    }
    find_tiles();
    tile_at = rd16(zero_word);
    find_stencil();
    do {
        u16 left = rd8(menu_scratch_row);
        u8 tiles = rd8(rd24(menu_scratch_byte_1));
        int tile;

        wr8(monster_stencil_base + left, tiles);
        for (tile = 0; tile < 8; tile++) {
            bool filled = (tiles & 0x80) != 0;

            tiles = (u8)(tiles << 1);
            if (filled) {
                tile_at = MenuMonsterTile(tile_at);
            } else {
                MenuTileEmpty();
            }
        }
        inc16(menu_scratch_byte_1);
    } while (dec8(menu_scratch_row) != 0);
    MenuMonsterPlace();
    MenuMonsterColours();
}

/* Joins the stencil's rows, `step` bytes apart, into one at $E3: a bit is set if its column holds
   anything. */
static void join_rows(u16 step, u16 end)
{
    u16 at = rd16(zero_word);

    do {
        u8 row = rd8(menu_list_entries + at);

        wr8(menu_scratch_byte_4, row | rd8(menu_scratch_byte_4));
        at = (u16)(at + step);
    } while (at != end);
}

/* Counts at $E4 the empty columns at the right, turning $E3 to the right until a 1 falls out. A 1 goes
   in first, so it ends. Then half of them, in whole tiles, go onto the corner. */
static void place_across(u16 corner)
{
    bool bit = true;
    u16 across;

    for (;;) {
        u8 columns = rd8(menu_scratch_byte_4);

        wr8(menu_scratch_byte_4, (u8)(columns >> 1 | (bit ? 0x80 : 0)));
        bit = (columns & 1) != 0;
        if (bit) {
            break;
        }
        inc8(menu_scratch_byte_5);
    }
    wr8(menu_scratch_byte_5, rd8(menu_scratch_byte_5) >> 1);
    wr8(menu_scratch_byte_5, (u8)(rd8(menu_scratch_byte_5) << 1));
    across = rd16(menu_scratch_byte_5);
    wr16(menu_scratch_address_1, (u16)(across + corner));
}

/*
 * @routine C3:B033 MenuMonsterPlace
 * WHAT IT DOES: Works out where on the tile map the monster's picture goes, so that it stands on the
 * ground and in the middle.
 * HOW: Counts the empty rows at the bottom, $E0, and the empty columns at the right, $E4; each pair of
 * columns moves it a tile to the right. For a large picture only the right half's columns count. A
 * byte for each monster at EC:E800 then chooses how high it stands. In a small picture the original
 * compares the wrong register at the end of the row count, so only a row with something in it ends it;
 * every picture has one.
 * WAITS: no.
 * Entry: the stencil at $7E:9D89, $99 its bytes. Exit: $91 is the place.
 */
void MenuMonsterPlace(void)
{
    enum { SMALL_CORNER = 0x3A51, LARGE_CORNER = 0x3849 };
    u16 at;
    u8 stand;

    wr8(menu_scratch_byte_1, 0);
    wr8(menu_scratch_byte_5, 0);
    wr8(menu_scratch_entry, 0);
    wr8(menu_scratch_byte_4, 0);
    at = rd16(zero_word);
    if (rd8(menu_screen_value_1) == SMALL_BYTES) {
        while (rd8(menu_list_entries + at) == 0) {
            inc8(menu_scratch_byte_1);
            at++;
        }
        join_rows(1, SMALL_BYTES);
        place_across(SMALL_CORNER);
    } else {
        do {
            u8 half = rd8(menu_list_entries + at);

            if ((half | rd8(menu_counted_list + at)) != 0) {
                break;
            }
            inc8(menu_scratch_byte_1);
            at = (u16)(at + 2);
        } while (at != LARGE_BYTES);
        join_rows(2, LARGE_BYTES);
        place_across(LARGE_CORNER);
    }
    stand = rd8(size_placed_step_choice + rd8(menu_next_operand));
    MenuMonsterPlaceTable((u16)(stand << 1));
}

/*
 * @routine C3:B0D3 MenuMonsterFloats
 * WHAT IT DOES: Places a monster that floats: three rows above the corner, whatever is empty below it.
 * HOW: Takes three rows of the tile map from the place at $E7.
 * WAITS: no.
 * Entry: $E7 is the place. Exit: $91 is the final place.
 */
void MenuMonsterFloats(void)
{
    wr8(menu_scratch_byte_1, 0);
    wr16(menu_saved_first_sum, (u16)(rd16(menu_scratch_address_1) - 3 * MAP_ROW));
}

/*
 * @routine C3:B0E2 MenuMonsterRowHigher
 * WHAT IT DOES: Places a monster one row higher than the ground.
 * HOW: One less of the empty rows is made up for, never less than none.
 * WAITS: no.
 * Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
 */
void MenuMonsterRowHigher(void)
{
    if ((dec8(menu_scratch_byte_1) & 0x80) != 0) {
        wr8(menu_scratch_byte_1, 0);
    }
    MenuMonsterStands();
}

/*
 * @routine C3:B0EA MenuMonsterRowLower
 * WHAT IT DOES: Places a monster one row lower than the ground.
 * HOW: One more row is made up for.
 * WAITS: no.
 * Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
 */
void MenuMonsterRowLower(void)
{
    inc8(menu_scratch_byte_1);
    MenuMonsterStands();
}

/*
 * @routine C3:B0EE MenuMonsterThreeRowsHigher
 * WHAT IT DOES: Places a monster three rows higher than the ground.
 * HOW: Three less of the empty rows are made up for, never less than none.
 * WAITS: no.
 * Entry: $E0 is the empty rows, $E7 the place. Exit: $91 is the final place.
 */
void MenuMonsterThreeRowsHigher(void)
{
    dec8(menu_scratch_byte_1);
    dec8(menu_scratch_byte_1);
    if ((dec8(menu_scratch_byte_1) & 0x80) != 0) {
        wr8(menu_scratch_byte_1, 0);
    }
    MenuMonsterStands();
}

/*
 * @routine C3:B0F8 MenuMonsterStands
 * WHAT IT DOES: Places a monster so that its lowest row with something in it stands on the ground.
 * HOW: Moves the place down by as many rows of the tile map as $E0 says.
 * WAITS: no.
 * Entry: $E0 is the rows, $E7 the place. Exit: $91 is the final place.
 */
void MenuMonsterStands(void)
{
    u16 down = (u16)(rd8(menu_scratch_byte_1) * MAP_ROW);

    wr16(menu_saved_first_sum, (u16)(down + rd16(menu_scratch_address_1)));
}

/*
 * @routine C3:B10A MenuTileEmpty
 * WHAT IT DOES: Sends one empty tile to video memory.
 * HOW: 16 words of 0.
 * WAITS: no.
 * Entry: the video memory address is set. Exit: nothing.
 */
void MenuTileEmpty(void)
{
    u16 sent;

    wr16(menu_scratch_byte_4, TILE_WORDS);
    sent = rd16(zero_word);
    do {
        wr16(VMDATAL, 0);
        sent++;
    } while (sent != rd16(menu_scratch_byte_4));
}

/*
 * @routine C3:B11E MenuMonsterTile
 * WHAT IT DOES: Sends one tile of the monster to video memory.
 * HOW: A tile of four planes is 16 words. One of three planes is 8 words and 8 bytes, each byte sent
 * as a word so that the fourth plane is empty.
 * WAITS: no.
 * Entry: X is the tile's offset from the pointer at $F5; $FF is not 0 for three planes. Exit: X is the
 * next tile's offset.
 */
u16 MenuMonsterTile(u16 tile_at)
{
    u16 left;

    if (rd8(menu_scratch_byte_6) == 0) {
        wr16(menu_scratch_byte_4, TILE_WORDS);
        return MenuMonsterTileWords(tile_at);
    }
    wr16(menu_scratch_byte_4, TILE_WORDS / 2);
    tile_at = MenuMonsterTileWords(tile_at);
    for (left = TILE_WORDS / 2; left != 0; left--) {
        wr16(VMDATAL, rd8(rd24(menu_scratch_word_3) + tile_at));
        tile_at++;
    }
    return tile_at;
}

/*
 * @routine C3:B145 MenuMonsterTileWords
 * WHAT IT DOES: Sends words of the monster's tiles to video memory.
 * HOW: As many as $E3 says, from the pointer at $F5.
 * WAITS: no.
 * Entry: X is the offset. Exit: X is the offset after the last word.
 */
u16 MenuMonsterTileWords(u16 from)
{
    u16 sent = rd16(zero_word);

    do {
        u16 word = rd16(rd24(menu_scratch_word_3) + from);

        wr16(VMDATAL, word);
        from = (u16)(from + 2);
        sent++;
    } while (sent != rd16(menu_scratch_byte_4));
    return from;
}

/*
 * @routine C3:B15A MenuMonsterColours
 * WHAT IT DOES: Sets the monster's 16 colours.
 * HOW: The low ten bits of the number at $F1, times 16, lead into the monsters' colours at D2:7820.
 * 32 bytes go to the menu's colours at $7E:30A9.
 * WAITS: no.
 * Entry: $F1 and $F2 from the monster's record. Exit: nothing.
 */
void MenuMonsterColours(void)
{
    enum { COLOUR_BYTES = 32 };
    u16 from = (u16)((rd16(menu_scratch_word_1) & 0x3FF) << 4);
    u16 left;

    wr16(WMADDL, PTR(colosseum_monster_colours));
    for (left = COLOUR_BYTES; left != 0; left--) {
        wr8(WMDATA, rd8(enemy_palette_colours + from));
        from++;
    }
}
