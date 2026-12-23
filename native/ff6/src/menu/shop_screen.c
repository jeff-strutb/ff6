/* The shop: its windows, its headings and the ways between its pages. */
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_shops.h"
#include "system/state.h"

Shop shop;
STATE_LINK(shop.record);

/* The windows of the first page and the bag, of the goods at the right, and of the number asked for below. */
static const MenuBox windows_japanese[] = {
    { 1, 1, 7, 2 }, { 10, 1, 19, 2 }, { 1, 5, 12, 2 }, { 15, 5, 14, 2 }, { 1, 9, 28, 16 },
    { 33, 1, 7, 2 }, { 42, 1, 19, 2 }, { 33, 19, 28, 6 }, { 33, 5, 17, 12 }, { 52, 5, 9, 12 },
    { 1, 33, 7, 2 }, { 20, 37, 9, 7 }, { 1, 46, 28, 3 }, { 10, 33, 19, 2 }, { 1, 51, 28, 6 }, { 1, 37, 17, 7 }
};
static const MenuBox windows_english[] = {
    { 1, 1, 7, 2 }, { 10, 1, 19, 2 }, { 1, 5, 16, 2 }, { 19, 5, 10, 2 }, { 1, 9, 28, 16 },
    { 33, 1, 7, 2 }, { 42, 1, 19, 2 }, { 33, 19, 28, 6 }, { 33, 5, 28, 12 },
    { 1, 33, 7, 2 }, { 20, 37, 9, 7 }, { 1, 46, 28, 3 }, { 10, 33, 19, 2 }, { 1, 51, 28, 6 }, { 1, 37, 17, 7 }
};

/* Where layer 2 has these pages. */
enum { GOODS_PAGE_ACROSS = 256, NUMBER_PAGE_DOWN = 256 };

/* Turns layer 2, where the windows are, to a page. */
static void turn_windows(s16 across, s16 down)
{
    picture.layer[LAYER_2].scroll_x = across;
    picture.layer[LAYER_2].scroll_y = down;
}

/* Wipes all four screens of layer 1's map. */
static void clear_layer_1(void)
{
    MenuClearMap(LAYER_1, SCREEN_FIRST);
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    MenuClearMap(LAYER_1, SCREEN_BELOW);
    MenuClearMap(LAYER_1, SCREEN_BELOW_RIGHT);
}

/*
 * @routine C3:B760 ShopBackToChoice
 * WHAT IT DOES: Goes back to the choice of buying, selling and leaving.
 * HOW: The list, its mark and the characters' figures go first, the words a frame later.
 */
Flow ShopBackToChoice(void)
{
    enum { CLEAR, WRITE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CLEAR) {
        menu_hands_shown &= (u8)~ARROWS;
        figures_shown = 0;
        ShopChoiceHandLayout();
        ShopChoiceHandPlace();
        clear_layer_1();
        step->at = WRITE;
        return flow_wait();
    }
    ShopDrawHeading();
    ShopText(SHOPS_TEXT_CHOICE);
    ShopText(SHOPS_TEXT_HELLO);
    ShopShowFirstPage();
    menu_step = STEP_SHOP_CHOICE;
    return flow_done();
}

/*
 * @routine C3:B7D2 ShopSellHeading
 * WHAT IT DOES: Writes the heading over the bag and lets the player choose.
 */
static void ShopSellHeading(void)
{
    ShopDrawHeading();
    ShopText(SHOPS_TEXT_CHOICE);
    ShopText(SHOPS_TEXT_WHAT_TO_SELL);
    menu_step = STEP_SHOP_SELL_CHOOSE;
}

/*
 * @routine C3:BC02 ShopDrawBagList
 * WHAT IT DOES: Draws the bag's list and starts the mark beside it.
 * HOW: The mark's step for a row differs as the lists of the two versions are of different length.
 */
static void ShopDrawBagList(void)
{
    MenuTask *mark;

    MenuItemRowsAnew();
    mark = MenuListArrowStart();
    mark->own.bar.step = VER(0x0070, 0x00EA);
    mark->own.bar.begin = 0x58;
}

/*
 * @routine C3:BBE0 ShopSetUpBagList
 * WHAT IT DOES: Sets the bag's list up for selling, with the hand where it was.
 */
static void ShopSetUpBagList(void)
{
    menu_list.last_first_row = BAG_PLACES / ITEM_COLUMNS - ITEM_ROWS;
    menu_list.page_rows = ITEM_ROWS;
    menu_list.columns = ITEM_COLUMNS;
    MenuItemListLayout();
    menu_hand.list_column = menu_hand.column;
    menu_hand.list_row = (u8)(menu_list.first_row + menu_hand.row);
    MenuItemListPlace();
    ShopDrawBagList();
}

/*
 * @routine C3:B792 ShopChoiceTaken
 * @routine C3:B7A0 ShopChoiceLeave
 * @routine C3:B7C7 ShopOpenSelling
 * WHAT IT DOES: Does what was chosen: buying, selling or leaving.
 */
