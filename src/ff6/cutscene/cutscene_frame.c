/* A cutscene's frame: the wait for the vertical blank, the pads, the interrupts and what they send. */
#include "ff6.h"

/*
 * @routine F0:71FD CutsceneFrameWait
 * WHAT IT DOES: Waits for the vertical blank in which the frame just built is sent, then takes the
 * brightness and the line channels over and reads the pads.
 * HOW: $17 is set as the sign that a frame is ready; the interrupt clears it. Interrupts by line
 * are let through only during the wait.
 * WAITS: for the vertical blank interrupt.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneFrameWait(void)
{
    enum { INTERRUPT_AND_PADS = 0x81 };

    wr8(NMITIMEN, INTERRUPT_AND_PADS);
    wr8(cutscene_frame_ready, INTERRUPT_AND_PADS);
    while (rd8(cutscene_frame_ready) != 0) {
    }
    wr8(INIDISP, rd8(cutscene_brightness));
    wr8(HDMAEN, rd8(cutscene_line_channels));
    CutscenePadRead();
}

/*
 * @routine F0:721B CutscenePadRead
 * WHAT IT DOES: Notes the first pad's buttons: held ($04), held a frame ago ($08) and newly pressed ($06).
 * HOW: New ones are found from the two readings before this one, so they come a frame late.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutscenePadRead(void)
{
    u16 not_before = (u16)~rd16(cutscene_pad_before);

    wr16(cutscene_pad_pressed, rd16(cutscene_pad_held) & not_before);
    wr16(cutscene_pad_before, rd16(cutscene_pad_held));
    wr16(cutscene_pad_held, rd16(JOY1L));
}

/*
 * @routine F0:7233 CutsceneVblankInterrupt
 * WHAT IT DOES: The cutscenes' vertical blank interrupt: sends a finished frame and counts time.
 * HOW: Saves and restores every register. Only if $17 says that a frame is ready is it sent, the
 * wait timer at $15 counted down to 0 and the frame counter at $18 counted up. The interrupt's
 * mark is read at $4210 before the data bank is set, so with work RAM as the data bank it is $7E:4210
 * that is read; the hardware clears its mark itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneVblankInterrupt(void)
{
    (void)rd8(cutscene_layer2_lines + 400);
    if (rd8(cutscene_frame_ready) != 0) {
        u16 timer;

        CutsceneFrameSend();
        timer = rd16(cutscene_countdown);
        if (timer != 0) {
            wr16(cutscene_countdown, (u16)(timer - 1));
        }
        (void)inc8(cutscene_frame_count);
    }
    wr8(cutscene_frame_ready, 0);
}

/*
 * @routine F0:7264 CutsceneEmptyInterrupt
 * WHAT IT DOES: The cutscenes' other interrupt, which does nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneEmptyInterrupt(void)
{
}

/* A scroll register takes its low byte and then its high one. */
static void send_scroll(u32 reg, u32 low, u32 high)
{
    wr8(reg, rd8(low));
    wr8(reg, rd8(high));
}

/*
 * @routine F0:7265 CutsceneFrameSend
 * WHAT IT DOES: Sends a frame: the scroll of three layers, the sprites, the colours and a block of tiles.
 * HOW: The channels are stopped first.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void CutsceneFrameSend(void)
{
    wr8(HDMAEN, 0);
    wr8(MDMAEN, 0);
    send_scroll(BG1HOFS, cutscene_layer1_scroll_x, cutscene_layer1_scroll_x + 1);
    send_scroll(BG1VOFS, cutscene_layer1_scroll_y, cutscene_layer1_scroll_y + 1);
    send_scroll(BG2HOFS, cutscene_layer2_scroll_x, cutscene_layer2_scroll_x + 1);
    send_scroll(BG2VOFS, cutscene_layer2_scroll_y, cutscene_layer2_scroll_y + 1);
    send_scroll(BG3HOFS, cutscene_layer3_scroll_x, cutscene_layer3_scroll_x + 1);
    send_scroll(BG3VOFS, cutscene_layer3_scroll_y, cutscene_layer3_scroll_y + 1);
    CutsceneSpritesSend();
    CutsceneColoursSend();
    CutsceneTilesSend();
}

/*
 * @routine F0:72B0 CutsceneSpritesSend
 * WHAT IT DOES: Sends the sprite list at $0300 to the sprite memory.
 * HOW: Channel 0, $220 bytes; bank 0 comes from the zero word at $00.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void CutsceneSpritesSend(void)
{
    u16 zero = rd16(zero_word);

    wr16(OAMADDL, zero);
    wr8(A1B0, LO(zero));
    wr8(DMAP0, 0x02);
    wr8(BBAD0, 0x04);
    wr16(A1T0L, PTR(cutscene_sprites));
    wr16(DAS0L, 0x0220);
    wr8(MDMAEN, 0x01);
}

/*
 * @routine F0:72D5 CutsceneTilesSend
 * WHAT IT DOES: Sends the block that is waiting, if there is one, to video memory.
 * HOW: Its place in video memory at $10, $FFFF for none; its address at $12 (three bytes); its size at
 * $0E. The order stays, so the block goes again each frame until it is changed.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void CutsceneTilesSend(void)
{
    enum { NOTHING = 0xFFFF };
    u16 to = rd16(cutscene_send_vram);

    if (to == NOTHING) {
        return;
    }
    wr16(VMADDL, to);
    wr8(DMAP0, 0x01);
    wr8(BBAD0, 0x18);
    wr16(A1T0L, rd16(cutscene_send_from));
    wr8(A1B0, rd8(cutscene_send_from + 2));
    wr16(DAS0L, rd16(cutscene_send_size));
    wr8(MDMAEN, 0x01);
}

/*
 * @routine F0:72FE CutsceneColoursSend
 * WHAT IT DOES: Sends all 256 colours from $7E:3000.
 * HOW: Channel 0, $200 bytes.
 * WAITS: no.
 * Entry: in the vertical blank. Exit: nothing.
 */
void CutsceneColoursSend(void)
{
    enum { COLOURS = 0x7E3000 };

    wr8(CGADD, rd8(zero_word));
    wr8(DMAP0, 0x02);
    wr8(BBAD0, 0x22);
    wr16(A1T0L, PTR(COLOURS));
    wr8(A1B0, BANK(COLOURS));
    wr16(DAS0L, 0x0200);
    wr8(MDMAEN, 0x01);
}
