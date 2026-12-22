/* The interrupts of the scene that draws its picture into work RAM and sends it whole. */
#include "ff6.h"

/* Sends rows of the drawn picture, 80 bytes each out of 256, to rows of the
   mode 7 map, 128 bytes apart. Stops when the source reaches `end`. */
static void send_picture_rows(u16 from, u16 vram, u16 end)
{
    enum { PICTURE_BANK = 0x7F, ROW_BYTES = 0x50, MAP_ROW = 0x80, PICTURE_ROW = 0x100 };

    wr8(VMAIN, 0);
    do {
        wr16(VMADDL, vram);
        wr8(DMAP0, 0);
        wr8(BBAD0, 0x18);
        wr16(A1T0L, from);
        wr8(A1B0, PICTURE_BANK);
        wr8(DAS0L, ROW_BYTES);
        wr8(DAS0H, 0);
        wr8(MDMAEN, 1);
        vram = (u16)(vram + MAP_ROW);
        from = (u16)(from + PICTURE_ROW);
    } while (from != end);
}

/* A matrix register takes its low byte and then its high byte. */
static void set_matrix(u32 reg, u32 low_place, u32 high_place)
{
    wr8(reg, rd8(low_place));
    wr8(reg, rd8(high_place));
}

/*
 * @routine EE:A94D WorldPictureVblank
 * WHAT IT DOES: Vertical blank of the scene with the drawn picture. Sets the matrix and
 * sends either the colours or the lower 62 rows of the picture.
 * HOW: The matrix comes from $3D to $42, its centre is fixed at $200, $1E0. With $24
 * at 0 the colours and the scroll go out; else the picture is ready and its
 * lower part goes to the map, the upper part follows at the foot of the screen
 * (WorldPictureLines). Then the scan line interrupt is set for line $10, where the
 * screen comes on.
 * WAITS: no.
 * Entry: installed as the vertical blank interrupt. Exit: nothing; every register is
 * as it was.
 */
void WorldPictureVblank(void)
{
    (void)rd8(RDNMI);
    inc8(world_vblank_word_1);
    MenuDoorPlayTime();

    wr8(M7X, 0x00);
    wr8(M7X, 0x02);
    wr8(M7Y, 0xE0);
    wr8(M7Y, 0x01);
    set_matrix(M7A, trench_matrix_a, trench_matrix_a + 1);
    set_matrix(M7B, trench_matrix_b, world_gone_y);
    set_matrix(M7C, trench_matrix_c, trench_matrix_c + 1);
    set_matrix(M7D, trench_matrix_a, trench_matrix_a + 1);

    if (rd8(world_frames_passed) == 0) {
        wr8(CGADD, 0);
        wr16(DMAP0, 0x2200);
        wr16(A1T0L, PTR(world_colours));
        wr8(A1B0, BANK(world_colours));
        wr16(DAS0L, 0x200);
        wr8(MDMAEN, 1);
        wr8(BG1HOFS, 0x80);
        wr8(BG1HOFS, 0x01);
        wr8(BG1VOFS, 0x70);
        wr8(BG1VOFS, 0x01);
    } else {
        send_picture_rows(0xA618, 0x1318, 0xE418);
    }
    wr8(tunnel_line_turn, 0);
    wr8(VTIMEL, 0x10);
    wr8(NMITIMEN, 0xB1);
}

/*
 * @routine EE:AA35 WorldPictureLines
 * WHAT IT DOES: Scan line interrupt of the scene with the drawn picture: turns the
 * screen on at its top line and off again at its bottom line, and uses the dark lines
 * below to send the picture's first 16 rows.
 * HOW: $FE says which of the two it is. The first asks for line $D0 next and sets the
 * brightness at $23; the second turns the scan line interrupts off for this
 * frame, turns the screen off and sends rows if $24 says the picture is ready.
 * WAITS: no.
 * Entry: installed as the scan line interrupt. Exit: nothing; every register is as it
 * was.
 */
void WorldPictureLines(void)
{
    (void)rd8(TIMEUP);
    if (rd8(tunnel_line_turn) == 0) {
        inc8(tunnel_line_turn);
        wr8(VTIMEL, 0xD0);
        wr8(INIDISP, rd8(world_brightness));
        return;
    }
    wr8(NMITIMEN, 0x81);
    wr8(INIDISP, 0x80);
    if (rd8(world_frames_passed) != 0) {
        send_picture_rows(0x9618, 0x0B18, 0xA618);
    }
}
