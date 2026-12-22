/* The menu's vertical blank: waiting for it, and what is sent to the screen in it. */
#include "ff6.h"

/*
 * @routine C3:134D MenuFrameEnd
 * WHAT IT DOES: Ends a frame of the menu: waits for the vertical blank and reads the buttons.
 * HOW: With bit 5 of $46 set C3:8105 has its turn too. While a wait at $20 runs, the
 * buttons just read are thrown away, so that nothing can be pressed during a fade.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuFrameEnd(void)
{
    MenuWaitVblank();
    if (rd8(menu_hands_shown) & 0x20) {
        MenuListSlide();
    }
    MenuPadsRead();
    if (rd8(menu_wait_frames) != 0) {
        wr16(menu_buttons_new, 0);
        wr16(menu_buttons_repeating, 0);
    }
}

/*
 * @routine C3:1368 MenuWaitVblank
 * WHAT IT DOES: Waits for the vertical blank, in which the frame's work is sent, then sets the brightness,
 * the table channels and the mosaic for the next picture.
 * HOW: Turns the interrupt and the pads' own reading on and marks $24; the interrupt clears it
 * when it is done. The processor's other interrupts are let in only while it waits.
 * WAITS: for the vertical blank interrupt to clear $24.
 * Entry: nothing. Exit: nothing.
 */
void MenuWaitVblank(void)
{
    enum { INTERRUPT_AND_PADS = 0x81 };

    wr8(NMITIMEN, INTERRUPT_AND_PADS);
    wr8(menu_frame_ready, INTERRUPT_AND_PADS);
    while (rd8(menu_frame_ready) != 0) {
    }
    wr8(INIDISP, rd8(menu_brightness));
    wr8(HDMAEN, rd8(menu_table_channels));
    wr8(MOSAIC, rd8(menu_mosaic));
    wr8(menu_sound_this_frame, 0);
}

/*
 * @routine C3:1387 MenuVblankInterrupt
 * WHAT IT DOES: The menu's vertical blank interrupt: sends the frame to the screen if one is ready, and
 * lets the wait timer, the event timers and the play time run on.
 * HOW: Saves and restores every register. $24 says that the main program waits, so that a frame
 * is ready; without it nothing is sent and the wait at $20 stands still. The interrupt's
 * acknowledge at $4210 is read before the data bank is set, so with work RAM as the data bank it
 * reads $7E:4210 instead of the register; the hardware clears the mark itself at the picture's start.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuVblankInterrupt(void)
{
    (void)rd8(menu_layer1_map + 2503);
    if (rd8(menu_frame_ready) != 0) {
        u16 wait;

        MenuVblankSend();
        inc16(ending_scene_frame);
        wait = rd16(menu_wait_frames);
        if (wait != 0) {
            wr16(menu_wait_frames, (u16)(wait - 1));
        }
    }
    FieldDoorTimers();
    MenuPlayTimeFrame();
    inc8(menu_blank_count);
    wr8(menu_frame_ready, 0);
}

/*
 * @routine C3:13C7 MenuEmptyInterrupt
 * WHAT IT DOES: The menu's other interrupt, which does nothing.
 * HOW: A bare return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEmptyInterrupt(void)
{
}

/*
 * @routine C3:13C8 MenuPlayTimeFrame
 * WHAT IT DOES: Lets the play time go on by one frame; it stops at 99 hours 59 minutes.
 * HOW: 60 frames make a second at $021E, then minutes and hours carry on up. At 99:59 the
 * seconds are held at 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlayTimeFrame(void)
{
    enum { FRAMES = 60, LAST = 59, MOST_HOURS = 99 };

    if (rd8(play_time_frames) == FRAMES) {
        wr8(play_time_frames, 0);
        if (rd8(play_time_seconds) != LAST) {
            inc8(play_time_seconds);
        } else {
            wr8(play_time_seconds, 0);
            if (rd8(play_time_minutes) != LAST) {
                inc8(play_time_minutes);
            } else {
                wr8(play_time_minutes, 0);
                if (rd8(play_time_hours) != MOST_HOURS) {
                    inc8(play_time_hours);
                }
            }
        }
    }
    if (rd8(play_time_hours) == MOST_HOURS && rd8(play_time_minutes) == LAST) {
        wr8(play_time_seconds, 0);
    }
    inc8(play_time_frames);
}

/*
 * @routine C3:1412 MenuVblankSend
 * WHAT IT DOES: Sends a whole frame to the screen: scrolling, sprites, colours and up to two blocks of
 * video memory.
 * HOW: Stops all transfers, then writes the three layers' places, each low byte first, and calls
 * the senders one by one.
 * WAITS: no; called with the screen off or in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuVblankSend(void)
{
    wr8(HDMAEN, 0);
    wr8(MDMAEN, 0);
    wr8(BG1HOFS, rd8(menu_layer1_across));
    wr8(BG1HOFS, rd8(menu_layer1_across + 1));
    wr8(BG1VOFS, rd8(menu_layer1_down));
    wr8(BG1VOFS, rd8(menu_layer1_down + 1));
    wr8(BG2HOFS, rd8(menu_layer2_across));
    wr8(BG2HOFS, rd8(menu_layer2_across + 1));
    wr8(BG2VOFS, rd8(menu_layer2_down));
    wr8(BG2VOFS, rd8(menu_layer2_down + 1));
    wr8(BG3HOFS, rd8(menu_layer3_across));
    wr8(BG3HOFS, rd8(menu_layer3_across + 1));
    wr8(BG3VOFS, rd8(menu_layer3_down));
    wr8(BG3VOFS, rd8(menu_layer3_down + 1));
    EndingMatrixSend();
    MenuSendSprites();
    MenuSendColours();
    MenuSendVideoFirst();
    MenuSendVideoSecond();
}

/*
 * @routine C3:1463 MenuSendSprites
 * WHAT IT DOES: Sends the sprite list at $0300 to the screen.
 * HOW: A transfer of all 544 bytes from the first sprite on.
 * WAITS: no; called with the screen off or in the vertical blank.
 * Entry: nothing. Exit: 0, the word at $00.
 */
