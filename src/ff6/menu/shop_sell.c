/* The shop: selling, from the bag's list to the money got. */
#include "ff6.h"

/* Steps of the menu loop that the shop goes through. */
enum { STEP_SELL_NUMBER = 0x2A, STEP_SOLD = 0x2B };

enum { MESSAGE_FRAMES = 0x20, NOTHING = 0xFF };

/* Buttons: the first byte at $08, the second at $09, and the pad with repeats at $0B. */
enum { TAKE = 0x80, BACK = 0x80, PAD_RIGHT = 0x01, PAD_LEFT = 0x02, PAD_DOWN = 0x04, PAD_UP = 0x08 };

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
 * @routine C3:B616 ShopStepSellChoose
 * WHAT IT DOES: Menu step $29: the player chooses in the bag what to sell.
 * HOW: Turning a page comes first and ends the step. B goes back to the shop's first choice. A on
 * an empty place gives the wrong sound and flickers the screen; on a thing it asks for the number and sets
 * step $2A.
 * WAITS: when a thing is taken, for a vertical blank and for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopStepSellChoose(void)
{
    enum { HAND_MOVES = 0x10, LIST_OF_ITEMS = 0, SHOW_ARROWS = 0xC0 };

    set8(menu_mode_flags, HAND_MOVES);
    wr8(menu_list_kind, LIST_OF_ITEMS);
    MenuAskLayer1();
    if (MenuListTurnPage()) {
        return;
    }
    MenuItemListMove();
    if (rd8(menu_buttons_new + 1) & BACK) {
        MenuSoundHandAlways();
        ShopBackToChoice();
        return;
    }
    if (!(rd8(menu_buttons_new) & TAKE)) {
        return;
    }
    if (ShopChosenInBag().a == NOTHING) {
        MenuSoundWrong();
        MenuFlickerStart();
        return;
    }
    MenuSoundChosen();
    clear8(menu_hands_shown, SHOW_ARROWS);
    (void)MenuClearLayer1();
    MenuAskLayer1();
    MenuWaitVblank();
    wr8(menu_step, STEP_SELL_NUMBER);
    wr16(menu_hand_place_x, 0x0008);
    wr16(menu_hand_place_y, 0x0034);
    ShopBeginNumberPage();
    ShopShowItemToSell();
    write_text(VER(0xC3B1, 0xD316));        /* "How many?" */
    ShopTurnToNumber();
}

/* The pad changes the number to sell: across by one, up and down by ten, from 1 to what there is.
   Left looks at up and down as well. Ten less than ten changes nothing. */
static void change_number(void)
{
    u8 number, most;

    if (rd8(menu_buttons_repeating + 1) & PAD_RIGHT) {
        MenuSoundHand();
        number = rd8(menu_chosen_number);
        most = rd8(menu_number_kept);
        if (number != most) {
            (void)inc8(menu_chosen_number);
        }
        return;
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_LEFT) {
        MenuSoundHand();
        if (rd8(menu_chosen_number) == 1) {
            return;
        }
        (void)dec8(menu_chosen_number);
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_UP) {
        MenuSoundHand();
        number = (u8)(10 + rd8(menu_chosen_number));
        most = rd8(menu_number_kept);
        if (number >= most) {
            number = rd8(menu_number_kept);
        }
        wr8(menu_chosen_number, number);
        return;
    }
    if (rd8(menu_buttons_repeating + 1) & PAD_DOWN) {
        MenuSoundHand();
        number = (u8)(rd8(menu_chosen_number) - 10);
        if (number & 0x80) {
            wr8(menu_chosen_number, 1);
        } else if (number >= 1) {
            wr8(menu_chosen_number, number);
        }
    }
}

/*
 * @routine C3:B676 ShopStepSellNumber
 * WHAT IT DOES: Menu step $2A: the player sets how many to sell.
 * HOW: Draws the number and what it brings, then reads the pad. B goes back to the bag's list, A
 * sells with a sound of its own. The figures shown are those before the pad was read.
 * WAITS: for the part of a line outside the picture.
 * Entry: the number at $28, the number had at $64. Exit: nothing.
 */
void ShopStepSellNumber(void)
{
    u16 zero;

    MenuShopFlagsAmount();
    MenuShopTextOfOwned();
    ShopSumToGet();
    ShopShowSumToGet();
    change_number();
    if (rd8(menu_buttons_new + 1) & BACK) {
        MenuSoundHandAlways();
        zero = rd16(zero_word);
        wr16(menu_layer2_across, zero);
        wr16(menu_layer2_down, zero);
        ShopDrawHeading();
        write_text(VER(0xC326, 0xD27E));    /* "BUY  SELL  EXIT" */
        ShopShowBagAgain();
        return;
    }
    if (rd8(menu_buttons_new) & TAKE) {
        MenuEffectBF();
        ShopSellDo();
    }
}

/*
 * @routine C3:B708 ShopSellDo
 * WHAT IT DOES: Gives the money for what is sold and takes it out of the bag.
 * HOW: Half the price times the number is added to the money, 24 bits, and that is held to its
 * limit. If all are sold the place in the bag is emptied. Sets step $2B for 32 frames.
 * WAITS: for the part of a line outside the picture.
 * Entry: the number at $28, the number had at $64, the bag's place at $4B. Exit: nothing.
 */
void ShopSellDo(void)
{
    u8 low, gain_low, had, sold;
    u16 high, gain_high, place;
    bool c = false;

    ShopSumToGet();
    low = rd8(party_money);
    gain_low = rd8(menu_scratch_word_1);
    wr8(party_money, add8(low, gain_low, &c));
    high = rd16(party_money + 1);
    gain_high = rd16(menu_scratch_word_1 + 1);
    wr16(party_money + 1, add16(high, gain_high, &c));

    had = rd8(menu_number_kept);
    sold = rd8(menu_chosen_number);
    place = ShopChosenInBag().y;
    if (had != sold) {
        had = rd8(bag_counts + place);
        sold = rd8(menu_chosen_number);
        wr8(bag_counts + place, (u8)(had - sold));
    } else {
        wr8(bag_items + place, NOTHING);
        wr8(bag_counts + place, 0);
    }
    MenuMoneyLimit();
    write_text(VER(0xC3BD, 0xD327));        /* "Bye!" */
    wr8(menu_step, STEP_SOLD);
    wr8(menu_wait_frames, MESSAGE_FRAMES);
}

/*
 * @routine C3:B752 ShopStepSold
 * WHAT IT DOES: Menu step $2B: leaves the shopkeeper's line on the screen for a while, then shows
 * the bag again.
 * HOW: The vertical blank counts $20 down; then the second layer is put back to its beginning.
 * WAITS: no, but for the drawing at the end; it is run once a frame.
 * Entry: nothing. Exit: nothing.
 */
void ShopStepSold(void)
{
    u16 zero;

    if (rd8(menu_wait_frames) != 0) {
        return;
    }
    zero = rd16(zero_word);
    wr16(menu_layer2_across, zero);
    wr16(menu_layer2_down, zero);
    ShopShowBagAgain();
}
