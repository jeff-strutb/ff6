/* The shop: its windows, its headings and the ways between its pages. */
#include "ff6.h"

/* Steps of the menu loop that the shop goes through. */
enum { STEP_CHOICE = 0x25, STEP_SELL = 0x29 };

enum { SHOW_ARROWS = 0xC0, THIS_BANK = 0xC3 };

/* Writes a text of this bank. The Japanese writer hands its carry on only if a text is empty,
   and none of these is. */
static void write_text(u16 text)
{
#if JP
    (void)MenuFrameTilesOrText(text, false);
#else
    (void)MenuTextHere(text);
#endif
}

/*
 * @routine C3:B760 ShopBackToChoice
 * WHAT IT DOES: Goes back to the choice of buying, selling and leaving.
 * HOW: Ends the list's arrow and the characters' figures by clearing their bits, lays out the
 * hand, wipes the first layer, writes the heading again and sets step $25.
 * WAITS: for a vertical blank, and for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopBackToChoice(void)
{
    u16 zero;

    clear8(menu_hands_shown, SHOW_ARROWS);
    wr8(ending_names_end, 0);
    ShopChoiceHandLayout();
    ShopChoiceHandPlace();
    MenuAskLayer1();
    ShopClearLayer1();
    MenuWaitVblank();
    MenuAskLayer3();
    ShopDrawHeading();
    write_text(VER(0xC326, 0xD27E));        /* "BUY  SELL  EXIT" */
    write_text(VER(0xC36F, 0xD2C2));        /* "Hi! Can I help you?" */
    zero = rd16(zero_word);
    wr16(menu_layer2_across, zero);
    wr16(menu_layer2_down, zero);
    wr8(menu_step, STEP_CHOICE);
}

/*
 * @routine C3:B792 ShopChoiceTaken
 * WHAT IT DOES: Does what was chosen: buying, selling or leaving.
 * HOW: Jump table by the hand's number at $4B.
 * WAITS: as the page that opens does.
 * Entry: nothing. Exit: nothing.
 */
void ShopChoiceTaken(void)
{
    u8 choice = rd8(menu_hand_number);

    ShopChoiceTable((u8)(choice << 1));
}

/*
 * @routine C3:B7A0 ShopChoiceLeave
 * WHAT IT DOES: "Exit" was chosen: leaves the shop.
 * HOW: A jump to the common way out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopChoiceLeave(void)
{
    MenuShopLeave();
}

/*
 * @routine C3:B7C7 ShopOpenSelling
 * WHAT IT DOES: "Sell" was chosen: shows the bag.
 * HOW: Asks for the third layer to be sent, sets the list up with the hand in it, and goes on with the
 * heading.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopOpenSelling(void)
{
    MenuAskLayer3();
    ShopSetUpBagList();
    ShopSellHeading();
}

/*
 * @routine C3:B7CF ShopShowBagAgain
 * WHAT IT DOES: Shows the bag again after a sale or a change of mind.
 * HOW: Draws the list and its arrow where they were, then the heading.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopShowBagAgain(void)
{
    ShopDrawBagList();
    ShopSellHeading();
}

/*
 * @routine C3:B7D2 ShopSellHeading
 * WHAT IT DOES: Writes the heading over the bag and lets the player choose.
 * HOW: The shopkeeper asks what there is to sell; step $29 follows.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopSellHeading(void)
{
    ShopDrawHeading();
    write_text(VER(0xC326, 0xD27E));        /* "BUY  SELL  EXIT" */
    write_text(VER(0xC3A2, 0xD300));        /* "Whatcha got?" */
    wr8(menu_step, STEP_SELL);
}

