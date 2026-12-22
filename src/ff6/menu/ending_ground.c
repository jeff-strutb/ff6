/*
 * The ending's turning ground: unpacking its tiles and maps, laying them out for the screen and sending
 * them.
 */
#include "ff6.h"

/*
 * Packed blocks come out at $7E:C000. The ground's tiles are copied to $7F:9800, eight dots by eight with
 * four bits each. Half a ground at a time is built at $7F:B800 as mode 7 wants it, the map's tile numbers
 * in the even bytes and the tiles' dots in the odd ones, and sent. Pointers for the copying are at $E7
 * (source, its length at $EB or $EF), $EB (target), $F1 (tile numbers), $F7 (the layout) and $91 (colour
 * rows).
 */
enum { UNPACKED = 0x7EC000, HALF_GROUND = 0x7FB800, HALF_BYTES = 0x4000, GROUND_TILES = 0x7F9800 };

static void set_source(u32 from)
{
    wr16(menu_scratch_address_1, PTR(from));
    wr8(menu_scratch_bank_1, BANK(from));
}

static void no_change_of_tiles(void)
{
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
}

static void set_tile_numbers(u32 from)
{
    wr16(menu_scratch_word_1, PTR(from));
    wr8(menu_scratch_word_2, BANK(from));
}

/*
 * @routine C3:D144 EndingSendExtraSprites
 * WHAT IT DOES: Sends the sprites' pictures that only the last names' scene has.
 * HOW: $580 bytes that lie behind the others in the unpacked block, to $6C00 in video memory.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendExtraSprites(void)
{
    set_source(0x7ED7BA);
    wr16(menu_scratch_address_2, 0x0580);
    no_change_of_tiles();
    EndingSendWords(0x6C00);
}

/*
 * @routine C3:D40C EndingGroundProducer
 * WHAT IT DOES: Builds and sends the ground of the producer's scene.
 * HOW: The credits' letters, the tiles, then the two halves of the ground one after the other: dots with
 * their colour rows, tile numbers, sending.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundProducer(void)
{
    EndingSendLetters();
    EndingTilesSmaller();
    EndingRowsSmaller();
    EndingDotsFirstHalf();
    EndingMapProducer();
    EndingSendFirstHalf();
    EndingRowsSmaller();
    EndingDotsSecondHalf();
    EndingMapProducer();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D42A EndingMapProducer
 * WHAT IT DOES: Puts the tile numbers of the producer's scene into the half ground.
 * HOW: Its layout, and the numbers at $7E:FC1A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapProducer(void)
{
    EndingLayoutTwoRows();
    set_tile_numbers(0x7EFC1A);
    EndingMapLayOut();
}

/*
 * @routine C3:D439 EndingSendLetters
 * WHAT IT DOES: Unpacks and sends the letters the credits are written in, and some small pictures of the
 * menu's.
 * HOW: The letters go as they are unpacked and once more with an empty tile behind each. All have two bits a
 * dot; the sending adds the two empty planes. The US version sends two more tiles from another place.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendLetters(void)
{
    enum { PACKED_LETTERS = VER(0xC4BA00, 0xCEB500), SMALL_ONES = VER(0xC487C0, 0xC481C0) };

    EndingUnpack(BANK(PACKED_LETTERS), PTR(PACKED_LETTERS));
    EndingLettersSpread();
    set_source(UNPACKED);
    wr16(menu_scratch_address_2, 0x0C00);
    EndingSendTilesWidened(0x7000);
    set_source(SMALL_ONES);
    wr16(menu_scratch_address_2, 0x0200);
    EndingSendTilesWidened(0x7E00);
#if !JP
    set_source(0xC48C10);
    wr16(menu_scratch_address_2, 0x0010);
    EndingSendTilesWidened(0x7FA0);
    set_source(0xC48FB0);
    wr16(menu_scratch_address_2, 0x0010);
    EndingSendTilesWidened(0x7FB0);
#endif
}

/*
 * @routine C3:D497 EndingLettersSpread
 * WHAT IT DOES: Sets out the unpacked letters so that each has an empty tile behind it.
 * HOW: 64 tiles of 16 bytes at $7E:C000, taken in the order of a table in ROM, go to $7E:C400, each followed
 * by 16 bytes of 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLettersSpread(void)
{
    enum { TILES = 0x40, TILE_BYTES = 0x10 };
    u16 number = rd16(zero_word);
    u16 to = number;

    do {
        u16 from = (u16)(rd8(credit_letter_order + number) * TILE_BYTES);
        int i;

        wr8(menu_scratch_byte_1, TILE_BYTES);
        do {
            wr8(credit_letters_spread + to, rd8(menu_unpacked + 2419 + from));
            from = (u16)(from + 1);
            to = (u16)(to + 1);
        } while (dec8(menu_scratch_byte_1) != 0);
        for (i = 0; i < TILE_BYTES; i++) {
            wr8(credit_letters_spread + to, 0);
            to = (u16)(to + 1);
        }
        number = (u16)(number + 1);
    } while (number != TILES);
}

/*
 * @routine C3:D4D3 EndingSendBackdrop
 * WHAT IT DOES: Unpacks and sends the backdrop above the ground: its tiles and its map.
 * HOW: Two packed blocks whose pointers are in a list at EE:B206. $1A20 bytes of tiles go to $4000 in video
 * memory, $400 bytes of map to $5000 with $2000 added to each word, which puts them in front.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendBackdrop(void)
{
    enum { IN_FRONT = 0x2000 };
    u16 packed = rd16(backdrop_tiles_pointer);

    EndingUnpack(rd8(backdrop_tiles_pointer + 2), packed);
    EndingSourceUnpacked();
    wr16(menu_scratch_address_2, 0x1A20);
    no_change_of_tiles();
    EndingSendWords(0x4000);

    packed = rd16(backdrop_map_pointer);
    EndingUnpack(rd8(backdrop_map_pointer + 2), packed);
    wr16(menu_scratch_bank_2, IN_FRONT);
    EndingSourceUnpacked();
    wr16(menu_scratch_address_2, 0x0400);
    EndingSendWords(0x5000);
}

/*
 * @routine C3:D518 EndingSourceUnpacked
 * WHAT IT DOES: Points the sending at the unpacked block.
 * HOW: $7E:C000 into the pointer at $E7.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingSourceUnpacked(void)
{
    set_source(UNPACKED);
}

/*
 * @routine C3:D522 EndingGroundDirector
 * WHAT IT DOES: Builds and sends the ground of the director's scene.
 * HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundDirector(void)
{
    EndingSendLetters();
    EndingTilesSmaller();
    EndingSendSprites();
    EndingRowsSmaller();
    EndingDotsFirstHalf();
    EndingMapDirector();
    EndingSendFirstHalf();
    EndingRowsSmaller();
    EndingDotsSecondHalf();
    EndingMapDirector();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D543 EndingMapDirector
 * WHAT IT DOES: Puts the tile numbers of the director's scene into the half ground.
 * HOW: One block repeated all over, from $7E:FC1A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapDirector(void)
{
    EndingLayoutAllAlike();
    set_tile_numbers(0x7EFC1A);
    EndingMapLayOut();
}

/*
 * @routine C3:D552 EndingDotsFirstHalf
 * WHAT IT DOES: Makes the dots of the first 128 tiles of the ground.
 * HOW: From $7F:9800, with the colour rows from the start of their table.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingDotsFirstHalf(void)
{
    wr8(menu_scratch_byte_5, 0);
    wr8(menu_scratch_entry, 0);
    wr8(menu_scratch_bank_2, 0x80);
    EndingMakeDots(BANK(GROUND_TILES), PTR(GROUND_TILES));
}

/*
 * @routine C3:D562 EndingDotsSecondHalf
 * WHAT IT DOES: Makes the dots of the second 128 tiles of the ground.
 * HOW: From $7F:A800, with the colour rows from entry $80 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingDotsSecondHalf(void)
{
    wr16(menu_scratch_byte_5, 0x0080);
    wr8(menu_scratch_bank_2, 0x80);
    EndingMakeDots(0x7F, 0xA800);
}

/*
 * @routine C3:D573 EndingGroundSea
 * WHAT IT DOES: Builds and sends the ground that the engineers' scene and those after it share, with the
 * letters and the sprites' pictures.
 * HOW: The letters, the tiles and the pictures, then the ground itself.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundSea(void)
{
    EndingSendLetters();
    EndingTilesLarger();
    EndingSendSprites();
    EndingGroundSeaHalves();
}

/*
 * @routine C3:D57F EndingGroundForWorld
 * WHAT IT DOES: Builds and sends the same ground without letters and sprites, for the code outside the menu.
 * HOW: The tiles, then the ground. The door at C3:0018 leads here.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundForWorld(void)
{
    EndingTilesLarger();
    EndingGroundSeaHalves();
}

/*
 * @routine C3:D582 EndingGroundSeaHalves
 * WHAT IT DOES: Builds and sends the two halves of the shared ground from its tiles.
 * HOW: For each half: colour rows, dots, tile numbers, sending.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundSeaHalves(void)
{
    EndingRowsLarger();
    EndingDotsFirstHalf();
    EndingMapSea();
    EndingSendFirstHalf();
    EndingRowsLarger();
    EndingDotsSecondHalf();
    EndingMapSea();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D59B EndingMapSea
 * WHAT IT DOES: Puts the tile numbers of the shared ground into the half ground.
 * HOW: Four different blocks, twice side by side, from $7E:DD3A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapSea(void)
{
    EndingLayoutFour();
    set_tile_numbers(0x7EDD3A);
    EndingMapLayOut();
}

/*
 * @routine C3:D5AA EndingGroundField
 * WHAT IT DOES: Builds and sends the ground of the field planners' scene.
 * HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundField(void)
{
    EndingSendLetters();
    EndingTilesLarger();
    EndingSendSprites();
    EndingRowsLarger();
    EndingDotsFirstHalf();
    EndingMapField();
    EndingSendFirstHalf();
    EndingRowsLarger();
    EndingDotsSecondHalf();
    EndingMapField();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D5CB EndingMapField
 * WHAT IT DOES: Puts the tile numbers of the field planners' scene into the half ground.
 * HOW: One block all over but for one place, which has the second, from $7F:2CFA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapField(void)
{
    EndingLayoutOneOther();
    set_tile_numbers(0x7F2CFA);
    EndingMapLayOut();
}

/*
 * @routine C3:D5DA EndingGroundDesigners
 * WHAT IT DOES: Builds and sends the ground of the designers' scene.
 * HOW: The letters, the tiles, the sprites' pictures, then the two halves of the ground.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundDesigners(void)
{
    EndingSendLetters();
    EndingTilesLarger();
    EndingSendSprites();
    EndingRowsLarger();
    EndingDotsFirstHalf();
    EndingMapDesigners();
    EndingSendFirstHalf();
    EndingRowsLarger();
    EndingDotsSecondHalf();
    EndingMapDesigners();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D5FB EndingMapDesigners
 * WHAT IT DOES: Puts the tile numbers of the designers' scene into the half ground.
 * HOW: One block repeated all over, from $7F:2CFA.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapDesigners(void)
{
    EndingLayoutAllAlike();
    set_tile_numbers(0x7F2CFA);
    EndingMapLayOut();
}

/*
 * @routine C3:D60A EndingGroundRecede
 * WHAT IT DOES: Builds and sends the ground of the receding scene.
 * HOW: The tiles, then the two halves of the ground; this scene has no credits.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingGroundRecede(void)
{
    EndingTilesSmaller();
    EndingRowsSmaller();
    EndingDotsFirstHalf();
    EndingMapRecede();
    EndingSendFirstHalf();
    EndingRowsSmaller();
    EndingDotsSecondHalf();
    EndingMapRecede();
    EndingSendSecondHalf();
}

/*
 * @routine C3:D625 EndingMapRecede
 * WHAT IT DOES: Puts the tile numbers of the receding scene into the half ground.
 * HOW: Four different blocks, twice side by side, from $7F:041A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapRecede(void)
{
    EndingLayoutFour();
    set_tile_numbers(0x7F041A);
    EndingMapLayOut();
}

/*
 * @routine C3:D634 EndingSendFirstHalf
 * WHAT IT DOES: Sends the half ground just built as the first one.
 * HOW: $4000 bytes to the start of video memory.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendFirstHalf(void)
{
    set_source(HALF_GROUND);
    no_change_of_tiles();
    wr16(menu_scratch_address_2, HALF_BYTES);
    EndingSendWords(0x0000);
}

/*
 * @routine C3:D64C EndingSendSecondHalf
 * WHAT IT DOES: Sends the half ground just built as the second one.
 * HOW: $4000 bytes to $2000 in video memory.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendSecondHalf(void)
{
    set_source(HALF_GROUND);
    no_change_of_tiles();
    wr16(menu_scratch_address_2, HALF_BYTES);
    EndingSendWords(0x2000);
}

/*
 * @routine C3:D664 EndingRowsLarger
 * WHAT IT DOES: Chooses the colour rows that go with the larger set of ground tiles.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingRowsLarger(void)
{
    EndingRowsSet(0xCF, VER(0xF9E1, 0xF991));
}

/*
 * @routine C3:D66B EndingRowsSmaller
 * WHAT IT DOES: Chooses the colour rows that go with the smaller set of ground tiles.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingRowsSmaller(void)
{
    EndingRowsSet(0xCF, VER(0xF969, 0xF919));
}

/*
 * @routine C3:D670 EndingRowsSet
 * WHAT IT DOES: Sets the table of colour rows for the ground's tiles.
 * HOW: The pointer at $91; the table has a byte for each tile.
 * WAITS: no.
 * Entry: A is the bank, X the address. Exit: nothing.
 */
