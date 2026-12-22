/* Taking a command menu up and putting things straight around it; what is drawn once a battle. */
#include "ff6.h"

enum {
    WORK_RAM = 0x7E,
    ITEM_NONE = 0xFF,
    ITEM_BYTES = 5,
    INVENTORY_BYTES = 0x500
};

/*
 * @routine C1:43B6 BattleGfxRestoreSmallFont
 * WHAT IT DOES: Clears the dialogue off the screen and brings the menu's small letters back.
 * HOW: Clears the text's five map rows and queues $1000 bytes of font from C4:7FC0 for
 * video memory at $5800, which the dialogue's drawn letters had taken.
 * WAITS: while another transfer has the queue.
 * Entry: nothing. Exit: A as the transfer left it.
 */
u16 BattleGfxRestoreSmallFont(void)
{
    enum { FONT_BANK = 0xC4, FONT = 0x7FC0, FONT_BYTES = 0x1000, FONT_VRAM = 0x5800 };
    u16 a = BattleGfxEmptyDialogueMap();

    wr16(display_scratch_1, FONT_BYTES);
    return BattleGfxSendInPieces(W(HI(a), FONT_BANK), FONT, FONT_VRAM);
}

/*
 * @routine C1:43C9 BattleGfxCloseDialogue
 * WHAT IT DOES: Closes the dialogue window of a battle, if one is open.
 * HOW: Restores the small letters, puts menu states 2 and $3C, which closes the window, in
 * line, and clears the flag at $64D5.
 * WAITS: as the transfer of the letters does.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCloseDialogue(void)
{
    if (rd8(dialogue_open) == 0) {
        return;
    }
    (void)BattleGfxRestoreSmallFont();
    wr8(menu_steps + 1, 0x3C);
    wr8(menu_steps, 0x02);
    wr8(dialogue_open, 0);
}

/*
 * @routine C1:4442 BattleGfxTakeItemChanges
 * WHAT IT DOES: Puts the items that wait in the ring at $602D into the battle inventory.
 * HOW: Entry by entry until an empty one. An item the inventory has adds to its count, 99
 * at the most; a new one takes the first free place, all five bytes. With no free place
 * the rest goes on waiting. The original calls itself by a jump for the next entry.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: $FF, or what the search
 * for a free place left.
 */
u16 BattleGfxTakeItemChanges(u16 a)
{
    enum { MOST = 99 };

    for (;;) {
        u8 number = rd8(item_queue_taken) & 0x0F;
        u16 entry;
        u16 place = 0;
        u8 item;

        wr8(display_scratch_1, number);
        entry = W(HI(a), number * ITEM_BYTES);
        wr16(display_scratch_2, entry);
        item = rd8(item_change_queue + entry);
        a = W(HI(a), item);
        if (item == ITEM_NONE) {
            return a;
        }
        while (place != INVENTORY_BYTES && rd8(battle_inventory + place) != item) {
            place += ITEM_BYTES;
        }
        if (place != INVENTORY_BYTES) {
            u8 count = rd8(item_change_queue + 3 + entry);

            count += rd8(battle_inventory + 3 + place);
            wr8(battle_inventory + 3 + place, count > MOST ? MOST : count);
        } else {
            struct r_a16_x16_c free = BattleGfxFindEmptyItemPlace();

            a = free.a;
            if (free.c) {
                return a;
            }
            place = free.x;
            wr8(display_scratch_1, ITEM_BYTES);
            do {
                wr8(battle_inventory + place, rd8(item_change_queue + entry));
                entry++;
                place++;
            } while (dec8(display_scratch_1) != 0);
        }
        wr8(item_change_queue + rd16(display_scratch_2), ITEM_NONE);
        a = W(HI(a), ITEM_NONE);
        inc8(item_queue_taken);
    }
}

/*
 * @routine C1:449F BattleGfxOpenCommandMenu
 * WHAT IT DOES: Opens the command menu of the member at $62CA.
 * HOW: Holds the party window still, takes waiting items into the inventory, draws the
 * party's side of the window and asks for its transfer; menu states 1 and 4 go in line,
 * which wait and then open the command window.
 * WAITS: for a window still on its way to video memory.
 * Entry: the high byte of A is passed on. Exit: 1.
 */
u16 BattleGfxOpenCommandMenu(u16 a)
{
    wr8(party_window_held, 1);
    (void)BattleGfxTakeItemChanges(W(HI(a), 1));
    a = BattleGfxLayoutPartyMap();
    wr8(menu_steps + 1, 0x04);
    wr8(menu_steps, 0x01);
    inc8(window_send_asked);
    inc8(menu_open);
    return W(HI(a), 1);
}