/*
 * @routine C3:B86D ShopTurnToNumber
 * WHAT IT DOES: Turns the windows to the page that asks for a number, with what the item does.
 * HOW: The second layer goes 256 lines down; the description's letters are wiped and its tiles
 * laid out again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopTurnToNumber(void)
{
    u16 across;

    wr16(menu_layer2_down, 0x0100);
    across = rd16(zero_word);
    wr16(menu_layer2_across, across);
    (void)MenuDescriptionWipe();
    MenuShopDescriptionTiles();
}

/*
 * @routine C3:B8C4 ShopDrawScreen
 * WHAT IT DOES: Draws all of the shop's windows and headings and sends them to video memory.
 * HOW: Clears the second layer's maps, draws the windows from their descriptions, sends the maps,
 * clears the first layer and writes the headings. The Japanese version has one window more.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopDrawScreen(void)
{
    static const u16 windows[] = {
#if JP
        0xCB72, 0xCB76, 0xCB7A, 0xCB7E, 0xCB82, 0xCB86, 0xCB8A, 0xCB96,
        0xCB8E, 0xCB92, 0xCB9A, 0xCBAE, 0xCBA6, 0xCB9E, 0xCBAA, 0xCBA2
#else
        0xBC1B, 0xBC1F, 0xBC23, 0xBC27, 0xBC2B, 0xBC2F, 0xBC33, 0xBC3B,
        0xBC37, 0xBC3F, 0xBC53, 0xBC4B, 0xBC43, 0xBC4F, 0xBC47
#endif
    };
    u32 i;

    (void)MenuClearLayer2();
    MenuClearLayer2Second();
    MenuClearLayer2Third();
    for (i = 0; i < sizeof windows / sizeof windows[0]; i++) {
        (void)MenuWindowHere(windows[i]);
    }
    MenuSendLayer2();
    MenuSendLayer2Third();
    ShopClearLayer1();
    MenuSendLayer1();
    MenuSendLayer1Third();
    ShopDrawHeading();
    write_text(VER(0xC326, 0xD27E));        /* "BUY  SELL  EXIT" */
    write_text(VER(0xC36F, 0xD2C2));        /* "Hi! Can I help you?" */
    (void)MenuDescriptionReady();
    MenuSendLayer3();
    MenuSendLayer3Third();
}

/*
 * @routine C3:B94E ShopClearLayer1
 * WHAT IT DOES: Wipes all four screens of the first layer's map in work RAM.
 * HOW: The four common routines, one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopClearLayer1(void)
{
    (void)MenuClearLayer1();
    MenuClearLayer1Second();
    MenuClearLayer1Third();
    MenuClearLayer1Fourth();
}

/*
 * @routine C3:B95A ShopDrawHeading
 * WHAT IT DOES: Writes the kind of shop and the party's money into a clean third layer.
 * HOW: Clears three screens of the layer's map, then the shop's kind, the letters for the money and
 * the money, seven digits.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopDrawHeading(void)
{
    u16 money_low;
    u8 money_high;

    (void)MenuClearLayer3();
    MenuClearLayer3Second();
    ShopWriteKind(MenuClearLayer3Third());
    ShopHeadingColour();
    write_text(VER(0xC338, 0xD28B));        /* "GP" */
    ShopPlainColour();
    money_low = rd16(party_money);
    wr16(menu_scratch_word_1, money_low);
    money_high = rd8(party_money + 2);
    wr8(menu_scratch_word_2, money_high);
    (void)MenuNumberLong();
    MenuDigitsLastSevenOfEight(0x7A33);
}

