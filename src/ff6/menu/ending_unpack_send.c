/* The ending's pictures: unpacked into work RAM and sent to video memory while the screen is off. */
#include "ff6.h"

/*
 * @routine C3:DD61 EndingUnpack
 * WHAT IT DOES: Unpacks one of the ending's packed blocks to $7E:C000.
 * HOW: Hands the unpacker its two 24-bit pointers at $F3 and $F6.
 * WAITS: no.
 * Entry: A is the block's bank, Y its address. Exit: nothing.
 */
void EndingUnpack(u8 a, u16 y)
{
    enum { UNPACKED = 0x7EC000 };

    wr16(menu_scratch_word_2, y);
    wr8(menu_scratch_word_3, a);
    wr16(menu_scratch_word_3 + 1, PTR(UNPACKED));
    wr8(menu_digits + 1, BANK(UNPACKED));
    (void)BattleGfxUnpack();
}

/*
 * @routine C3:DD73 EndingClearVideo
 * WHAT IT DOES: Fills all 64 KB of video memory with zeros.
 * HOW: 32,768 words through the port, from address 0.
 * WAITS: no; the screen must be off.
 * Entry: nothing. Exit: nothing.
 */
void EndingClearVideo(void)
{
    u32 left;

    wr16(VMADDL, 0);
    for (left = 0x8000; left != 0; left--) {
        wr16(VMDATAL, 0);
    }
}

/*
 * @routine C3:DD86 EndingSendTilesWidened
 * WHAT IT DOES: Sends tiles of 2 bits a dot to video memory as tiles of 4 bits a dot.
 * HOW: Each tile's 16 bytes are followed by 16 zero bytes for the upper two bits.
 * WAITS: no; the screen must be off.
 * Entry: Y is the address in video memory; the tiles' pointer is at $E7, their size in bytes at $EB. Exit:
 * nothing.
 */
void EndingSendTilesWidened(u16 y)
{
    enum { HALF_TILE_WORDS = 8 };
    u16 at = 0;

    wr16(VMADDL, y);
    do {
        int word;

        for (word = 0; word < HALF_TILE_WORDS; word++) {
            wr16(VMDATAL, rd16(rd24(menu_scratch_address_1) + at));
            at = (u16)(at + 2);
        }
        for (word = 0; word < HALF_TILE_WORDS; word++) {
            wr16(VMDATAL, 0);
        }
    } while (at != rd16(menu_scratch_address_2));
}

/*
 * @routine C3:DDB9 EndingSendWords
 * WHAT IT DOES: Sends a block to video memory with a number added to each word.
 * HOW: The number at $ED is 0 for tiles; for a map it moves tile numbers and palettes.
 * WAITS: no; the screen must be off.
 * Entry: Y is the address in video memory; the block's pointer is at $E7, its size in bytes at $EB. Exit:
 * nothing.
 */
void EndingSendWords(u16 y)
{
    u16 at = 0;
    u16 word;

    wr16(VMADDL, y);
    do {
        word = rd16(rd24(menu_scratch_address_1) + at);
        word = (u16)(word + rd16(menu_scratch_bank_2));
        wr16(VMDATAL, word);
        at = (u16)(at + 2);
    } while (at != rd16(menu_scratch_address_2));
}
