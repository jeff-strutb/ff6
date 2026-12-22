/* Putting the screen, the variables, video memory and the scroll tables in order for a cutscene. */
#include "ff6.h"

/* Writes a zero to each register of a list, in its order. */
static void zero_registers(const u16 *registers, unsigned count)
{
    unsigned i;

    for (i = 0; i < count; i++) {
        wr8(registers[i], 0);
    }
}

/*
 * @routine F0:7711 CutsceneScreenSetup
 * WHAT IT DOES: Clears the screen's and the processor's registers and makes the settings that all
 * cutscenes begin with.
 * HOW: Registers that take two bytes are written twice. Then mode 1 with the maps at $0000 (four
 * screens), $1000 and $1800, tiles at $3000 and $2000, sprites at $6000; all layers and the sprites on
 * the main screen, the third layer on the subscreen, which is added to the second at half strength.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneScreenSetup(void)
{
    static const u16 BEFORE_VIDEO[] = {
        OAMDATA, OAMDATA, MOSAIC, HDMAEN, MDMAEN,
        BG1HOFS, BG1HOFS, BG1VOFS, BG1VOFS, BG2HOFS, BG2HOFS, BG2VOFS, BG2VOFS,
        BG3HOFS, BG3HOFS, BG3VOFS, BG3VOFS, BG4HOFS, BG4HOFS, BG4VOFS, BG4VOFS,
    };
    static const u16 AFTER_VIDEO[] = {
        M7SEL, CGADD, CGDATA, CGDATA, W12SEL, W34SEL, WOBJSEL, WH0, WH2, WH1, WH3,
        WBGLOG, WOBJLOG, TMW, TSW, SETINI, NMITIMEN,
        WRMPYA, WRMPYB, WRDIVL, WRDIVL, WRDIVH, WRDIVB,
        HTIMEL, HTIMEL, HTIMEH, VTIMEL, VTIMEL, VTIMEH, MDMAEN, HDMAEN,
    };

    wr16(WMADDL, 0);
    wr16(OAMADDL, 0);
    zero_registers(BEFORE_VIDEO, sizeof BEFORE_VIDEO / sizeof BEFORE_VIDEO[0]);
    wr16(VMADDL, 0);
    wr16(VMDATAL, 0);
    zero_registers(AFTER_VIDEO, sizeof AFTER_VIDEO / sizeof AFTER_VIDEO[0]);
    wr8(OBSEL, 0x63);
    wr16(OAMADDL, rd16(zero_word));
    wr8(BGMODE, 0x01);
    wr8(BG1SC, 0x03);
    wr8(BG2SC, 0x11);
    wr8(BG3SC, 0x19);
    wr8(BG4SC, 0x19);
    wr8(BG12NBA, 0x23);
    wr8(BG34NBA, 0x22);
    wr8(VMAIN, 0x80);
    wr8(WRIO, 0xFF);
    wr8(WMADDH, 0x7E);
    wr8(TM, 0x1F);
    wr8(TS, 0x04);
    wr8(CGWSEL, 0x02);
    wr8(CGADSUB, 0x42);
    wr8(COLDATA, 0xE0);
}

/*
 * @routine F0:7815 CutsceneVariablesClear
 * WHAT IT DOES: Clears the cutscene program's variables and its scroll tables.
 * HOW: Scroll, timer, pads, step, brightness and the rest go to 0; no block waits to be sent to video
 * memory ($10 is $FFFF), and such a block's bank is $7E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneVariablesClear(void)
{
    wr16(cutscene_layer1_scroll_x, 0);
    wr16(cutscene_layer1_scroll_y, 0);
    wr16(cutscene_layer2_scroll_x, 0);
    wr16(cutscene_layer2_scroll_y, 0);
    wr16(cutscene_layer3_scroll_x, 0);
    wr16(cutscene_layer3_scroll_y, 0);
    wr16(cutscene_countdown, 0);
    wr16(cutscene_pad_held, 0);
    wr16(cutscene_pad_pressed, 0);
    wr16(cutscene_pad_before, 0);
    wr8(cutscene_task_signals, 0);
    wr8(cutscene_frame_count, 0);
    wr8(cutscene_step, 0);
    wr8(cutscene_cleared_byte, 0);
    wr8(cutscene_frame_ready, 0);
    wr8(cutscene_line_channels, 0);
    wr8(cutscene_brightness, 0);
    wr8(title_flash_count, 0);
    wr16(cutscene_send_from, 0);
    wr16(cutscene_send_size, 0);
    wr8(cutscene_send_from + 2, 0x7E);
    wr16(cutscene_send_vram, 0xFFFF);
    CutsceneLineTablesClear();
    CutsceneFirstLayerLines();
}

/*
 * @routine F0:784F CutsceneVideoClear
 * WHAT IT DOES: Fills all 64 KB of video memory with zeros.
 * HOW: Word by word through the port.
 * WAITS: no.
 * Entry: the screen is off. Exit: nothing.
 */