/*
 * @routine C3:BAA5 ShopBeginNumberPage
 * WHAT IT DOES: Writes the headings of the page that asks for a number.
 * HOW: Asks for the third layer to be sent, writes both headings, and begins the text at $7E:9E89 with
 * the place where the item's name is to go.
 * WAITS: for the part of a line outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopBeginNumberPage(void)
{
    MenuAskLayer3();
    ShopDrawHeading();
    ShopWriteOwnedHeadings();
    wr16(menu_built_text, VER(0x7A0F, 0x79CF));
}

/*
 * @routine C3:BBE0 ShopSetUpBagList
 * WHAT IT DOES: Sets the bag's list up for selling, with the hand where it was.
 * HOW: Ten rows to a page, one column (two in the Japanese version). The hand's place on the
 * screen is copied to its place in the whole list, with the first row shown added.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopSetUpBagList(void)
{
    enum { LAST_FIRST_ROW = VER(0xF5, 0x76), PAGE_ROWS = 10, COLUMNS = VER(1, 2) };
    u16 on_screen;
    u8 first_row, row;

    wr8(BG1SC, 0x01);
    wr8(menu_list_last_first_row, LAST_FIRST_ROW);
    wr8(menu_list_page_rows, PAGE_ROWS);
    wr8(menu_list_columns, COLUMNS);
    MenuItemListLayout();
    on_screen = rd16(menu_hand_column);
    wr16(menu_hand_list_column, on_screen);
    first_row = rd8(menu_list_first_row);
    row = rd8(menu_hand_list_row);
    row = (u8)(first_row + row);
    wr8(menu_hand_list_row, row);
    MenuItemListPlace();
    ShopDrawBagList();
}

/*
 * @routine C3:BC02 ShopDrawBagList
 * WHAT IT DOES: Draws the bag's list and starts the arrow beside it.
 * HOW: The arrow's bar begins at line $58; the step for a row differs as the lists are of
 * different length.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopDrawBagList(void)
{
    u16 arrow;

    MenuItemRowsAnew();
    arrow = MenuListArrowStart().x;
    wr16(menu_task_bar_step + arrow, VER(0x0070, 0x00EA));
    wr16(menu_task_bar_begin + arrow, 0x0058);
}

/*
 * @routine C3:BFD3 ShopWriteKind
 * WHAT IT DOES: Finds the shop's record and writes what kind of shop it is.
 * HOW: The record is nine bytes at C4:7AC0, found with the screen's multiplier; its offset stays
 * at $67. The low three bits of its first byte choose the text.
 * WAITS: for the part of a line outside the picture.
 * Entry: the shop at $0201; A's high byte goes into the index, and is 0. Exit: nothing.
 */
void ShopWriteKind(u16 a)
{
    enum { OUTSIDE_PICTURE = 0x40, SHOP_BYTES = 9, KIND = 0x07 };
    u16 shop, text;
    u8 number, kind;

    ShopHeadingColour();
    while (!(rd8(HVBJOY) & OUTSIDE_PICTURE)) {
    }
    number = rd8(menu_operand);
    wr8(M7A, number);
    wr8(M7A, 0);
    wr8(M7B, SHOP_BYTES);
    wr8(M7B, SHOP_BYTES);
    shop = rd16(MPYL);
    wr16(menu_member_record, shop);
    kind = rd8(shop_data + shop) & KIND;
    text = rd16(shop_kind_texts + W(HI(a), kind << 1));
    wr16(menu_scratch_address_1, text);
    wr8(menu_scratch_bank_1, THIS_BANK);
#if JP
    (void)MenuTextTall(false);
#else
    (void)MenuText();
#endif
}

/*
 * @routine C3:C018 ShopLineSpacing
 * WHAT IT DOES: Puts the lines of the third layer closer together, twelve dots a line in place of
 * sixteen.
 * HOW: Table channel 5 writes the layer's scroll down the screen from a table in this bank, four
 * more every twelve lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopLineSpacing(void)
{
    enum { ONE_REGISTER_TWICE = 0x02, LAYER_3_DOWN = 0x12, CHANNEL_5 = 0x20 };

    wr8(DMAP5, ONE_REGISTER_TWICE);
    wr8(BBAD5, LAYER_3_DOWN);
    wr16(A1T5L, VER(0xC037, 0xCF92));
    wr8(A1B5, THIS_BANK);
    wr8(DASB5, THIS_BANK);
    set8(menu_table_channels, CHANNEL_5);
}

/*
 * @routine C3:C2E1 ShopWriteOwnedHeadings
 * WHAT IT DOES: Writes the headings for how many are owned and how many are worn.
 * HOW: In the colour of headings; the plain colour is set again after.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopWriteOwnedHeadings(void)
{
    ShopHeadingColour();
    write_text(VER(0xC342, 0xD295));        /* "Owned:" */
    write_text(VER(0xC34B, 0xD29F));        /* "Equipped:" */
    ShopPlainColour();
}

/*
 * @routine C3:C2F2 ShopPlainColour
 * WHAT IT DOES: What is written next has the plain colour.
 * HOW: Sets the byte that goes with each letter.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopPlainColour(void)
{
    wr8(menu_text_attribute, 0x20);
}

/*
 * @routine C3:C2F7 ShopHeadingColour
 * WHAT IT DOES: What is written next has the colour of headings.
 * HOW: Sets the byte that goes with each letter.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopHeadingColour(void)
{
    wr8(menu_text_attribute, 0x2C);
}
