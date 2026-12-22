/* What the battle sends to video memory, sprite memory and palettes in the vertical blank. */
#include "ff6.h"

enum {
    CHANNEL_7 = 0x80,     /* MDMAEN bit of the channel all of these use */
    TO_VRAM_WORDS = 0x01, /* DMAP: two registers, low byte then high */
    VRAM_PORT = 0x18,     /* BBAD: VMDATAL */
    WORK_RAM = 0x7E,
    ROW_BYTES = 0x40
};

/*
 * @routine C1:0469 BattleGfxSendScreenRows
 * WHAT IT DOES: Sends one of the ready made screen maps to video memory, one row of 32
 * tiles a frame.
 * HOW: $64B8 is the map's number, 0 for none; $64B9 counts the eight frames. The row
 * comes from the frame counter at $0098, so the eight may start anywhere.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
 */
u16 BattleGfxSendScreenRows(u16 a)
{
    u8 map = rd8(ready_map_asked);
    u16 row, source;

    if (map == 0) {
        return W(HI(a), 0);
    }
    if (rd8(ready_map_rows_left) == 0) {
        wr8(ready_map_rows_left, 8);
    }
    row = W(HI(a), (rd8(battle_frame_count) & 7) << 1);
    wr16(VMADDL, rd16(ready_map_row_vram + row));
    source = rd16(ready_map_addresses + (rd16(ready_map_asked) & 0x00FF) * 2);
    source += rd16(map_row_offsets + row);
    wr16(A1T7L, source);
    wr16(DAS7L, ROW_BYTES);
    wr8(A1B7, WORK_RAM);
    wr8(DMAP7, TO_VRAM_WORDS);
    wr8(BBAD7, VRAM_PORT);
    wr8(MDMAEN, CHANNEL_7);
    if (dec8(ready_map_rows_left) == 0) {
        wr8(ready_map_asked, 0);
    }
    return CHANNEL_7;
}

/*
 * @routine C1:04CA BattleGfxSendWindowRows
 * WHAT IT DOES: Sends a drawn menu window to video memory, one row of 32 tiles a frame.
 * HOW: $7BBB asks for it and is cleared after the eighth row, which is what everybody
 * who draws a window looks at. $7BBE is the place in video memory, $7BC0 the one in work
 * RAM, and the row again comes from the frame counter.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
 */
u16 BattleGfxSendWindowRows(u16 a)
{
    u16 row, to, from;

    if (rd8(window_send_asked) == 0) {
        return W(HI(a), 0);
    }
    inc8(window_row_sent);
    if (rd8(window_rows_left) == 0) {
        wr8(window_rows_left, 8);
    }
    row = W(HI(a), (rd8(battle_frame_count) & 7) << 1);
    to = rd16(window_send_vram);
    to += rd16(window_row_vram_steps + row);
    from = rd16(window_send_from);
    from += rd16(map_row_offsets + row);
    wr16(battle_nmi_scratch_6, ROW_BYTES);
    BattleGfxSendToVideo(WORK_RAM, from, to);
    if (dec8(window_rows_left) == 0) {
        wr8(window_send_asked, 0);
    }
    return CHANNEL_7;
}

/* A layer's scroll that puts a drawn picture at a place: its corner less the place. */
static void store_offset(u32 to, u32 corner, u32 place)
{
    u16 at = rd16(corner);

    wr16(to, at - rd16(place));
}

/*
 * @routine C1:05A1 BattleGfxSendAnimationPicture
 * WHAT IT DOES: Sends the next picture of a spell or attack animation to video memory,
 * as a map of 16 by 16 tiles, and sets the scrolling that puts it at its place. Two
 * animations can run, one on each of two layers.
 * HOW: $7B15 and $7B21 say that a layer has something new. $60A7 and $60A8 leave the
 * map out and set the scrolling alone. The picture fills a quarter of its layer's screen
 * map; $62C8 and $62C9 pick the quarter and go back to the first afterwards. The second
 * layer's scrolling goes in only while it uses scroll table 5.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the last value used.
 */
u16 BattleGfxSendAnimationPicture(u16 a)
{
    u16 quarter, picture, to;
    u8 bank, table;

    if (rd8(layer1_map_asked) != 0) {
        wr8(layer1_map_asked, 0);
        if (rd8(animation_a_keep_map) == 0) {
            quarter = W(HI(a), rd8(animation_a_map_quarter) << 1);
            wr16(battle_nmi_scratch_6, rd16(animation_a_vram + quarter));
            wr8(animation_a_map_quarter, 0);
            bank = rd8(layer1_map_from + 2);
            picture = rd16(layer1_map_from);
            (void)BattleGfxSendHalfRows(bank, picture);
        }
        store_offset(animation_a_scroll_x, layer1_middle_x, layer1_map_x);
        store_offset(animation_a_scroll_y, layer1_middle_y, layer1_map_y);
        a = 0;
    }

    if (rd8(layer3_map_asked) == 0) {
        return W(HI(a), 0);
    }
    wr8(layer3_map_asked, 0);
    if (rd8(animation_b_keep_map) == 0) {
        switch (rd8(animation_b_map_quarter)) {
        case 0:
            to = 0x5400;
            break;
        case 1:
            to = 0x5410;
            break;
        case 2:
            to = 0x5600;
            break;
        default:
            to = 0x5610;
            break;
        }
        wr8(animation_b_map_quarter, 0);
        bank = rd8(layer3_map_from + 2);
        picture = rd16(layer3_map_from);
        wr16(battle_nmi_scratch_6, to);
        a = BattleGfxSendHalfRows(bank, picture);
    }
    table = rd8(scroll_table_choice + 2) & 0x7F;
    if (table != 5) {
        return W(HI(a), table);
    }
    store_offset(scroll_table_c, layer3_middle_x, layer3_map_x);
    store_offset(scroll_table_c + 2, layer3_middle_y, layer3_map_y);
    return 0;
}