void EndingRowsSet(u8 a, u16 x)
{
    wr16(menu_saved_first_sum, x);
    wr8(menu_saved_second_sum, a);
}

/*
 * @routine C3:D675 EndingLayoutFour
 * WHAT IT DOES: Chooses the layout of four different blocks, twice side by side.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLayoutFour(void)
{
    EndingLayoutSet(0xCF, VER(0xFAE9, 0xFA99));
}

/*
 * @routine C3:D67A EndingLayoutSet
 * WHAT IT DOES: Sets the layout of blocks in the ground.
 * HOW: The pointer at $F7.
 * WAITS: no.
 * Entry: A is the bank, X the address. Exit: nothing.
 */
void EndingLayoutSet(u8 a, u16 x)
{
    wr16(menu_digits, x);
    wr8(menu_digits + 2, a);
}

/*
 * @routine C3:D67F EndingLayoutOneOther
 * WHAT IT DOES: Chooses the layout of one block all over, with the second block at one place.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLayoutOneOther(void)
{
    EndingLayoutSet(0xCF, VER(0xFAC9, 0xFA79));
}

/*
 * @routine C3:D686 EndingLayoutAllAlike
 * WHAT IT DOES: Chooses the layout of one block all over.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLayoutAllAlike(void)
{
    EndingLayoutSet(0xCF, VER(0xFAA9, 0xFA59));
}

/*
 * @routine C3:D68D EndingLayoutTwoRows
 * WHAT IT DOES: Chooses the layout with the second block all along the upper row and the first along the
 * lower.
 * HOW: Hands the table's address on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingLayoutTwoRows(void)
{
    EndingLayoutSet(0xCF, VER(0xFB09, 0xFAB9));
}

/* Sets the source, the target and the length of the tiles, and copies them. */
static void copy_ground_tiles(u32 from, u16 length)
{
    set_source(from);
    wr16(menu_scratch_address_2, PTR(GROUND_TILES));
    wr8(menu_scratch_bank_2, BANK(GROUND_TILES));
    wr16(menu_scratch_address_3, length);
    EndingCopyWords();
}

