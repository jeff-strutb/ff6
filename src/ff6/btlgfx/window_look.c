/* What the player's choice of window look and colours puts on the battle screen. */
#include "ff6.h"

enum {
    LOOKS = 8,
    TEXT_BLOCK_BYTES = 0x18,  /* 12 colours from $7E28 on */
    FAR_BLOCK_BYTES = 0x10    /* 8 colours from $7E50 on */
};

/* Offset of the chosen look's three bytes in a table of 24-bit pointers. */
static u8 look_pointer(void)
{
    u8 look = rd8(window_look) & (LOOKS - 1);

    wr8(window_look, look);
    look <<= 1;
    look += rd8(window_look);
    return look;
}

/*
 * @routine C1:400D BattleGfxFindWindowTiles
 * WHAT IT DOES: Finds the tiles of the window look the player has chosen.
 * HOW: $2F34 is cut down to the look's number, 0 to 7, which picks a 24-bit pointer at
 * C1:3FDD. A look's tiles are $380 bytes.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index.
 * Exit: X the address, $12 its bank, $10 the size; A 0.
 */
struct r_a16_x16 BattleGfxFindWindowTiles(u16 a)
{
    enum { TILES_BYTES = 0x0380 };
    u16 index = W(HI(a), look_pointer());
    u16 tiles;

    wr8(display_scratch_2, rd8(window_look_tiles + 2 + index));
    tiles = rd16(window_look_tiles + index);
    wr16(display_scratch_1, TILES_BYTES);
    return (struct r_a16_x16){ 0, tiles };
}

/*
 * @routine C1:4031 BattleGfxQueueWindowTiles
 * WHAT IT DOES: Sends the chosen window look's tiles to $0A00 in video memory while the
 * display runs.
 * HOW: Through the queued transfer.
 * WAITS: for the vertical blanks the transfer takes.
 * Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
 */
void BattleGfxQueueWindowTiles(u16 a)
{
    struct r_a16_x16 tiles = BattleGfxFindWindowTiles(a);

    (void)BattleGfxSendInPieces(W(HI(tiles.a), rd8(display_scratch_2)), tiles.x, 0x0A00);
}

/*
 * @routine C1:403C BattleGfxLoadWindows
 * WHAT IT DOES: Loads what the battle's windows and texts are drawn with: the chosen
 * look's tiles, the small signs, the letters, and their colours.
 * HOW: Tiles go straight to video memory, so the screen has to be off: the look at $4200, D2:F000
 * at $4400, the letters C4:7FC0 at $5800. The look's seven colours are the player's own
 * from the save, $1D57 on, made 8 of 32 steps lighter; the letters get his text colour
 * $1D55. Then 21 letters picked at C1:3FC8 go to $4080 on, 16 bytes each into places of
 * 32, so that the layers with 16 colours can show them.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: nothing.
 */
void BattleGfxLoadWindows(u16 a)
{
    enum {
        LOOK_COLOURS_BYTES = 0x0E,
        LIGHTER_BY = 8,
        LETTER_BYTES = 0x10,
        PICKED_LETTERS = 0x15
    };
    struct r_a16_x16 tiles = BattleGfxFindWindowTiles(a);
    u16 to, colour;
    u8 index;

    wr16(battle_nmi_scratch_6, rd16(display_scratch_1));
    BattleGfxSendToVideo(rd8(display_scratch_2), tiles.x, 0x4200);
    wr16(battle_nmi_scratch_6, 0x0800);
    BattleGfxSendToVideo(0xD2, 0xF000, 0x4400);
    wr16(battle_nmi_scratch_6, 0x1000);
    BattleGfxSendToVideo(0xC4, 0x7FC0, 0x5800);

    index = look_pointer();
    wr8(battle_nmi_scratch_7, rd8(window_look_colour_places + 2 + index));
    wr16(battle_nmi_scratch_6, rd16(window_look_colour_places + index));
    wr16(battle_nmi_scratch_1, LIGHTER_BY);
    BattleGfxSpreadAmount();
    for (u16 i = 0; i != LOOK_COLOURS_BYTES; i += 2) {
        colour = rd16(rd24(battle_nmi_scratch_6) + i);
        wr16(window_look_colours + i, BattleGfxLightenColour(colour));
    }
    for (u16 i = 0; i != 0x10; i += 2) {
        wr16(battle_colours + i, rd16(letter_colours_start + i));
        wr16(battle_colours + 16 + i, rd16(letter_colours_start + 16 + i));
    }
    wr16(battle_colours + 6, rd16(text_colour_chosen));

    to = 0x4080;
    for (u16 i = 0; i != PICKED_LETTERS; i++) {
        u16 letter = (u16)((rd8(window_letters + i) << 4) + 0x7FC0);

        wr16(battle_nmi_scratch_6, LETTER_BYTES);
        BattleGfxSendToVideo(0xC4, letter, to);
        to += 0x0010;
    }
    BattleGfxLoadTextColours();
}

/*
 * @routine C1:40FB BattleGfxLoadTextColours
 * WHAT IT DOES: Loads the usual colours of the block at $7E28: 12 of them.
 * HOW: From ED:62E8.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadTextColours(void)
{
    for (u16 i = 0; i != TEXT_BLOCK_BYTES; i++) {
        wr8(text_block_colours + i, rd8(text_block_colours_start + i));
    }
}

/*
 * @routine C1:410B BattleGfxLoadGreys
 * WHAT IT DOES: Loads eight greys, light to dark, into the colours at $7E50. Nothing
 * calls it.
 * HOW: From C1:414B, the colours the fades turn over and use.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadGreys(void)
{
    for (u16 i = 0; i != FAR_BLOCK_BYTES; i++) {
        wr8(grey_block_colours + i, rd8(fade_greys + i));
    }
}

/*
 * @routine C1:411B BattleGfxBlackGreys
 * WHAT IT DOES: Makes the eight colours at $7E50 black.
 * HOW: Sixteen bytes of 0.
 * WAITS: no.
 * Entry: nothing. Exit: A 0, carry set.
 */
struct r_a16_c BattleGfxBlackGreys(void)
{
    for (u16 i = 0; i != FAR_BLOCK_BYTES; i++) {
        wr8(grey_block_colours + i, 0);
    }
    return (struct r_a16_c){ 0, true };
}

/*
 * @routine C1:4127 BattleGfxLoadTurnedColours
 * WHAT IT DOES: Puts the 12 colours at C1:4163, turned over, into the block at $7E28.
 * Nothing calls it.
 * HOW: Every bit of every colour turned over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxLoadTurnedColours(void)
{
    for (u16 i = 0; i != TEXT_BLOCK_BYTES; i += 2) {
        wr16(text_block_colours + i, rd16(fade_text_colours + i) ^ 0xFFFF);
    }
}

/*
 * @routine C1:4140 BattleGfxBlackTextColours
 * WHAT IT DOES: Makes the colours at $7E28 black. Nothing calls it.
 * HOW: Bytes of 0 up to the 24th. The index is not set to 0 first, so it only works if
 * the caller did that; from past the end it would run through the whole bank.
 * WAITS: no.
 * Entry: X where to begin. Exit: nothing.
 */
void BattleGfxBlackTextColours(u16 x)
{
    do {
        wr8(text_block_colours + x, 0);
        x++;
    } while (x != TEXT_BLOCK_BYTES);
}
