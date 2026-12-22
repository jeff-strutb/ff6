/* The frames of the battle's menu windows, drawn once and kept in video memory. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    MAP_BYTES = 0x0200,

    /* Frames, as the list at C2:DD9E numbers them: width, height and place. */
    FRAME_ENEMIES = 0,
    FRAME_PARTY = 1
};

static u16 draw_frame(u16 a, u8 frame)
{
    return BattleGfxDrawFrame(W(HI(a), frame));
}

static u16 send_map(u16 a, u8 place)
{
    return BattleGfxSendFrameMap(W(HI(a), place));
}

/* Keeps a copy of the map being drawn. */
static void keep_map(u32 to)
{
    for (u16 i = 0; i != MAP_BYTES; i += 2) {
        wr16(to + i, rd16(frame_map + i));
    }
}

/*
 * @routine C1:5208 BattleGfxClearFrameMap
 * WHAT IT DOES: Clears the map that window frames are drawn in.
 * HOW: $300 bytes from $8D13 become the empty tile $0FF.
 * WAITS: no.
 * Entry: $0000 is zero. Exit: 0.
 */
u16 BattleGfxClearFrameMap(void)
{
    u16 at = rd16(zero_word);

    do {
        wr16(frame_map + at, 0x00FF);
        at += 2;
    } while (at != 0x0300);
    return 0;
}

/*
 * @routine C1:5242 BattleGfxKeepReadyMaps
 * WHAT IT DOES: Makes the three ready screen maps that the command window is swapped with.
 * HOW: Keeps the map with the two main frames and the command frame as it is, draws the
 * main frames and the narrower frame $0E over it for the second and $0D for the third.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxKeepReadyMaps(void)
{
    u16 a;

    keep_map(ready_map_usual);
    a = draw_frame(0, FRAME_ENEMIES);
    a = draw_frame(a, FRAME_PARTY);
    (void)draw_frame(a, 0x0E);
    keep_map(ready_map_short);
    a = draw_frame(0, FRAME_ENEMIES);
    a = draw_frame(a, FRAME_PARTY);
    (void)draw_frame(a, 0x0D);
    keep_map(VER(ready_map_other, frame_map + 768));
    return 0;
}

/*
 * @routine C1:5299 BattleGfxDrawWindowFrames
 * WHAT IT DOES: Draws the frames of all menu windows at the start of a battle and sends
 * them to video memory.
 * HOW: Draws in one map and sends it each time another frame is in it, so the later maps
 * hold the earlier frames too where nothing covers them. The third has the pattern of the
 * three Slot reels.
 * WAITS: no; the display must be off.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawWindowFrames(void)
{
    u16 a = BattleGfxClearFrameMap();

    a = draw_frame(0, FRAME_ENEMIES);
    (void)draw_frame(a, FRAME_PARTY);
    a = send_map(0, 0);
    (void)draw_frame(a, 2);
    a = BattleGfxKeepReadyMaps();
    a = send_map(a, 1);
    (void)draw_frame(a, 3);
    a = BattleGfxDrawReelFrames();
    a = send_map(a, 2);
    a = draw_frame(a, 4);
    a = send_map(a, 3);
    a = draw_frame(a, 7);
    a = BattleGfxDrawFrameBehind(W(HI(a), 5));
    a = send_map(a, 4);
    a = draw_frame(a, 6);
    a = send_map(a, 5);
    a = draw_frame(a, 8);
    (void)send_map(a, 6);
    a = BattleGfxClearFrameMap();
    a = draw_frame(a, 9);
    (void)send_map(a, 7);
    a = BattleGfxClearFrameMap();
    a = draw_frame(a, 0x0A);
    (void)send_map(a, 8);
}

/*
 * @routine C1:530A BattleGfxDrawReelRow
 * WHAT IT DOES: Draws one row of the background of the three Slot reels.
 * HOW: Four tiles that follow each other, the same in each reel; the reels are five tiles
 * apart.
 * WAITS: no.
 * Entry: A the first map word, X the row's offset in the map. Exit: nothing.
 */
void BattleGfxDrawReelRow(u16 a, u16 x)
{
    wr16(frame_map + 82 + x, a);
    wr16(frame_map + 92 + x, a);
    wr16(frame_map + 102 + x, a);
    a++;
    wr16(frame_map + 84 + x, a);
    wr16(frame_map + 94 + x, a);
    wr16(frame_map + 104 + x, a);
    a++;
    wr16(frame_map + 86 + x, a);
    wr16(frame_map + 96 + x, a);
    wr16(frame_map + 106 + x, a);
    a++;
    wr16(frame_map + 88 + x, a);
    wr16(frame_map + 98 + x, a);
    wr16(frame_map + 108 + x, a);
}

/*
 * @routine C1:5332 BattleGfxDrawReelFrames
 * WHAT IT DOES: Draws the background of the three Slot reels, six rows.
 * HOW: The last two rows are the first two turned upside down (bit 15 of the map word).
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxDrawReelFrames(void)
{
    enum { MAP_ROW = 0x40 };

    BattleGfxDrawReelRow(0x2A68, 0 * MAP_ROW);
    BattleGfxDrawReelRow(0x2A78, 1 * MAP_ROW);
    BattleGfxDrawReelRow(0x2A6C, 2 * MAP_ROW);
    BattleGfxDrawReelRow(0x2A7C, 3 * MAP_ROW);
    BattleGfxDrawReelRow(0xAA78, 4 * MAP_ROW);
    BattleGfxDrawReelRow(0xAA68, 5 * MAP_ROW);
    return 0;
}

/*
 * @routine C1:5370 BattleGfxSendFrameMap
 * WHAT IT DOES: Sends the map with the window frames to one of its places in video memory.
 * HOW: $200 bytes at once; C2:DD8C lists the places.
 * WAITS: no; the display must be off.
 * Entry: the place's number; the high byte of A is 0. Exit: $80, as the transfer leaves it.
 */
