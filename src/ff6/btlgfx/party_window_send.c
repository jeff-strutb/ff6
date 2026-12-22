/*
 * The party window's share of each vertical blank: one gauge, and one line of hit points if
 * it has changed. The window stands at three places of the third layer's map, $100 words
 * apart, so everything goes out three times.
 */
#include "ff6.h"

enum { CHANNEL_7 = 0x80, HOLDS = 3 };

/* Starts DMA channel 7 on some bytes of bank $7E. */
static void send(u16 vram, u16 from, u16 bytes, u8 channel)
{
    wr16(VMADDL, vram);
    wr16(A1T7L, from);
    wr16(DAS7L, bytes);
    wr8(MDMAEN, channel);
}

/* A row of tiles straight into video memory by the processor. */
static void send_words(u16 vram, const u32 *places, u8 count)
{
    wr16(VMADDL, vram);
    for (u8 i = 0; i < count; i++) {
        wr16(VMDATAL, rd16(places[i]));
    }
}

/*
 * @routine C2:AB8A BattleGfxSendPartyWindow
 * WHAT IT DOES: Sends the lines of tiles that may have changed: two short ones at $5D15 and
 * $5D23, the SwdTech bar if it was drawn, and one member's gauge with his hit points.
 * HOW: The bar is two rows of eight tiles, sent word by word when $7B81 asks. The gauge is
 * the one drawn last, $7B9A less 1; after a stop of the slow transfers ($629B) the
 * frame count picks it instead. A table of routines sends it.
 * WAITS: no.
 * Entry: nothing. Exit: the last value.
 */
u16 BattleGfxSendPartyWindow(void)
{
    enum {
        LINE_BYTES = 0x000E, LINE_1 = 0x5D15, LINE_2 = 0x5D23,
        LINE_1_VRAM = 0x6AB7, LINE_2_VRAM = VER(0x6AF7, 0x6B37),
        BAR_VRAM = 0x7A24, BAR_VRAM_LOWER = 0x7A64, BAR_TILES = 8, GAUGE_BYTES = 0x000C
    };
    static const u32 bar_upper[BAR_TILES] = {
        swordtech_bar_upper, swordtech_bar_upper + 2, swordtech_bar_upper + 4, swordtech_bar_upper + 6, swordtech_bar_upper + 8, swordtech_bar_upper + 10, swordtech_bar_upper + 12, (swordtech_bar_upper + 14)
    };
    static const u32 bar_lower[BAR_TILES] = {
        swordtech_bar_lower, swordtech_bar_lower + 2, swordtech_bar_lower + 4, swordtech_bar_lower + 6, swordtech_bar_lower + 8, swordtech_bar_lower + 10, swordtech_bar_lower + 12, (swordtech_bar_lower + 14)
    };
    u8 member;

    wr8(A1B7, 0x7E);
    wr16(VMADDL, LINE_1_VRAM);
    wr16(DAS7L, LINE_BYTES);
    wr16(A1T7L, LINE_1);
    wr8(MDMAEN, CHANNEL_7);
    wr16(VMADDL, LINE_2_VRAM);
    wr16(DAS7L, LINE_BYTES);
    wr16(A1T7L, LINE_2);
    wr8(MDMAEN, CHANNEL_7);

    if (rd8(swordtech_bar_send) != 0) {
        send_words(BAR_VRAM, bar_upper, BAR_TILES);
        send_words(BAR_VRAM_LOWER, bar_lower, BAR_TILES);
        wr8(swordtech_bar_send, 0);
    }

    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1B7, 0x7E);
    if (rd8(window_row_sent) != 0) {
        wr8(window_row_sent, 0);
        member = (rd8(battle_frame_count) >> 1) & 0x03;
    } else {
        member = (rd8(party_gauge_step) - 1) & 0x03;
    }
    return BattleGfxSendGaugeTable(member * 2, CHANNEL_7, GAUGE_BYTES);
}