u16 MenuSendSprites(void)
{
    enum { SPRITE_LIST = 0x0300, LIST_BYTES = 0x0220, ONE_REGISTER_TWICE = 0x02, TO_OAMDATA = 0x04 };
    u16 zero = rd16(zero_word);

    wr16(OAMADDL, zero);
    wr8(A1B0, LO(zero));
    wr8(DMAP0, ONE_REGISTER_TWICE);
    wr8(BBAD0, TO_OAMDATA);
    wr16(A1T0L, SPRITE_LIST);
    wr16(DAS0L, LIST_BYTES);
    wr8(MDMAEN, 1);
    return zero;
}

enum { WORDS = 0x01, TO_VMDATA = 0x18 };

/*
 * @routine C3:1488 MenuSendVideoFirst
 * WHAT IT DOES: Sends the first block of video memory a frame asks for.
 * HOW: $14 is where it goes in video memory, $16 to $18 where it is, $12 how many bytes. It
 * is sent every frame, asked for anew or not.
 * WAITS: no; called with the screen off or in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendVideoFirst(void)
{
    wr16(VMADDL, rd16(menu_send_first_to));
    wr8(DMAP0, WORDS);
    wr8(BBAD0, TO_VMDATA);
    wr16(A1T0L, rd16(menu_send_first_from));
    wr8(A1B0, rd8(menu_send_first_from + 2));
    wr16(DAS0L, rd16(menu_send_first_size));
    wr8(MDMAEN, 1);
}

/*
 * @routine C3:14AC MenuSendVideoSecond
 * WHAT IT DOES: Sends the second block of video memory, if there is one.
 * HOW: As the first, with $1B, $1D to $1F and $19. A place of 0 means that there is none.
 * WAITS: no; called with the screen off or in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendVideoSecond(void)
{
    u16 place = rd16(menu_send_second_to);

    if (place == 0) {
        return;
    }
    wr16(VMADDL, place);
    wr8(DMAP0, WORDS);
    wr8(BBAD0, TO_VMDATA);
    wr16(A1T0L, rd16(menu_send_second_from));
    wr8(A1B0, rd8(menu_send_second_from + 2));
    wr16(DAS0L, rd16(menu_send_second_size));
    wr8(MDMAEN, 1);
}

/*
 * @routine C3:14D2 MenuSendColours
 * WHAT IT DOES: Sends all 256 colours from $7E:3049, if bit 0 of $45 allows it.
 * HOW: A transfer of 512 bytes from the first colour on.
 * WAITS: no; called with the screen off or in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendColours(void)
{
    enum { COLOURS = 0x3049, COLOUR_BYTES = 0x0200, ONE_REGISTER_TWICE = 0x02, TO_CGDATA = 0x22 };

    if (!(rd8(menu_mode_flags) & 0x01)) {
        return;
    }
    wr8(CGADD, rd8(zero_word));
    wr8(DMAP0, ONE_REGISTER_TWICE);
    wr8(BBAD0, TO_CGDATA);
    wr16(A1T0L, COLOURS);
    wr8(A1B0, 0x7E);
    wr16(DAS0L, COLOUR_BYTES);
    wr8(MDMAEN, 1);
}
