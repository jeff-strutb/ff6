/* The page the battle's dialogue is drawn on: making way for it, clearing it, laying it out. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    ROW_BYTES = 0x40,       /* one row of 32 tiles */
    PAGE_MAP = 0x7C00       /* its place in video memory, in words */
};

/*
 * @routine C1:42E1 BattleGfxClearDialogue
 * WHAT IT DOES: Empties the page the battle's speech is drawn on, tiles and map, and
 * sets its colours.
 * HOW: Clears the drawing block at $E33F and sends it four times, to $5800, $5A00, $5C00
 * and $5E00 in video memory, then lays out the map.
 * WAITS: for the vertical blanks the transfers take.
 * Entry: nothing. Exit: what setting the colours hands back.
 */
u16 BattleGfxClearDialogue(void)
{
    enum { LINE_TILES = 0x5800, LINE_WORDS = 0x0200, LINES = 4 };
    u16 a = BattleGfxMessageClearPicture();

    for (u16 line = 0; line != LINES; line++) {
        wr16(text_page_vram, LINE_TILES + line * LINE_WORDS);
        a = BattleGfxMessageSendPicture(a);
    }
    a = BattleGfxLayOutDialogueMap();
    return BattleGfxMessageColours(a);
}

/*
 * @routine C1:430F BattleGfxOpenDialogue
 * WHAT IT DOES: Makes way for speech in the battle: closes the command menus and gets the
 * page ready, if that has not been done yet.
 * HOW: The menu queue at $4001 is emptied every frame until the open menu is gone, $7BCA.
 * $64D5 remembers that the page is open. Otherwise the map's rows are emptied, command
 * $3B is given to the display's queue at $7BC2, and once that has run the page is
 * cleared.
 * WAITS: for the menu to close, then for the display's queue and the window transfers.
 * Entry: A, only handed on. Exit: what clearing the page hands back, or the flag $64D5 if
 * the page was open.
 */
u16 BattleGfxOpenDialogue(u16 a)
{
    enum { QUEUE_EMPTY = 0xFFFF, COMMAND = 0x3B };
    u8 busy;

    for (;;) {
        wr16(menu_queue_place, QUEUE_EMPTY);
        wr16(menu_queue_place + 2, QUEUE_EMPTY);
        busy = rd8(menu_open);
        a = W(HI(a), busy);
        if (busy == 0) {
            break;
        }
        a = BattleGfxFrameStep(a);
    }
    busy = rd8(dialogue_open);
    if (busy != 0) {
        return W(HI(a), busy);
    }
    a = BattleGfxEmptyDialogueMap();
    inc8(dialogue_open);
    wr8(menu_steps + 1, COMMAND);
    wr8(menu_steps, 1);
    for (;;) {
        busy = rd8(menu_jobs);
        busy |= rd8(menu_steps);
        if (busy == 0) {
            break;
        }
        a = BattleGfxFrameStep(W(HI(a), busy));
    }
    return BattleGfxClearDialogue();
}

/*
 * @routine C1:4348 BattleGfxEmptyDialogueMap
 * WHAT IT DOES: Fills the ten rows of the map the page of speech lies on with the empty
 * tile.
 * HOW: Two rows of the empty tile, sent five times from $7C00 in video memory on.
 * WAITS: for the vertical blanks the transfers take.
 * Entry: nothing. Exit: what the last transfer hands back.
 */
u16 BattleGfxEmptyDialogueMap(void)
{
    enum { PAIRS_OF_ROWS = 5 };
    u16 a = BattleGfxClearMessageMap();

    for (u16 pair = 0; pair != PAIRS_OF_ROWS; pair++) {
        a = BattleGfxSendDialogueRows(a, PAGE_MAP + pair * ROW_BYTES);
    }
    return a;
}

/*
 * @routine C1:436A BattleGfxLayOutDialogueMap
 * WHAT IT DOES: Lays the map for the page of speech: four lines, each two rows high, whose
 * tiles are then drawn on.
 * HOW: The lines' tiles start at $100, $140, $180 and $1C0, in palette 4 and with the
 * priority bit set.
 * WAITS: for the vertical blanks the transfers take.
 * Entry: nothing. Exit: what the last transfer hands back.
 */
u16 BattleGfxLayOutDialogueMap(void)
{
    enum { FIRST_TILE = 0x3100, LINES = 4 };
    u16 a = BattleGfxClearMessageMap();

    for (u16 line = 0; line != LINES; line++) {
        a = BattleGfxLayOutDialogueLine(FIRST_TILE + line * ROW_BYTES, PAGE_MAP + line * ROW_BYTES);
    }
    return a;
}

/*
 * @routine C1:4392 BattleGfxLayOutDialogueLine
 * WHAT IT DOES: Lays the map for one line of speech and sends it: 26 columns, two tiles
 * high.
 * HOW: The tiles are numbered down each column first, beginning in the fourth column.
 * WAITS: for the vertical blank the transfer takes.
 * Entry: X the first tile's map entry, Y the line's place in video memory.
 * Exit: what the transfer hands back.
 */
u16 BattleGfxLayOutDialogueLine(u16 x, u16 y)
{
    enum { COLUMNS_BYTES = 26 * 2 };
    u16 tile = x;

    for (u16 column = rd16(zero_word); column != COLUMNS_BYTES; column += 2) {
        wr16(message_map + 6 + column, tile++);
        wr16(message_map + 70 + column, tile++);
    }
    return BattleGfxSendDialogueRows(0, y);
}

/*
 * @routine C1:43A9 BattleGfxSendDialogueRows
 * WHAT IT DOES: Sends the two rows of map entries at $E73F to video memory.
 * HOW: 128 bytes through the queued transfer.
 * WAITS: for the vertical blank the transfer takes.
 * Entry: Y the place in video memory; the high byte of A is only handed on.
 * Exit: what the transfer hands back.
 */
u16 BattleGfxSendDialogueRows(u16 a, u16 y)
{
    wr16(display_scratch_1, 2 * ROW_BYTES);
    return BattleGfxSendInPieces(W(HI(a), WORK_RAM), PTR(message_map), y);
}
