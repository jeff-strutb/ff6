/* The picture hardware and the battle display's own memory at the start of a battle. */
#include "ff6.h"

/*
 * @routine C2:D3D5 BattleGfxStartDisplay
 * WHAT IT DOES: Puts the picture hardware and the memory of the battle display in order
 * before a battle: screen dark, no interrupt, no transfer, everything else empty.
 * HOW: Direct page and data bank 0 are set first. The jump at $1500 is made to go to the
 * battle's frame interrupt at C1:0BA7, the one at $1504 to an interrupt that only returns.
 * Then $00 to $9B, the display's variables from $6178 to $8D12 and the 512 bytes of the
 * colours are zeroed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the data bank is $7E.
 */
void BattleGfxStartDisplay(void)
{
    enum {
        DARK = 0x80,
        SPRITE_TILES = 0x61,
        STEP_AFTER_HIGH = 0x80,
        LONG_JUMP = 0x5C,
        INTERRUPT_BANK = 0xC1,
        BOTH_WINDOWS = 0x33,
        PAGE_BYTES = 0x9C,
        COLOUR_BYTES = 0x200
    };
    u32 at;
    u16 i;

    wr8(NMITIMEN, 0);
    wr8(INIDISP, DARK);
    wr8(OBSEL, SPRITE_TILES);
    wr8(VMAIN, STEP_AFTER_HIGH);
    wr8(BG4HOFS, 0);
    wr8(BG4HOFS, 0);
    wr8(BG4VOFS, 0);
    wr8(BG4VOFS, 0);
    wr8(TMW, 0);
    wr8(TSW, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(CGADSUB, 0);
    wr8(SETINI, 0);
    wr8(CGWSEL, 0);
    wr8(WH2, 0);
    wr8(WH3, 0);

    wr8(vblank_jump + 3, INTERRUPT_BANK);
    wr8(timer_jump + 3, INTERRUPT_BANK);
    wr16(vblank_jump + 1, VER(0x0BA7, 0x0B8A));
    wr16(timer_jump + 1, VER(0x0D4A, 0x0D2D));
    wr8(vblank_jump, LONG_JUMP);
    wr8(timer_jump, LONG_JUMP);

    wr8(MEMSEL, 1);
    wr8(W12SEL, BOTH_WINDOWS);
    wr8(W34SEL, BOTH_WINDOWS);
    wr8(WOBJSEL, BOTH_WINDOWS);

    for (i = 0; i != PAGE_BYTES; i++) {
        wr8(zero_word + i, 0);
    }
    for (at = cost_shown; at != frame_map; at++) {
        wr8(at, 0);
    }
    for (i = 0; i != COLOUR_BYTES; i++) {
        wr8(battle_colours + i, 0);
    }
}