/*
 * @routine C3:D694 EndingTilesLarger
 * WHAT IT DOES: Unpacks the ending's pictures and puts the larger set of ground tiles in place.
 * HOW: $18E0 bytes from $7F:141A, deep in the unpacked block, to $7F:9800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTilesLarger(void)
{
    EndingUnpackPictures();
    copy_ground_tiles(0x7F141A, 0x18E0);
}

/*
 * @routine C3:D6B1 EndingTilesSmaller
 * WHAT IT DOES: Unpacks the ending's pictures and puts the smaller set of ground tiles in place.
 * HOW: $EE0 bytes from $7E:ED3A in the unpacked block to $7F:9800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingTilesSmaller(void)
{
    EndingUnpackPictures();
    copy_ground_tiles(0x7EED3A, 0x0EE0);
}

/*
 * @routine C3:D6CE EndingUnpackPictures
 * WHAT IT DOES: Unpacks the block with the ending's sprites, ground tiles and ground maps.
 * HOW: From D9:568F to $7E:C000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingUnpackPictures(void)
{
    enum { PACKED = 0xD9568F };

    EndingUnpack(BANK(PACKED), PTR(PACKED));
}

/*
 * @routine C3:D6D6 EndingSendSprites
 * WHAT IT DOES: Sends the sprites' pictures.
 * HOW: The first $17BA bytes of the unpacked block, to $6000 in video memory.
 * WAITS: no; the screen is off.
 * Entry: nothing. Exit: nothing.
 */