u16 BattleGfxSendFrameMap(u16 a)
{
    enum { DMA_STARTED = 0x80 };
    u16 vram = rd16(frame_map_vram + W(HI(a), a << 1));

    wr16(battle_nmi_scratch_6, MAP_BYTES);
    BattleGfxSendToVideo(WORK_RAM, PTR(frame_map), vram);
    return DMA_STARTED;
}

/*
 * @routine C1:5389 BattleGfxDrawFrameHighTiles
 * WHAT IT DOES: Draws a window frame with the tiles from $80 on.
 * HOW: Tile base $80, attributes $28.
 * WAITS: no.
 * Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
 */
u16 BattleGfxDrawFrameHighTiles(u16 a)
{
    wr8(window_tile_base, 0x80);
    return BattleGfxDrawFrameWith(0x28, W(HI(a), a << 2));
}

/*
 * @routine C1:5394 BattleGfxDrawFrameBehind
 * WHAT IT DOES: Draws a window frame that other layers cover.
 * HOW: Tile base 0, attributes $0A, those of the usual frame without the priority bit.
 * WAITS: no.
 * Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
 */
u16 BattleGfxDrawFrameBehind(u16 a)
{
    wr8(window_tile_base, 0);
    return BattleGfxDrawFrameWith(0x0A, W(HI(a), a << 2));
}

/*
 * @routine C1:539D BattleGfxDrawFrame
 * WHAT IT DOES: Draws a window frame.
 * HOW: Tile base 0, attributes $2A.
 * WAITS: no.
 * Entry: the frame's number; the high byte of A is 0. Exit: the attributes.
 */
u16 BattleGfxDrawFrame(u16 a)
{
    wr8(window_tile_base, 0);
    return BattleGfxDrawFrameWith(0x2A, W(HI(a), a << 2));
}

/* Goes back to the frame's first cell. */
static void to_first_cell(void)
{
    wr16(display_scratch_1, rd16(frame_map_at));
}

/* Draws one row of the frame from two pairs of tiles that repeat. */
static u16 draw_row(u32 first_pair, u32 second_pair)
{
    wr16(display_scratch_10, rd16(first_pair));
    wr16(display_scratch_11, rd16(second_pair));
    wr8(display_scratch_2, rd8(frame_width));
    return BattleGfxFrameFillRow();
}

/* Offset of the frame's last column. */
static u8 last_column(void)
{
    return (u8)((u8)(rd8(frame_width) - 1) << 1);
}

/*
 * @routine C1:53A4 BattleGfxDrawFrameWith
 * WHAT IT DOES: Draws a window frame of any size, its background with it.
 * HOW: Takes width, height and place from C2:DD9E. Rows first, each from four tiles that
 * repeat: the top edge, the background in four rows by turns, the bottom edge. The two
 * sides then go over them, two tiles by turns, and the four corners last.
 * WAITS: no.
 * Entry: A the attributes, X the entry's offset; $007C is added to every tile number;
 * $0000 is zero. Exit: the attributes.
 */
u16 BattleGfxDrawFrameWith(u8 a, u16 x)
{
    enum { ENTRY_BYTES = 4, MAP_ROW = 0x40 };
    u16 i;
    u16 left;
    u8 column;

    wr8(window_frame_attributes, a);
    i = rd16(zero_word);
    do {
        wr8(frame_width + i, rd8(window_frame_list + x));
        x++;
        i++;
    } while (i != ENTRY_BYTES);

    to_first_cell();
    wr8(display_scratch_3, 0);
    wr8(display_scratch_2 + 1, (u8)(rd8(frame_height) - 2));
    left = draw_row(frame_top, frame_top + 2);
    left = BattleGfxFrameMoveOn(W(HI(left), MAP_ROW));
    do {
        u16 pattern = W(HI(left), rd8(display_scratch_3) & 0x0F);

        left = draw_row(frame_pattern + pattern, frame_pattern + 2 + pattern);
        wr8(display_scratch_3, (u8)(rd8(display_scratch_3) + 4));
        left = BattleGfxFrameMoveOn(W(HI(left), MAP_ROW));
    } while (dec8(display_scratch_2 + 1) != 0);
    (void)draw_row(frame_bottom, frame_bottom + 2);

    to_first_cell();
    wr8(display_scratch_2, rd8(frame_height));
    wr8(display_scratch_10, rd8(frame_left));
    wr8(display_scratch_10 + 1, rd8(frame_left + 1));
    left = BattleGfxFrameDrawSide(rd16(zero_word));

    to_first_cell();
    wr8(display_scratch_2, rd8(frame_height));
    wr8(display_scratch_10, rd8(frame_right));
    wr8(display_scratch_10 + 1, rd8(frame_right + 1));
    column = last_column();
    left = BattleGfxFrameDrawSide(W(HI(left), column));

    to_first_cell();
    i = rd16(zero_word);
    BattleGfxFramePutTile_x16(rd8(frame_corners), i);
    column = last_column();
    BattleGfxFramePutTile_x16(rd8(frame_corners + 1), W(HI(left), column));
    i = (u16)(W(HI(left), rd8(frame_height) - 1) << 6);
    wr16(display_scratch_1, (u16)(i + rd16(frame_map_at)));
    BattleGfxFramePutTile_x16(rd8(frame_corners + 2), 0);
    column = last_column();
    BattleGfxFramePutTile_x16(rd8(frame_corners + 3), column);
    return a;
}