void ShopChoiceTaken(void)
{
    enum { BUY, SELL, LEAVE };

    switch (menu_hand.number) {
    case BUY:
        ShopOpenBuying();
        break;
    case SELL:
        ShopSetUpBagList();
        ShopSellHeading();
        break;
    case LEAVE:
        MenuShopLeave();
        break;
    }
}

/*
 * @routine C3:B7CF ShopShowBagAgain
 * WHAT IT DOES: Shows the bag again after a sale or a change of mind, its list where it was.
 */
void ShopShowBagAgain(void)
{
    ShopDrawBagList();
    ShopSellHeading();
}

/* The page of the first choice, which the bag's list has too. */
void ShopShowFirstPage(void)
{
    turn_windows(0, 0);
}

/* The page of the goods. */
void ShopShowGoodsPage(void)
{
    turn_windows(GOODS_PAGE_ACROSS, 0);
}

/*
 * @routine C3:B86D ShopTurnToNumber
 * WHAT IT DOES: Turns the windows to the page that asks for a number, with what the item does.
 */
void ShopTurnToNumber(void)
{
    turn_windows(0, NUMBER_PAGE_DOWN);
    MenuDescriptionWipe();
    MenuShopDescriptionTiles();
}

/*
 * @routine C3:B8C4 ShopDrawScreen
 * @routine C3:B94E ShopClearLayer1
 * WHAT IT DOES: Draws all of the shop's windows and headings.
 */
void ShopDrawScreen(void)
{
    const MenuBox *windows = VER(windows_english, windows_japanese);
    unsigned count = VER(COUNT(windows_english), COUNT(windows_japanese));

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    MenuClearMap(LAYER_2, SCREEN_RIGHT);
    MenuClearMap(LAYER_2, SCREEN_BELOW);
    for (unsigned i = 0; i < count; i++) {
        MenuWindow(&windows[i]);
    }
    clear_layer_1();
    ShopDrawHeading();
    ShopText(SHOPS_TEXT_CHOICE);
    ShopText(SHOPS_TEXT_HELLO);
    MenuDescriptionReady();
}

/*
 * @routine C3:C2F2 ShopPlainColour
 * WHAT IT DOES: Writes one of the shop's texts in the plain colour.
 */
void ShopText(ShopsText text)
{
    MenuTextHere(&shops_texts, text, LETTERS_WHITE);
}

/*
 * @routine C3:C2F7 ShopHeadingColour
 * WHAT IT DOES: Writes one of the shop's texts in the colour of headings.
 */
void ShopHeading(ShopsText text)
{
    MenuTextHere(&shops_texts, text, LETTERS_3_BLUE);
}

/*
 * @routine C3:B95A ShopDrawHeading
 * @routine C3:BFD3 ShopWriteKind
 * WHAT IT DOES: Writes the kind of shop and the party's money into a clean third layer.
 */
void ShopDrawHeading(void)
{
    MenuClearMap(LAYER_3, SCREEN_FIRST);
    MenuClearMap(LAYER_3, SCREEN_RIGHT);
    MenuClearMap(LAYER_3, SCREEN_BELOW);
    if (shop.record->kind != 0) {
        ShopHeading((ShopsText)(SHOPS_TEXT_WEAPON + shop.record->kind - 1));
    }
    ShopHeading(SHOPS_TEXT_GP);
    MenuNumber(MENU_PLACE(LAYER_3, 21, 7), game.money, 7, LETTERS_WHITE);
}

/*
 * @routine C3:BAA5 ShopBeginNumberPage
 * WHAT IT DOES: Writes the headings of the page that asks for a number.
 */
void ShopBeginNumberPage(void)
{
    ShopDrawHeading();
    ShopWriteOwnedHeadings();
}

/*
 * @routine C3:C018 ShopLineSpacing
 * WHAT IT DOES: Puts the lines of the third layer closer together, twelve dots a line in place of sixteen.
 */
void ShopLineSpacing(void)
{
    static const LineRun runs[] = {
        { 47, 4 }, { 12, 4 }, { 12, 8 }, { 12, 12 }, { 12, 16 }, { 12, 20 }, { 12, 24 }, { 12, 28 }, { 12, 32 },
        { 12, 36 }, { 12, 40 }, { 12, 44 }, { 12, 48 }, { 12, 52 }, { 12, 56 }, { 12, 60 }, { 0, 0 }
    };

    menu_lines(NSHVC_LINE_SCROLL_Y + LAYER_3, runs);
}

/*
 * @routine C3:C2E1 ShopWriteOwnedHeadings
 * WHAT IT DOES: Writes the headings for how many are owned and how many are worn.
 */
void ShopWriteOwnedHeadings(void)
{
    ShopHeading(SHOPS_TEXT_OWNED);
    ShopHeading(SHOPS_TEXT_WORN);
}