void EndingSendSprites(void)
{
    set_source(UNPACKED);
    wr16(menu_scratch_address_2, 0x17BA);
    no_change_of_tiles();
    EndingSendWords(0x6000);
}

/*
 * @routine C3:D6EE EndingCopyWords
 * WHAT IT DOES: Copies words from one place to another.
 * HOW: From the pointer at $E7 to the one at $EB until the length at $EF is reached. The word at $F1 is added
 * to each, but is set to 0 first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingCopyWords(void)
{
    u16 at;

    wr8(menu_scratch_word_1, 0);
    wr8(menu_scratch_word_1 + 1, 0);
    at = rd16(zero_word);
    do {
        u16 word = rd16(rd24(menu_scratch_address_1) + at);

        word = (u16)(word + rd16(menu_scratch_word_1));
        wr16(rd24(menu_scratch_address_2) + at, word);
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_address_3));
}

/*
 * @routine C3:D706 EndingMapLayOut
 * WHAT IT DOES: Fills the half ground's map with eight blocks of 32 by 32 tiles.
 * HOW: The layout at $F7 has two words for each: where the block begins in the tile numbers and where it
 * goes in the map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EndingMapLayOut(void)
{
    enum { LAYOUT_BYTES = 0x20 };
    u16 at = 0;

    do {
        u16 block = rd16(rd24(menu_digits) + at);

        wr16(menu_scratch_address_1, rd16(rd24(menu_digits) + (u16)(at + 2)));
        at = (u16)(at + 4);
        EndingMapBlock(block);
    } while (at != LAYOUT_BYTES);
}

/*
 * @routine C3:D723 EndingMapBlock
 * WHAT IT DOES: Puts one block of 32 by 32 tile numbers into the half ground's map.
 * HOW: The numbers go into the even bytes; a line of the map is 128 tiles, $100 bytes.
 * WAITS: no.
 * Entry: Y is where the block begins in the numbers at $F1; $E7 its place in the map. Exit: nothing.
 */
