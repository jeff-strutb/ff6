/* The arena behind the two fighters on the colosseum's screen. */
#include "ff6.h"

/* Unpacked data lies at $7E:B68D. The backdrop's three parts are named by pointers in bank $E7. */
enum { PART_BYTES = 0x1000, BACKDROP_BANK = 0xE7 };

/*
 * @routine C3:B34B MenuArenaBackdrop
 * WHAT IT DOES: Brings in the arena's picture: tiles, tile map and colours.
 * HOW: Two packed sets of tiles go to video memory at $6800 and $7000, $1000 bytes each. The tile map
 * is unpacked and laid out for the menu. 96 bytes of colours go to $7E:30C9.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArenaBackdrop(void)
{
    enum { COLOURS_AT = 0x0AB0, COLOUR_BYTES = 0x60 };
    u16 at;

    wr16(menu_scratch_word_2, rd16(arena_tiles_first));
    wr8(menu_scratch_word_3, rd8(arena_tiles_first + 2));
    MenuUnpack();
    wr16(VMADDL, 0x6800);
    wr16(menu_scratch_address_1, PART_BYTES);
    MenuUnpackedSend(rd16(zero_word));

    wr16(menu_scratch_word_2, rd16(arena_tiles_second));
    wr8(menu_scratch_word_3, rd8(arena_tiles_second + 2));
    MenuUnpack();
    wr16(VMADDL, 0x7000);
    wr16(menu_scratch_address_1, PART_BYTES);
    MenuUnpackedSend(rd16(zero_word));

    wr16(menu_scratch_word_2, rd16(arena_map_address));
    wr8(menu_scratch_word_3, BACKDROP_BANK);
    MenuUnpack();
    MenuArenaMap();

    wr16(menu_scratch_address_1, COLOURS_AT);
    wr8(menu_scratch_bank_1, BACKDROP_BANK);
    wr16(WMADDL, PTR(colosseum_arena_colours));
    at = rd16(zero_word);
    do {
        wr8(WMDATA, rd8(rd24(menu_scratch_address_1) + at));
        at++;
    } while (at != COLOUR_BYTES);
}

/*
 * @routine C3:B3C6 MenuUnpackedSend
 * WHAT IT DOES: Sends unpacked data to video memory.
 * HOW: Words from $7E:B68D on.
 * WAITS: no.
 * Entry: X is where to begin, $E7 where to end; the video memory address is set. Exit: nothing.
 */
void MenuUnpackedSend(u16 at)
{
    do {
        wr16(VMDATAL, rd16(menu_unpacked + at));
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_address_1));
}

/*
 * @routine C3:B3D8 MenuArenaMap
 * WHAT IT DOES: Lays the arena's tile map into the menu's map in work RAM.
 * HOW: 22 rows go to $7E:5949, each word $380 lower because the menu keeps the tiles elsewhere.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuArenaMap(void)
{
    enum { MAP_BYTES = 0x580, TILES_LOWER = 0x380 };
    u16 at = rd16(zero_word);

    do {
        wr16(colosseum_arena_map + at, (u16)(rd16(menu_unpacked + at) - TILES_LOWER));
        at = (u16)(at + 2);
    } while (at != MAP_BYTES);
}

/*
 * @routine C3:B3F2 MenuUnpack
 * WHAT IT DOES: Unpacks data to $7E:B68D.
 * HOW: Sets the place to unpack to at $F6 and calls the shared unpacker, with the data bank on work
 * RAM meanwhile.
 * WAITS: no.
 * Entry: $F3 is the packed data's 24-bit address. Exit: nothing.
 */
void MenuUnpack(void)
{
    wr16(menu_scratch_word_3 + 1, PTR(menu_unpacked));
    wr8(menu_digits + 1, BANK(menu_unpacked));
    BattleGfxUnpack();
}
