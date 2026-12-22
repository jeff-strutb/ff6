/* The line at the top of the battle screen that names an attack or shows a message. */
#include "ff6.h"

/*
 * @routine C1:997D BattleGfxMessageMapNumbered
 * WHAT IT DOES: Lays out the message line's map so that a text drawn into the tiles from
 * number 0 on is shown there, then sends the map.
 * HOW: The map is emptied first. Then two rows are filled column by column: the upper
 * half of a letter has the even tile, the lower half the odd one after it. $3000 is in
 * front with palette 4. The Japanese line is two columns shorter.
 * WAITS: yes, frame by frame until the map is in video memory.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxMessageMapNumbered(void)
{
    enum { ROW_BYTES = VER(0x38, 0x34) };
    u16 tile = 0x3000;

    (void)BattleGfxClearMessageMap();
    for (u16 i = 0; i != ROW_BYTES; i += 2) {
        wr16(message_map + VER(4, 6) + i, tile++);
        wr16(message_map + VER(68, 70) + i, tile++);
    }
    return BattleGfxMessageMapSend(0);
}

/*
 * @routine C1:9999 BattleGfxMessageMapSend
 * WHAT IT DOES: Sends the message line's map to video memory and sets its colours.
 * HOW: $80 bytes, two rows of 32 tiles, to word address $5440; then goes on into the
 * routine for the colours.
 * WAITS: yes, frame by frame until the map is in video memory.
 * Entry: only the high byte of `kept` counts, it goes on to the sending. Exit: as the
 * colours leave it.
 */
u16 BattleGfxMessageMapSend(u16 kept)
{
    wr16(display_scratch_1, 0x0080);
    return BattleGfxMessageColours(BattleGfxSendInPieces(W(HI(kept), BANK(message_map)), PTR(message_map), 0x5440));
}

/*
 * @routine C1:99A9 BattleGfxMessageColours
 * WHAT IT DOES: Sets the colours of the message line's palette.
 * HOW: Black, red, and the text colour the player chose ($1D55) into colours 1 to 3 of
 * background palette 4; then greys them when the battle is shown in grey.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts, it is handed on. Exit: as the greying leaves it.
 */
u16 BattleGfxMessageColours(u16 kept)
{
    enum { RED = 0x001F };

#if JP
    wr16(last_sprite_palette_clean + VER(18, 66), 0);
#else
    wr16(battle_colours + VER(34, 82), 0);
#endif
    wr16(battle_colours + 36, RED);
    wr16(battle_colours + 38, rd16(text_colour_chosen));
    return BattleGfxGreyLayer3Colours(kept);
}