/*
 * @routine C1:0640 BattleGfxSendTileStrip
 * WHAT IT DOES: Sends 128 bytes from $60B3 to video memory when that was asked for.
 * HOW: $6316 asks, $6317 is the place in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSendTileStrip(void)
{
    if (rd8(tile_strip_asked) == 0) {
        return;
    }
    wr8(tile_strip_asked, 0);
    wr16(battle_nmi_scratch_6, 0x0080);
    BattleGfxSendToVideo(WORK_RAM, PTR(single_number_tiles), rd16(tile_strip_vram));
}

/* Readies 128 bytes; the bank and mode are set already. */
static void ready_part(u32 from, u32 to)
{
    wr16(A1T7L, rd16(from));
    wr16(VMADDL, rd16(to));
    wr16(DAS7L, 0x0080);
}

/*
 * @routine C1:09DE BattleGfxSendFigureQuarter
 * WHAT IT DOES: Sends a quarter of a tile block, twice 128 bytes, to video memory.
 * HOW: The quarter picks its two sources and two places from the words at C2:D2C4. The
 * channel's bank and mode are set by the caller.
 * WAITS: no.
 * Entry: the quarter, 0 to 3, in the low byte of A. Exit: $80.
 */
u16 BattleGfxSendFigureQuarter(u16 a)
{
    u16 index = W(HI(a), LO(a) << 1);

    ready_part(tile_quarter_from_a + index, tile_quarter_vram_a + index);
    wr16(MDMAEN, CHANNEL_7);
    ready_part(tile_quarter_from_b + index, tile_quarter_vram_b + index);
    wr8(MDMAEN, CHANNEL_7);
    return CHANNEL_7;
}

/* Colours from work RAM, following on those already sent. */
static void send_colours(u16 from, u16 bytes)
{
    wr16(A1T7L, from);
    wr8(A1B7, WORK_RAM);
    wr16(DAS7L, bytes);
    wr8(MDMAEN, CHANNEL_7);
}

/* One of the four parts of a picture. The 16-bit store clears HDMAEN as well. */
static void send_picture_part(u32 from, u32 to)
{
    ready_part(from, to);
    wr16(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:0A16 BattleGfxSendFrame
 * WHAT IT DOES: The transfers every frame starts with: screen off, the sprites, all 256
 * colours, and this frame's share of the party's and the text's tiles.
 * HOW: The sprite list at $0300; the colours in three pieces, $7E00 (80), $EC11 (48) and
 * $7F00 (128). Unless $62BD says no, one of 32 pieces of 128 bytes of bank $7F goes by
 * the frame counter, with a quarter of a tile block; $7BAD can ask for a second quarter
 * at once. Then 64 bytes from $5FED, and last, when $64BB asks, four pieces of a picture
 * in bank $D8.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxSendFrame(void)
{
    u8 quarter, asked;
    u16 a, piece;

    wr8(HDMAEN, 0);
    wr8(A1B7, 0);
    wr8(DASB7, 0);
    (void)rd8(STAT78);
    wr8(INIDISP, 0x80);

    wr16(OAMADDL, 0);
    wr16(DMAP7, 0x0400);
    wr16(A1T7L, PTR(sprite_table));
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, CHANNEL_7);

    wr8(CGADD, 0);
    wr16(DMAP7, 0x2202);
    send_colours(PTR(battle_colours), 0x00A0);
    send_colours(PTR(background_colours_now), 0x0060);
    send_colours(PTR(enemy_palettes), 0x0100);

    wr8(DMAP7, TO_VRAM_WORDS);
    wr8(BBAD7, VRAM_PORT);
    if (rd8(figure_transfers_off) == 0) {
        piece = (rd8(battle_frame_count) & 0x1F) * 2;
        wr16(DAS7L, 0x0080);
        wr16(VMADDL, rd16(figure_piece_vram + piece));
        wr16(A1T7L, rd16(figure_piece_from + piece));
        wr8(A1B7, 0x7F);
        wr8(MDMAEN, CHANNEL_7);
        quarter = rd8(battle_frame_count) & 3;
        wr8(battle_nmi_scratch_6, quarter);
        a = BattleGfxSendFigureQuarter(quarter);
        if (rd8(picture_parts_asked) == 0) {
            asked = rd8(tile_quarter_asked);
            if ((asked & 0x80) == 0) {
                if (asked != rd8(battle_nmi_scratch_6)) {
                    (void)BattleGfxSendFigureQuarter(W(HI(a), asked));
                }
                wr8(tile_quarter_asked, 0xFF);
            }
        }
    }

    wr16(DAS7L, 0x0040);
    wr16(A1T7L, PTR(column_scroll_table + 64));
    wr16(VMADDL, 0x4020);
    wr8(A1B7, WORK_RAM);
    wr8(MDMAEN, CHANNEL_7);

    if (rd8(picture_parts_asked) != 0) {
        wr8(A1B7, 0xD8);
        send_picture_part(picture_parts_from, picture_parts_vram);
        send_picture_part(picture_parts_from + 2, picture_parts_vram + 2);
        send_picture_part(picture_parts_from + 4, picture_parts_vram + 4);
        send_picture_part(picture_parts_from + 6, picture_parts_vram + 6);
        wr8(picture_parts_asked, 0);
    }
    return 0;
}
