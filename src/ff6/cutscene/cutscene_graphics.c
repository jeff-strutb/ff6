/* Loading the cutscenes' shared graphics: unpacking them and sending them to video memory. */
#include "ff6.h"

/* Names a piece of the unpacked block in bank $7F as what is to be sent next. */
static void choose_unpacked(u16 from, u16 bytes)
{
    wr16(cutscene_source, from);
    wr8(cutscene_source + 2, 0x7F);
    wr16(cutscene_target, bytes);
}

/* No number is to be added to the words sent next. */
static void add_nothing(void)
{
    wr8(cutscene_scratch_4, 0);
    wr8(cutscene_scratch_4 + 1, 0);
}

/* Sends such a piece to video memory as it is. */
static void send_tiles(u16 from, u16 bytes, u16 to)
{
    choose_unpacked(from, bytes);
    add_nothing();
    CutsceneVideoCopy(to);
}

/* Sends such a piece to video memory with a number added to each word. */
static void send_map(u16 from, u16 bytes, u16 add, u16 to)
{
    choose_unpacked(from, bytes);
    wr16(cutscene_scratch_4, add);
    CutsceneVideoCopy(to);
}

/*
 * @routine F0:78FA CutsceneTitleGraphics
 * WHAT IT DOES: Loads all graphics and maps of the title scene, the first entry, into video memory.
 * HOW: Unpacks the shared block, then sends its pieces one by one. Maps get a number added that sets
 * their palette and first tile. The tiles for $3000 come straight from the ROM: the entry at DF:DAE1 is
 * their distance from DF:DB00. The places in the unpacked block, and some sizes, are not the
 * same in the two versions.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneTitleGraphics(void)
{
    enum { ROM_TILES = 0xDFDB00 };
    bool c = false;
    u8 bank;

    CutsceneGraphicsUnpack();
    send_map(0x7930, VER(0x0200, 0x01C0), 0x1400, 0x1900);
    send_tiles(VER(0x7B30, 0x7AF0), 0x06B0, 0x2000);
    send_map(VER(0x81E0, 0x81A0), VER(0x0200, 0x01C0), 0x0080, 0x1100);
    send_tiles(0x1BC0, 0x1800, 0x0000);
    send_tiles(0x33C0, 0x4200, 0x4000);

    wr16(cutscene_source, add16(rd16(map_graphics_offsets + 225), PTR(ROM_TILES), &c));
    bank = add8(rd8(map_graphics_offsets + 225 + 2), BANK(ROM_TILES), &c);
    wr8(cutscene_source + 2, bank);
    wr16(cutscene_target, 0x2000);
    add_nothing();
    CutsceneVideoCopy(0x3000);

    send_tiles(VER(0x83E0, 0x8360), 0x0800, 0x2800);
    CutsceneMapSidesFill();
    send_map(VER(0x8BE0, 0x8B60), VER(0x0200, 0x0140), VER(0x0777, 0x0780), 0x0500);
    send_tiles(VER(0x8DE0, 0x8CE0), VER(0x1110, 0x0C00), VER(0x6770, 0x6800));
    choose_unpacked(VER(0x9EF0, 0x98E0), VER(0x0FB8, 0x1160));
    CutsceneVideoCopy(0x7000);
}

/*
 * @routine F0:7A01 CutsceneGraphicsUnpack
 * WHAT IT DOES: Unpacks the cutscenes' shared graphics from D8:F000 to $7F:0000.
 * HOW: Hands the unpacker its two 24-bit pointers at $F3 and $F6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneGraphicsUnpack(void)
{
    enum { PACKED = 0xD8F000, UNPACKED = 0x7F0000 };

    wr16(cutscene_unpack_from, PTR(PACKED));
    wr8(cutscene_unpack_from + 2, BANK(PACKED));
    wr16(cutscene_unpack_to, PTR(UNPACKED));
    wr8(cutscene_unpack_to + 2, BANK(UNPACKED));
    (void)BattleGfxUnpack();
}

/*
 * @routine F0:7A18 CutsceneVideoCopy
 * WHAT IT DOES: Copies a block to video memory, with a number added to each word.
 * HOW: Word by word through the port. The size must be even and not 0.
 * WAITS: no.
 * Entry: Y is the place in video memory; $E7 the block's 24-bit address, $EB its size in bytes, $ED
 * the number. Exit: nothing.
 */
void CutsceneVideoCopy(u16 y)
{
    u16 i = 0;

    wr16(VMADDL, y);
    do {
        u16 word = rd16(rd24(cutscene_source) + i);

        wr16(VMDATAL, (u16)(word + rd16(cutscene_scratch_4)));
        i = (u16)(i + 2);
    } while (i != rd16(cutscene_target));
}

/*
 * @routine F0:7A33 CutsceneMapSidesFill
 * WHAT IT DOES: Fills the second and the fourth screen of the first layer's map with one tile.
 * HOW: At $0400 and $0C00 in video memory.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneMapSidesFill(void)
{
    wr16(VMADDL, 0x0400);
    CutsceneMapScreenFill();
    wr16(VMADDL, 0x0C00);
    CutsceneMapScreenFill();
}

/*
 * @routine F0:7A4C CutsceneMapScreenFill
 * WHAT IT DOES: Fills one screen of a map, 32 by 32, with one tile.
 * HOW: The same word $400 times; the word is not the same in the two versions.
 * WAITS: no.
 * Entry: the place in video memory is set. Exit: nothing.
 */
void CutsceneMapScreenFill(void)
{
    enum { MAP_WORDS = 0x0400, FILL_TILE = VER(0x0777, 0x0787) };
    u16 left;

    for (left = MAP_WORDS; left != 0; left--) {
        wr16(VMDATAL, FILL_TILE);
    }
}

/*
 * @routine F0:7AA8 CutsceneMarchGraphics
 * WHAT IT DOES: Loads the shared graphics that the march with the credits, the second entry, uses.
 * HOW: Unpacks the shared block, keeps $400 bytes of it at $7F:B000 for later, and sends three pieces
 * of tiles and a map to video memory. The map's first 17 rows are then filled over with one tile.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneMarchGraphics(void)
{
    enum { KEPT = 0x7FB000, KEPT_BYTES = 0x0400 };

    CutsceneGraphicsUnpack();
    wr16(cutscene_source, 0x0940);
    wr8(cutscene_source + 2, 0x7F);
    wr16(cutscene_target, PTR(KEPT));
    wr8(cutscene_scratch_4, BANK(KEPT));
    wr16(cutscene_scratch_5, KEPT_BYTES);
    CutsceneCopyWords();
    send_tiles(0x0000, 0x0940, 0x6400);
    send_tiles(0x53C0, 0x2200, 0x4000);
    send_map(0x23C0, 0x0800, 0x2000, 0x7C00);
    CutsceneMapTopFill();
    send_tiles(0x75C0, 0x0370, 0x7000);
}

/*
 * @routine F0:7B2A CutsceneMapTopFill
 * WHAT IT DOES: Fills the first 17 rows of the map at $7C00 with one tile.
 * HOW: The word $3E87, $220 times, over what was just sent there.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneMapTopFill(void)
{
    enum { TOP_WORDS = 0x0220, FILL_TILE = 0x3E87 };
    u16 left;

    wr16(VMADDL, 0x7C00);
    for (left = TOP_WORDS; left != 0; left--) {
        wr16(VMDATAL, FILL_TILE);
    }
}
