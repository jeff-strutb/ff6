/* Turning the field's screen off and on, setting up the picture chip, and the transfers
   of the sprites and colours. */
#include "ff6.h"

/* The transfer registers take a register's low address byte as where the bytes go. */
#define PPU_PORT(reg) LO(reg)

/*
 * @routine C0:0374 FieldScreenOff
 * WHAT IT DOES: Blanks the screen and stops transfers and interrupts, before a map is brought in or
 * another part of the game takes over.
 * HOW: Four registers, then interrupts are held off.
 * WAITS: no.
 * Entry: nothing. Exit: 0, the last value written.
 */
u8 FieldScreenOff(void)
{
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    return 0;
}

/*
 * @routine C0:0386 FieldScreenOn
 * WHAT IT DOES: Lets the screen and the vertical blank interrupt run again, with the picture still black.
 * HOW: Starts at a vertical blank, and sets the brightness to 0 for the fade to raise.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FieldScreenOn(void)
{
    while ((rd8(RDNMI) & 0x80) == 0) {
    }
    wr8(NMITIMEN, 0x81);
    wr8(INIDISP, 0);
}

/*
 * @routine C0:0592 FieldSetScreen
 * WHAT IT DOES: Sets the picture chip up for a map, with the screen off.
 * HOW: Sprites from $6000 of video RAM in 16 by 16 and 32 by 32 dots; mode 1 with the third
 * layer in front; tile maps at $4800, $5000 and $5800; the windows, with window 1 leaving out
 * eight dots at each side; colour mathematics limited by the window; and the
 * screen timer at line 215.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSetScreen(void)
{
    enum { TIMER_LINE = 215 };

    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr8(OBSEL, 0x03 | 0x60);
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    wr8(BGMODE, 0x09);
    wr8(MOSAIC, 0);
    wr8(BG1SC, 0x48);
    wr8(BG2SC, 0x50);
    wr8(BG3SC, 0x58);
    wr8(BG12NBA, 0x00);
    wr8(BG34NBA, 0x03);
    wr8(VMAIN, 0x80);
    wr8(CGADD, 0x80);
    wr8(W12SEL, 0x33);
    wr8(W34SEL, 0x03);
    wr8(WOBJSEL, 0xF3);
    wr8(WH0, 8);
    wr8(WH1, 247);
    wr8(WH2, 0);
    wr8(WH3, 255);
    wr8(WBGLOG, 0);
    wr8(WOBJLOG, 0);
    wr8(TMW, 0x17);
    wr8(TSW, 0);
    wr8(CGWSEL, 0x22);
    wr8(COLDATA, 0xE0);
    wr8(SETINI, 0);
    wr8(WRIO, 0xFF);
    wr8(HTIMEL, 0);
    wr8(HTIMEH, 0);
    wr16(VTIMEL, TIMER_LINE);
}

/*
 * @routine C0:0F95 FieldSendToVram
 * WHAT IT DOES: Sends a block of memory to video RAM. Nothing calls it.
 * HOW: Channel 0, two bytes at a time into the two halves of the video port, stepping after the
 * low byte.
 * WAITS: no.
 * Entry: the block's 24-bit address at $2A, its length at $39, the place in video RAM at $3B. Exit: nothing.
 */
void FieldSendToVram(void)
{
    wr8(VMAIN, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x41);
    wr8(BBAD0, PPU_PORT(VMDATAL));
    wr8(A1B0, rd8(field_scratch_pointer + 2));
    wr16(VMADDL, rd16(vram_send_to));
    wr16(A1T0L, rd16(field_scratch_pointer));
    wr16(DAS0L, rd16(vram_send_length));
    wr8(MDMAEN, 1);
}

/*
 * @routine C0:0FBF FieldSendSprites
 * WHAT IT DOES: Sends the sprite list to the picture chip, once a frame.
 * HOW: Channel 0, 544 bytes from $0300 to sprite memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSendSprites(void)
{
    enum { SPRITE_BYTES = 0x0220 };

    wr8(OAMADDL, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x40);
    wr8(BBAD0, PPU_PORT(OAMDATA));
    wr16(A1T0L, PTR(sprite_table));
    wr8(A1B0, 0);
    wr8(DASB0, 0);
    wr16(DAS0L, SPRITE_BYTES);
    wr8(MDMAEN, 1);
}

/*
 * @routine C0:0FE9 FieldHideSprites
 * WHAT IT DOES: Empties the sprite list: every sprite below the picture, all of them of the small size.
 * HOW: Writes line 240 to all 128 sprites, last one first, then clears the 32 bytes that hold
 * the sizes and ninth bits.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldHideSprites(void)
{
    enum { BELOW_PICTURE = 0xF0 };

    for (u16 i = 0x0200; i != 0; i = (u16)(i - 4)) {
        wr8(sprite_rows_loop_base + i, BELOW_PICTURE);
    }
    for (u16 i = 0x20; i != 0; i--) {
        wr8(sprite_table + 511 + i, 0);
    }
}

/*
 * @routine C0:1001 FieldSendColours
 * WHAT IT DOES: Sends all 256 colours to the picture chip, once a frame.
 * HOW: Channel 0, 512 bytes from $7E:7400 to colour memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldSendColours(void)
{
    enum { COLOUR_BYTES = 0x0200 };

    wr8(CGADD, 0);
    wr8(MDMAEN, 0);
    wr8(DMAP0, 0x42);
    wr8(BBAD0, PPU_PORT(CGDATA));
    wr16(A1T0L, PTR(background_colours));
    wr8(A1B0, BANK(background_colours));
    wr8(DASB0, BANK(background_colours));
    wr16(DAS0L, COLOUR_BYTES);
    wr8(MDMAEN, 1);
}
