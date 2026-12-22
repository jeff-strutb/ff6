/* The shop: buying, from the list of goods to the money paid. */
#include "ff6.h"

/* Steps of the menu loop that the shop goes through. */
enum { STEP_GOODS = 0x26, STEP_BUY_NUMBER = 0x27, STEP_BOUGHT = 0x28 };

enum { BAG_PLACES = 0x100, MOST_OF_ONE = 99, MESSAGE_FRAMES = 0x20, NOTHING = 0xFF };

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

/* The wrong sound, a line from the shopkeeper, and a wait. */
static void refuse(u16 text)
{
    MenuSoundWrong();
    write_text(text);
    ShopLetLineStand();
}

/*
 * @routine C3:B5B7 ShopBuyDo
 * WHAT IT DOES: Puts what was bought into the bag, takes the money and says goodbye.
 * HOW: Looks for the item in the bag's 256 places; if it is there the number is added, else it
 * goes into the first empty place, a search that has no end of its own. The price of one is
 * multiplied by the number and taken from the money, 24 bits. The money is then held to its limit.
 * WAITS: no.
 * Entry: the choice at $4B, the number at $28. Exit: nothing.
 */
void ShopBuyDo(void)
{
    struct r_a16_x16 choice = ShopChosenGoods();
    u8 item = LO(choice.a);
    u16 place = rd16(zero_word);
    u8 number, had;
    u8 low, cost_low;
    u16 high, cost_high;
    bool c;

    while (rd8(bag_items + place) != item) {
        place++;
        if (place == BAG_PLACES) {
            break;
        }
    }
    if (place != BAG_PLACES) {
        number = rd8(menu_chosen_number);
        had = rd8(bag_counts + place);
        wr8(bag_counts + place, (u8)(number + had));
    } else {
        place = rd16(zero_word);
        while (rd8(bag_items + place) != NOTHING) {
            place++;
        }
        number = rd8(menu_chosen_number);
        wr8(bag_counts + place, number);
        item = rd8(menu_list_entries + choice.x);
        wr8(bag_items + place, item);
    }

    ShopSumToPay();
    c = true;
    low = rd8(party_money);
    cost_low = rd8(menu_scratch_word_1);
    wr8(party_money, sub8(low, cost_low, &c));
    high = rd16(party_money + 1);
    cost_high = rd16(menu_scratch_word_1 + 1);
    wr16(party_money + 1, sub16(high, cost_high, &c));
    MenuMoneyLimit();
    write_text(VER(0xC3BD, 0xD327));    /* "Bye!" */
    ShopLetLineStand();
}

/*
 * @routine C3:B60E ShopStepBought
 * WHAT IT DOES: Menu step $28: leaves the shopkeeper's line on the screen for a while, then goes
 * back to the goods.
 * HOW: The vertical blank counts $20 down.
 * WAITS: no; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void ShopStepBought(void)
{
    if (rd8(menu_wait_frames) == 0) {
        ShopShowGoods();
    }
}

/*
 * @routine C3:B7A3 ShopOpenBuying
 * WHAT IT DOES: "Buy" was chosen: starts the figures of the characters and shows the goods.
 * HOW: Lays the hand out for the eight goods, clears bit 3 of $47 so that the figures move, starts
 * the figures and the signs beside them, and goes on with the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopOpenBuying(void)
{
    enum { FIGURES_STILL = 0x08 };

    ShopGoodsHandLayout();
    ShopGoodsHandPlace();
    clear8(ending_names_end, FIGURES_STILL);
    ShopStartFigures();
    ShopStartSigns();
    ShopShowGoods();
}

/*
 * @routine C3:B7B3 ShopShowGoods
 * WHAT IT DOES: Shows the list of goods and lets the player choose.
 * HOW: Turns the second layer to the windows of the goods, writes the list, finds for whom each
 * thing would be better or worse, and sets step $26.
 * WAITS: for the parts of lines outside the picture, where the multiplier may be used.
 * Entry: nothing. Exit: nothing.
 */
void ShopShowGoods(void)
{
    u16 down;

    wr16(menu_layer2_across, 0x0100);
    down = rd16(zero_word);
    wr16(menu_layer2_down, down);
    ShopDrawGoods();
    ShopCompareGoods();
    wr8(menu_step, STEP_GOODS);
}

/*
 * @routine C3:B7E6 ShopTryToBuy
 * WHAT IT DOES: A thing was chosen: asks how many, unless it cannot be bought.
 * HOW: A tool, kind 0, is refused if there is one in the bag already. Then the price of one is
 * compared with the money; with more than 65535 it is always enough.
 * WAITS: for the part of a line outside the picture.
 * Entry: the choice at $4B, the number had at $69. Exit: nothing.
 */
void ShopTryToBuy(void)
{
    enum { KIND = 0x07 };
    u8 item = LO(ShopChosenGoods().a);
    u16 record, price, money;
    u8 choice;

    MenuItemRecordOffset(item);
    record = rd16(MPYL);
    if ((rd8(item_data + record) & KIND) == 0) {
        (void)ShopGoodsInBag();
        if (rd8(menu_number_kept) != 0) {
            refuse(VER(0xC3F5, 0xD363));    /* "One's plenty!" */
            return;
        }
    }
    if (rd8(party_money + 2) == 0) {
        choice = rd8(menu_hand_number);
        price = rd16(shop_prices + (u8)(choice << 1));
        money = rd16(party_money);
        if (price > money) {
            refuse(VER(0xC3CE, 0xD33D));    /* "You need more GP!" */
            return;
        }
    }
    ShopAskNumberToBuy();
}

/*
 * @routine C3:B82F ShopCountRoom
 * WHAT IT DOES: Finds how many more of a thing the party may have.
 * HOW: Those in the bag and those worn go to $69 as one sum; $6A is what is left up to 99.
 * WAITS: no.
 * Entry: the number in the bag at $64, the number worn at $65. Exit: nothing.
 */
void ShopCountRoom(void)
{
    u8 in_bag = rd8(menu_number_kept);
    u8 worn = rd8(shop_worn);

    wr8(menu_party_members, (u8)(in_bag + worn));
    wr8(menu_party_members + 1, (u8)(MOST_OF_ONE - rd8(menu_party_members)));
}

/*
 * @routine C3:B83E ShopAskNumberToBuy
 * WHAT IT DOES: Asks how many are to be bought, unless the party has 99.
 * HOW: Puts the hand at 8, $34, draws the item with its number and price, and sets step $27.
 * WAITS: for the parts of lines outside the picture.
 * Entry: the choice at $4B, the number had at $69. Exit: nothing.
 */
void ShopAskNumberToBuy(void)
{
    if (rd8(menu_party_members) >= MOST_OF_ONE) {
        refuse(VER(0xC3E2, 0xD351));        /* "Too many!" */
        return;
    }
    MenuSoundChosen();
    wr16(menu_hand_place_x, 0x0008);
    wr16(menu_hand_place_y, 0x0034);
    wr8(menu_step, STEP_BUY_NUMBER);
    ShopBeginNumberPage();
    ShopShowItemToBuy();
    write_text(VER(0xC396, 0xD2EE));        /* "How many?" */
    ShopTurnToNumber();
}

/*
 * @routine C3:B87D ShopLetLineStand
 * WHAT IT DOES: Leaves the shopkeeper's line on the screen for 32 frames.
 * HOW: Step $28 waits for the count at $20 and shows the goods again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopLetLineStand(void)
{
    wr8(menu_step, STEP_BOUGHT);
    wr8(menu_wait_frames, MESSAGE_FRAMES);
}
