/* Sending work RAM to video memory, at once or through the frame interrupt. */
#include "ff6.h"

enum {
    CHANNEL_7 = 0x80,        /* MDMAEN bit of the channel all of these use */
    TO_VRAM_WORDS = 0x01,    /* DMAP: two registers, low byte then high */
    ONE_WORD_AGAIN = 0x09,   /* the same, from a source that stays where it is */
    VRAM_PORT = 0x18,        /* BBAD: VMDATAL */
    PIECE = 0x0400           /* bytes sent in one frame */
};

/* Writes one tile word over and over. A count of 0 means 65536. */
static void write_words(u16 tile, u16 words)
{
    do {
        wr16(VMDATAL, tile);
    } while (--words != 0);
}

/*
 * @routine C1:17A5 BattleGfxFillMapTile1EE
 * WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $1EE.
 * HOW: Word by word, with the screen off.
 * WAITS: no.
 * Entry: X is the place in video memory, Y how many words. Exit: nothing.
 */
void BattleGfxFillMapTile1EE(u16 to, u16 words)
{
    wr16(VMADDL, to);
    write_words(0x01EE, words);
}

/*
 * @routine C1:1916 BattleGfxFillMapTile0EE
 * WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $0EE.
 * HOW: Leaves the tile at $0010 and goes on in C1:192F.
 * WAITS: no.
 * Entry: X is the place in video memory, Y how many words. Exit: nothing.
 */
void BattleGfxFillMapTile0EE(u16 to, u16 words)
{
    wr16(display_scratch_1, 0x00EE);
    BattleGfxFillMap(to, words);
}

/*
 * @routine C1:191F BattleGfxFillMapTile2EE
 * WHAT IT DOES: Fills part of a tilemap in video memory with empty tile $2EE.
 * HOW: Leaves the tile at $0010 and goes on in C1:192F.
 * WAITS: no.
 * Entry: X is the place in video memory, Y how many words. Exit: nothing.
 */
void BattleGfxFillMapTile2EE(u16 to, u16 words)
{
    wr16(display_scratch_1, 0x02EE);
    BattleGfxFillMap(to, words);
}

/*
 * @routine C1:1928 BattleGfxFillMapTile1EEByScratch
 * WHAT IT DOES: The same as C1:17A5, by way of C1:192F. Nothing is known to call it.
 * HOW: Leaves the tile at $0010 and runs on into C1:192F.
 * WAITS: no.
 * Entry: X is the place in video memory, Y how many words. Exit: nothing.
 */
void BattleGfxFillMapTile1EEByScratch(u16 to, u16 words)
{
    wr16(display_scratch_1, 0x01EE);
    BattleGfxFillMap(to, words);
}

/*
 * @routine C1:192F BattleGfxFillMap
 * WHAT IT DOES: Fills part of a tilemap in video memory with the tile word at $0010.
 * HOW: Word by word, with the screen off.
 * WAITS: no.
 * Entry: X is the place in video memory, Y how many words. Exit: nothing.
 */
void BattleGfxFillMap(u16 to, u16 words)
{
    u16 tile;

    wr16(VMADDL, to);
    tile = rd16(display_scratch_1);
    write_words(tile, words);
}

/*
 * @routine C1:1946 BattleGfxClearVideoMemory
 * WHAT IT DOES: Clears part of video memory.
 * HOW: DMA from a zero word in ROM, just behind the routine, that is sent over and over.
 * WAITS: no.
 * Entry: X is how many bytes, Y the place in video memory. Exit: nothing.
 */