void CutsceneVideoClear(void)
{
    enum { VIDEO_WORDS = 0x8000 };
    u32 left;

    wr16(VMADDL, 0);
    for (left = VIDEO_WORDS; left != 0; left--) {
        wr16(VMDATAL, 0);
    }
}

/*
 * @routine F0:7864 CutsceneLineTablesClear
 * WHAT IT DOES: Clears the tables that hold each line's scroll for the three layers.
 * HOW: Three tables of 224 lines, a word across and a word down for each, from $3D00 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneLineTablesClear(void)
{
    enum { TABLES_BYTES = 0x0A80 };
    u16 i;

    for (i = 0; i < TABLES_BYTES; i++) {
        wr8(cutscene_layer1_lines + i, 0);
    }
}

/* Writes the same scroll value for a number of lines, four bytes apart. */
static void fill_lines(u32 first, u16 lines, u16 scroll)
{
    u16 i;

    for (i = 0; i < lines; i++) {
        wr16(first + i * 4u, scroll);
    }
}

/*
 * @routine F0:7870 CutsceneFirstLayerLines
 * WHAT IT DOES: Sets the first layer's scroll for each line: how far down for the whole picture, and
 * a band of lines moved one screen across.
 * HOW: $011F down for all 224 lines; $0100 across for 65 lines from line 63 on (49 in the Japanese
 * version, which also has 8 lines from line 104 on with nothing down).
 * WAITS: no.
 * Entry: the tables are cleared. Exit: nothing.
 */
void CutsceneFirstLayerLines(void)
{
    enum { ALL_LINES = 224, MOVED_LINES = VER(65, 49) };

    fill_lines(cutscene_layer1_lines + 2, ALL_LINES, 0x011F);
#if JP
    fill_lines(cutscene_layer1_lines + 418, 8, 0x0000);
#endif
    fill_lines(cutscene_layer1_lines + 252, MOVED_LINES, 0x0100);
}

/*
 * @routine F0:7897 CutsceneLineScrollOn
 * WHAT IT DOES: Sets three channels up that scroll the three layers line by line.
 * HOW: Channels 2 to 4 write a layer's two scroll registers, each twice, at every line, from the
 * tables at $3D00, $4080 and $4400 by way of the short lists at F0:78E4. The channels are
 * marked at $31 and start with the next frame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void CutsceneLineScrollOn(void)
{
    enum { TWO_TWICE_BY_LIST = 0x43, CHANNELS = 0x1C, WORK_RAM = 0x7E };

    wr8(DMAP2, TWO_TWICE_BY_LIST);
    wr8(DMAP3, TWO_TWICE_BY_LIST);
    wr8(DMAP4, TWO_TWICE_BY_LIST);
    wr8(A1B2, WORK_RAM);
    wr8(A1B3, WORK_RAM);
    wr8(A1B4, WORK_RAM);
    wr8(DASB2, WORK_RAM);
    wr8(DASB3, WORK_RAM);
    wr8(DASB4, WORK_RAM);
    wr8(BBAD2, LO(BG1HOFS));
    wr16(A1T2L, VER(0x78E4, 0x787E));
    wr8(BBAD3, LO(BG2HOFS));
    wr16(A1T3L, VER(0x78EB, 0x7885));
    wr8(BBAD4, LO(BG3HOFS));
    wr16(A1T4L, VER(0x78F2, 0x788C));
    set8(cutscene_line_channels, CHANNELS);
}