void EndingMapBlock(u16 y)
{
    enum { BLOCK_SIDE = 0x20, MAP_LINE = 0x100 };

    wr8(menu_scratch_byte_1, BLOCK_SIDE);
    do {
        u16 to;

        wr8(menu_scratch_byte_2, BLOCK_SIDE);
        to = rd16(menu_scratch_address_1);
        do {
            wr8(ground_half + to, rd8(rd24(menu_scratch_word_1) + y));
            y = (u16)(y + 1);
            to = (u16)(to + 2);
        } while (dec8(menu_scratch_byte_2) != 0);
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + MAP_LINE));
    } while (dec8(menu_scratch_byte_1) != 0);
}

/* Shifts a byte in memory to the left and gives the bit that falls out. */
static u8 shift_out(u32 place)
{
    u8 bits = rd8(place);

    wr8(place, (u8)(bits << 1));
    return bits >> 7;
}

/*
 * @routine C3:D74F EndingMakeDots
 * WHAT IT DOES: Turns 128 tiles of four bit planes into mode 7's dots of one byte.
 * HOW: For each line the two pairs of planes go to $F1 and $EF and are shifted out bit by bit. A dot that
 * is not 0 gets the tile's colour row, from the table at $91, in its upper four bits. The dots go into
 * the odd bytes of the half ground. $E4 counts the tiles, $ED those left, $E6 the lines left.
 * WAITS: no.
 * Entry: A and X are the bank and address of the tiles; $E4 the first tile's place in the table of rows,
 * $ED how many tiles. Exit: nothing.
 */
void EndingMakeDots(u8 a, u16 x)
{
    enum { TILE_LINES = 8, LINE_DOTS = 8, UPPER_PLANES = 0x10 };
    u16 to = 0;

    wr8(menu_scratch_bank_1, a);
    wr16(menu_scratch_address_1, x);
    do {
        wr8(menu_scratch_row, TILE_LINES);
        do {
            int i;

            wr16(menu_scratch_word_1, rd16(rd24(menu_scratch_address_1)));
            wr16(menu_scratch_address_3, rd16(rd24(menu_scratch_address_1) + UPPER_PLANES));
            for (i = 0; i < LINE_DOTS; i++) {
                u8 dot = shift_out(menu_scratch_address_3 + 1);

                dot = (u8)(dot << 1 | shift_out(menu_scratch_address_3));
                dot = (u8)(dot << 1 | shift_out(menu_scratch_word_1 + 1));
                dot = (u8)(dot << 1 | shift_out(menu_scratch_word_1));
                if (dot != 0) {
                    u16 tile;
                    u8 row;

                    wr8(menu_scratch_byte_1, dot);
                    tile = rd16(menu_scratch_byte_5);
                    row = rd8(rd24(menu_saved_first_sum) + tile);
                    dot = (u8)(row << 4 | rd8(menu_scratch_byte_1));
                }
                wr8(ground_half + 1 + to, dot);
                to = (u16)(to + 2);
            }
            wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + 2));
        } while (dec8(menu_scratch_row) != 0);
        (void)inc16(menu_scratch_byte_5);
        wr16(menu_scratch_address_1, (u16)(rd16(menu_scratch_address_1) + UPPER_PLANES));
    } while (dec8(menu_scratch_bank_2) != 0);
}