void BattleGfxClearVideoMemory(u16 bytes, u16 to)
{
    enum { ZERO_WORD = VER(0xC1196D, 0xC11945) };

    wr16(VMADDL, to);
    wr16(DAS7L, bytes);
    wr16(A1T7L, PTR(ZERO_WORD));
    wr8(DMAP7, ONE_WORD_AGAIN);
    wr8(BBAD7, VRAM_PORT);
    wr8(A1B7, BANK(ZERO_WORD));
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:196F BattleGfxSendWaitingPiece
 * WHAT IT DOES: The interrupt's half of a long transfer: sends the piece that waits.
 * HOW: $8000 says that there is one; clearing it lets C1:198D go on with the next.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSendWaitingPiece(void)
{
    u16 from, to;

    if (rd8(video_piece_waiting) == 0) {
        return;
    }
    wr16(battle_nmi_scratch_6, rd16(video_piece_bytes));
    from = rd16(video_piece_from);
    to = rd16(video_piece_vram);
    BattleGfxSendToVideo(rd8(video_piece_bank), from, to);
    wr8(video_piece_waiting, 0);
}

/*
 * @routine C1:1989 BattleGfxSendInPiecesFar
 * WHAT IT DOES: Sends a block to video memory over several frames, for callers in other
 * banks.
 * HOW: Calls C1:198D.
 * WAITS: for frames, as C1:198D does.
 * Entry: as C1:198D. Exit: nothing.
 */
void BattleGfxSendInPiecesFar(u16 bank, u16 from, u16 to)
{
    (void)BattleGfxSendInPieces(bank, from, to);
}

/*
 * @routine C1:198D BattleGfxSendInPieces
 * WHAT IT DOES: Sends a block to video memory while the battle stays on the screen, 1024
 * bytes in each vertical blank.
 * HOW: Waits for its turn, then sets out one piece after another at $8001 (source), $8004
 * (place in video memory) and $8006 (length) and lets the interrupt send it. $8008 is what
 * is left, $800A is raised with the last piece. A length of 0 is not caught: it would send
 * a whole bank.
 * WAITS: runs a frame step for each piece, and before that while another block is on its
 * way.
 * Entry: the source's bank in the low byte of A, its address in X, the place in video
 * memory in Y, the length in bytes at $0010. Exit: 1.
 */
u16 BattleGfxSendInPieces(u16 a, u16 from, u16 to)
{
    u16 bytes = rd16(display_scratch_1);
    u8 bank = LO(a), busy, last;
    u16 left;

    while ((busy = rd8(video_piece_waiting)) != 0) {
        a = BattleGfxFrameStep(W(HI(a), busy));
    }
    wr16(video_bytes_left, bytes);
    wr8(video_piece_bank, bank);
    wr16(video_piece_vram, to);
    wr16(video_piece_from, from);
    wr8(video_last_piece, 0);
    do {
        left = rd16(video_bytes_left);
        if (left > PIECE) {
            wr16(video_piece_bytes, PIECE);
        } else {
            wr16(video_piece_bytes, left);
            inc16(video_last_piece);
        }
        inc8(video_piece_waiting);
        a = 0;
        do {
            a = BattleGfxFrameStep(a);
            busy = rd8(video_piece_waiting);
            a = W(HI(a), busy);
        } while (busy != 0);
        wr16(video_piece_from, (u16)(rd16(video_piece_from) + PIECE));
        wr16(video_piece_vram, (u16)(rd16(video_piece_vram) + PIECE / 2));
        wr16(video_bytes_left, (u16)(rd16(video_bytes_left) - PIECE));
        last = rd8(video_last_piece);
    } while (last == 0);
    return last;
}

/*
 * @routine C1:1A2B BattleGfxSendToVideo
 * WHAT IT DOES: Sends a block to video memory at once.
 * HOW: DMA on channel 7. Only for the vertical blank, or with the screen off.
 * WAITS: no.
 * Entry: the source's bank in A, its address in X, the place in video memory in Y, the
 * length in bytes at $0036. Exit: nothing.
 */
void BattleGfxSendToVideo(u8 bank, u16 from, u16 to)
{
    wr16(VMADDL, to);
    wr16(A1T7L, from);
    wr8(A1B7, bank);
    wr8(DMAP7, TO_VRAM_WORDS);
    wr8(BBAD7, VRAM_PORT);
    wr16(DAS7L, rd16(battle_nmi_scratch_6));
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C1:1A51 BattleGfxSendHalfRows
 * WHAT IT DOES: Sends a picture 16 tiles wide and 16 high to a quarter of a tilemap.
 * HOW: Sixteen rows of 32 bytes by DMA, one below the other. The source runs on by itself,
 * and only the low byte of the length is set again: the DMA before left the high one 0.
 * $0038 counts the rows.
 * WAITS: no.
 * Entry: the source's bank in A, its address in X, the place in video memory at $0036.
 * Exit: 0.
 */
u16 BattleGfxSendHalfRows(u8 bank, u16 from)
{
    enum { ROWS = 0x10, ROW_BYTES = 0x20, MAP_WIDTH = 0x20 };
    u16 to;

    wr16(A1T7L, from);
    wr8(A1B7, bank);
    wr8(DMAP7, TO_VRAM_WORDS);
    wr8(BBAD7, VRAM_PORT);
    wr16(battle_nmi_scratch_7, ROWS);
    to = rd16(battle_nmi_scratch_6);
    do {
        wr16(VMADDL, to);
        wr8(DAS7L, ROW_BYTES);
        wr8(MDMAEN, CHANNEL_7);
        to += MAP_WIDTH;
    } while (dec16(battle_nmi_scratch_7) != 0);
    return 0;
}
