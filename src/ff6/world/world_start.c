/* Starting the world map: the registers, and the interrupts of each kind of view. */
#include "ff6.h"

/* The ROM's interrupt vectors lead to $1500 and $1504, where a long jump is put. */
static void set_interrupt_jump(u32 place, u16 routine)
{
    enum { LONG_JUMP = 0x5C, PROGRAM_BANK = 0xEE };

    wr8(place, LONG_JUMP);
    wr16(place + 1, routine);
    wr8(place + 3, PROGRAM_BANK);
}

/*
 * @routine EE:8FAF WorldClearRegisters
 * WHAT IT DOES: Puts the picture chip and the processor's registers in the state every view of
 * the world map starts from, and clears the world map's variables.
 * HOW: Mode 7 with the maps of the other layers at $4000, $4500 and $4C00, windows that cut 8 dots
 * off each side, layers 1 and 2 and sprites on the main screen, sprites on the sub screen, and a
 * colour math of half the sum for layers 1, 2 and the back. Interrupts and table channels are off.
 * Then the sprite places at $7E:B5D0 to $B74F and the direct page from $19 up are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearRegisters(void)
{
    enum {
        BOTH_WINDOWS_INSIDE = 0x33,
        LAYERS_1_2_SPRITES = 0x13,
        SPRITES = 0x10,
        SPRITE_PLACES_BYTES = 0x0180,
        FIRST_VARIABLE = 0x19
    };
    u16 i;

    wr8(HDMAEN, 0);
    wr8(OBSEL, 0x03);
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(BGMODE, 7);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0x40);
    wr8(BG2SC, 0x45);
    wr8(BG3SC, 0x4C);
    wr8(BG4SC, 0);
    wr8(BG12NBA, 0x55);
    wr8(BG34NBA, 0);
    wr8(BG3HOFS, 0);
    wr8(BG3HOFS, 0);
    wr8(BG3VOFS, 0);
    wr8(BG3VOFS, 0);
    wr8(VMAIN, 0x80);
    wr8(M7SEL, 0);
    wr8(W12SEL, BOTH_WINDOWS_INSIDE);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, BOTH_WINDOWS_INSIDE);
    wr8(WH0, 8);
    wr8(WH1, 0xF7);
    wr8(WH2, 0);
    wr8(WH3, 0);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TM, LAYERS_1_2_SPRITES);
    wr8(TS, SPRITES);
    wr8(TMW, LAYERS_1_2_SPRITES);
    wr8(TSW, SPRITES);
    wr8(CGWSEL, 0x02);
    wr8(CGADSUB, 0x23);
    wr8(COLDATA, 0xE0);
    wr8(SETINI, 0);
    wr8(NMITIMEN, 0);
    wr8(WRIO, 0xFF);
    wr8(WRMPYA, 0);
    wr8(WRMPYB, 0);
    wr8(WRDIVL, 0);
    wr8(WRDIVH, 0);
    wr8(WRDIVB, 0);
    wr8(HTIMEL, 0);
    wr8(HTIMEH, 0);
    wr8(VTIMEL, 0);
    wr8(VTIMEH, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);

    for (i = 0; i != SPRITE_PLACES_BYTES; i += 2) {
        wr16(world_picture_list + i, 0);
    }
    for (i = FIRST_VARIABLE; i != 0x0100; i++) {
        wr8(world_direct_page + i, 0);
    }
}

/*
 * @routine EE:9146 WorldStartRide
 * WHAT IT DOES: Sets the interrupts for a ride over the world map, in the air, on a chocobo or along
 * the sea floor, and starts its main loop.
 * HOW: A long jump to the vertical blank routine goes to $1500 and one to the screen timer's
 * routine to $1504. The chocobo, view 2, has a timer routine of its own.
 * WAITS: as the main loop does.
 * Entry: the map and pictures loaded, the kind of view in $20. Exit: nothing.
 */
void WorldStartRide(void)
{
    enum { VIEW_CHOCOBO = 2 };

    set_interrupt_jump(interrupt_jump_vblank, at_WorldVehicleVblank);
    if (rd8(world_view_mode) == VIEW_CHOCOBO) {
        set_interrupt_jump(interrupt_jump_timer, at_WorldTwoLines);
    } else {
        set_interrupt_jump(interrupt_jump_timer, at_WorldVehicleLine);
    }
    WorldRideLoop();
}

/*
 * @routine EE:9181 WorldStartWalk
 * WHAT IT DOES: Sets the interrupts for the world map on foot and starts its main loop.
 * HOW: Long jumps to the vertical blank routine at $1500 and to the screen timer's at $1504.
 * WAITS: as the main loop does.
 * Entry: the map and pictures loaded. Exit: nothing.
 */
void WorldStartWalk(void)
{
    set_interrupt_jump(interrupt_jump_vblank, at_WorldWalkVblank);
    set_interrupt_jump(interrupt_jump_timer, at_WorldWalkLine);
    WorldWalkLoop();
}

/*
 * @routine EE:91A8 WorldStartTunnelRide
 * WHAT IT DOES: Sets the interrupts for the ride through the tunnel and starts its loop.
 * HOW: Long jumps to the vertical blank routine at $1500 and to the screen timer's at $1504.
 * WAITS: as the ride does.
 * Entry: the ride's pictures loaded. Exit: nothing.
 */
void WorldStartTunnelRide(void)
{
    set_interrupt_jump(interrupt_jump_vblank, at_WorldPictureVblank);
    set_interrupt_jump(interrupt_jump_timer, at_WorldPictureLines);
    WorldTunnelRideLoop();
}