/*
 * @routine C2:AC84 BattleGfxSendGauge1
 * WHAT IT DOES: Sends the first member's gauge, then a line of hit points if one waits.
 * HOW: Six tiles from $5C51, to all three places of the window.
 * WAITS: no.
 * Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
 */
u16 BattleGfxSendGauge1(u16 a, u16 y)
{
    send(0x7839, 0x5C51, y, LO(a));
    send(0x7939, 0x5C51, y, LO(a));
    send(0x7A39, 0x5C51, y, LO(a));
    return BattleGfxSendHitPoints(a);
}

/*
 * @routine C2:ACBD BattleGfxSendGauge2
 * WHAT IT DOES: Sends the second member's gauge, then a line of hit points if one waits.
 * HOW: Six tiles from $5C69, to all three places of the window.
 * WAITS: no.
 * Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
 */
u16 BattleGfxSendGauge2(u16 a, u16 y)
{
    send(0x7879, 0x5C69, y, LO(a));
    send(0x7979, 0x5C69, y, LO(a));
    send(0x7A79, 0x5C69, y, LO(a));
    return BattleGfxSendHitPoints(a);
}

/*
 * @routine C2:ACF6 BattleGfxSendGauge3
 * WHAT IT DOES: Sends the third member's gauge, then a line of hit points if one waits.
 * HOW: Six tiles from $5C81, to all three places of the window.
 * WAITS: no.
 * Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
 */
u16 BattleGfxSendGauge3(u16 a, u16 y)
{
    send(0x78B9, 0x5C81, y, LO(a));
    send(0x79B9, 0x5C81, y, LO(a));
    send(0x7AB9, 0x5C81, y, LO(a));
    return BattleGfxSendHitPoints(a);
}

/*
 * @routine C2:AD2F BattleGfxSendGauge4
 * WHAT IT DOES: Sends the fourth member's gauge, then a line of hit points if one waits.
 * HOW: Six tiles from $5C99, to all three places of the window.
 * WAITS: no.
 * Entry: a the DMA channel's bit, y the number of bytes. Exit: as C2:AD65.
 */
u16 BattleGfxSendGauge4(u16 a, u16 y)
{
    send(0x78F9, 0x5C99, y, LO(a));
    send(0x79F9, 0x5C99, y, LO(a));
    send(0x7AF9, 0x5C99, y, LO(a));
    return BattleGfxSendHitPoints(a);
}

/*
 * @routine C2:AD65 BattleGfxSendHitPoints
 * WHAT IT DOES: Sends the line of hit points that was drawn last, if it waits to be sent.
 * HOW: $7B9C asks and is cleared; $7B9D has the line, $FF for none. Four tiles from $5C0D
 * plus 16 for each line go to the three places C2:ADB9 has for it.
 * WAITS: no.
 * Entry: the high byte of A goes back when nothing is sent.
 * Exit: 0 in the low byte if nothing was asked for, $FF if there was no line, 0 when sent.
 */
u16 BattleGfxSendHitPoints(u16 a)
{
    enum { ASKED = VER(party_hp_send_asked, jp_party_hp_send_asked), NO_LINE = 0xFF };
    u8 line, from, to;

    if (rd8(ASKED) == 0) {
        return W(HI(a), 0);
    }
    wr8(ASKED, 0);
    line = rd8(party_hp_line);
    if (line == NO_LINE) {
        return W(HI(a), NO_LINE);
    }
    line = (u8)(line << 1);
    from = LO(rd16(hp_line_offset + line));
    to = (u8)(line << 2);
    wr16(battle_nmi_scratch_6, HOLDS);
    do {
        wr16(VMADDL, rd16(hp_line_vram + to));
        wr16(VMDATAL, rd16(party_hp_tiles + from));
        wr16(VMDATAL, rd16(party_hp_tiles + 2 + from));
        wr16(VMDATAL, rd16(party_hp_tiles + 4 + from));
        wr16(VMDATAL, rd16(party_hp_tiles + 6 + from));
        to += 2;
    } while (dec16(battle_nmi_scratch_6) != 0);
    return 0;
}