/*
 * @routine C1:4903 BattleGfxDrawSlotReel
 * WHAT IT DOES: Writes the pictures of one of the three Slot reels into the menu's map.
 * HOW: 16 places from the top down. The reel's list at C2:A800 names a picture for each,
 * the table at C1:4958 that picture's first tile; a picture is 4 tiles wide and 2 high,
 * its second row 16 tiles on.
 * WAITS: no; the display must be off.
 * Entry: X the reel's offset in the list, Y the video memory address of the reel's corner.
 * Exit: nothing.
 */
void BattleGfxDrawSlotReel(u16 x, u16 y)
{
    enum { REEL_PLACES = 16, PICTURE_ROWS = 2, MAP_ROW = 0x20, TILE_ROW = 0x10 };

    wr16(display_scratch_1, y);
    wr16(display_scratch_5, REEL_PLACES);
    do {
        u16 picture = (u16)(rd16(slot_reels + x) << 1);

        wr16(display_scratch_4, rd16(slot_picture_tiles + picture));
        wr16(display_scratch_3, PICTURE_ROWS);
        do {
            u16 tile;

            wr16(VMADDL, rd16(display_scratch_1));
            tile = rd16(display_scratch_4);
            wr16(VMDATAL, tile);
            wr16(VMDATAL, (u16)(tile + 1));
            wr16(VMDATAL, (u16)(tile + 2));
            wr16(VMDATAL, (u16)(tile + 3));
            wr16(display_scratch_1, (u16)(rd16(display_scratch_1) + MAP_ROW));
            wr16(display_scratch_4, (u16)(rd16(display_scratch_4) + TILE_ROW));
        } while (dec16(display_scratch_3) != 0);
        x += 2;
    } while (dec16(display_scratch_5) != 0);
}

/*
 * @routine C1:4968 BattleGfxDrawSlotAndLabels
 * WHAT IT DOES: Draws, at the start of a battle, what never changes: the three Slot reels,
 * the labels beside the magic list and the headings of the two hands.
 * HOW: The reels go straight to video memory. The labels, rows of seven tiles with their
 * attributes at C1:4A34, three in the US version and two in the Japanese, are put into a
 * cleared window, sent to $6AA0 and kept at $5D15 for later. Text 6 is drawn and sent to
 * $7E00.
 * WAITS: no; the display must be off.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxDrawSlotAndLabels(void)
{
    enum {
        REEL_BYTES = 0x20,
        CLEAR_TILE = 0x00EE,
        LABEL_TILES = 7,
        TEXT_HANDS = 6,
        LIST_LINE = 0x5E4D
    };
    u16 a;

    BattleGfxDrawSlotReel(0 * REEL_BYTES, 0x6C09);
    BattleGfxDrawSlotReel(1 * REEL_BYTES, 0x6C0E);
    BattleGfxDrawSlotReel(2 * REEL_BYTES, 0x6C13);
    BattleGfxFillPartyMap(CLEAR_TILE);
    for (u16 i = 0; i != LABEL_TILES; i++) {
        u16 cell = (u16)(i * 2);

        wr8(party_window_map + 46 + cell, rd8(label_tiles + i));
        wr8(party_window_map + 47 + cell, rd8(label_attributes + i));
        wr8(party_window_map + 174 + cell, rd8(label_tiles + 7 + i));
        wr8(party_window_map + 175 + cell, rd8(label_attributes + 7 + i));
#if !JP
        wr8(party_window_map + 302 + cell, rd8(label_tiles + 14 + i));
        wr8(party_window_map + 303 + cell, rd8(label_attributes + 14 + i));
#endif
    }
    wr16(battle_nmi_scratch_6, VER(0x0180, 0x0100));
    BattleGfxSendToVideo(WORK_RAM, PTR(party_window_map), 0x6AA0);

    for (u16 i = 0; i != LABEL_TILES * 2; i++) {
        wr8(name_line_tiles + i, rd8(party_window_map + 46 + i));
#if JP
        wr8(name_line_tiles + VER(10, 14) + i, rd8(party_window_map + i));
#else
        wr8(number_line_tiles + i, rd8(party_window_map + 174 + i));
#endif
    }
    a = BattleGfxClearListRow();
    a = BattleGfxLoadText(W(HI(a), TEXT_HANDS));
    (void)BattleGfxDrawWindowText(a);
    wr16(battle_nmi_scratch_6, 0x0080);
    BattleGfxSendToVideo(WORK_RAM, LIST_LINE, 0x7E00);
}
