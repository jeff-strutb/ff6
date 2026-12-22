/* The shop: opening it, choosing between buying, selling and leaving, and the buying steps. */
#include "ff6.h"

/*
 * $28 is how many are to be bought and $6A how many still fit into the bag. $F1 is what they cost in
 * all, 24 bits, and $1860 the party's money.
 */
enum { BUTTON_A = 0x80, BUTTON_B = 0x80 };
enum { BUTTON_RIGHT = 0x01, BUTTON_LEFT = 0x02, BUTTON_DOWN = 0x04, BUTTON_UP = 0x08 };
enum { STEP_FADE_OUT = 0x00, STEP_FADE_IN = 0x01, STEP_SHOP_CHOICE = 0x25, MENU_OVER = 0xFF };
enum { TEN = 10 };

/*
 * @routine C3:B466 MenuStepShopOpen
 * WHAT IT DOES: In the US version: the menu step that opens the shop. In the Japanese version this
 * address holds the drawing of one letter that a sword technique's name can have.
 * HOW: US: turns the screen off and runs on into the opening. Japanese: clears the strip, puts the pen
 * to its left end and joins letter $80 plus $E4 of the font's third extra set.
 * WAITS: US: for the vertical blank, once. Japanese: no.
 * Entry: US: nothing. Japanese: $E4 is the letter, $F3 the strip's bytes. Exit: nothing.
 */
void MenuStepShopOpen(void)
{
#if JP
    enum { FIRST_LETTER = 0x80, LETTER_SET = 0x3F40 };
    u8 letter;

    MenuLetterStripClear();
    wr8(menu_letter_pen, 0);
    wr8(menu_scratch_bank_2, 0);
    wr8(menu_scratch_bank_2 + 1, 0);
    letter = (u8)(rd8(menu_scratch_byte_5) + FIRST_LETTER);
    wr16(menu_scratch_address_2, LETTER_SET);
    MenuLetterJoin(letter);
#else
    MenuScreenOff();
    MenuShopOpen();
#endif
}

/*
 * @routine C3:B469 MenuShopOpen
 * WHAT IT DOES: Opens the shop, with the hand on the choice between buying, selling and leaving.
 * HOW: Resets scrolling and the tables that change it, starts the hand, draws the screen, and sets the
 * fade in with the choosing step after it. The US version also takes the windows' limits back; the
 * Japanese one turns the screen off here.
 * WAITS: for the vertical blank, once.
 * Entry: nothing. Exit: nothing.
 */
void MenuShopOpen(void)
{
    enum { CHANNELS_6_7 = 0xC0 };

#if JP
    MenuScreenOff();
    MenuClearScroll();
#else
    MenuClearScroll();
    MenuWindowMaskStop();
#endif
    wr8(BG1SC, 0x03);
    clear8(menu_table_channels, CHANNELS_6_7);
    wr8(menu_hands_shown, 2);
    wr8(menu_list_first_row, 0);
    ShopChoiceHandLayout();
    ShopChoiceHandPlace();
    MenuHandTaskStart();
    ShopDrawScreen();
    MenuItemListEffects();
    ShopLineSpacing();
    wr8(menu_step_next, STEP_SHOP_CHOICE);
    wr8(menu_step, STEP_FADE_IN);
    MenuScreenOn();
}

/*
 * @routine C3:B49B MenuStepShopChoice
 * WHAT IT DOES: The menu step in which buying, selling or leaving is chosen.
 * HOW: Moves the hand. A goes on by the hand's place, B leaves the shop.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepShopChoice(void)
{
    ShopChoiceHandMove();
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        MenuSoundChosen();
        ShopChoiceTaken();
        return;
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) == 0) {
        MenuShopStepEnd();
        return;
    }
    MenuSoundHandAlways();
    MenuShopLeave();
}

/*
 * @routine C3:B4B3 MenuShopLeave
 * WHAT IT DOES: Leaves the shop.
 * HOW: 0 at $0205 for the caller, and the fade out with the menu's end after it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShopLeave(void)
{
    wr8(menu_answer, 0);
    wr8(menu_step_next, MENU_OVER);
    wr8(menu_step, STEP_FADE_OUT);
    MenuShopStepEnd();
}

/*
 * @routine C3:B4BC MenuShopStepEnd
 * WHAT IT DOES: Nothing: the shared return of the shop's first step.
 * HOW: A lone return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShopStepEnd(void)
{
}

/*
 * @routine C3:B4BD MenuStepShopBuyList
 * WHAT IT DOES: The menu step in which the thing to buy is chosen.
 * HOW: Moves the hand and shows what is under it: how many the party has, and its text. B goes back to
 * the first choice. A works out how many more fit into the bag and goes on to how many to buy.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuStepShopBuyList(void)
{
    set8(menu_mode_flags, 0x10);
    MenuAskLayer3();
    ShopGoodsHandMove();
    ShopShowInBag();
    ShopShowWornToBuy();
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        ShopBackToChoice();
        return;
    }
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        ShopCountRoom();
        ShopTryToBuy();
    }
}

/*
 * @routine C3:B4E6 MenuShopFlagsAmount
 * WHAT IT DOES: Sets the menu's flags for the screens on which an amount is chosen.
 * HOW: Clears bit 4 of $45 and sets bit 5.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShopFlagsAmount(void)
{
    clear8(menu_mode_flags, 0x10);
    set8(menu_mode_flags, 0x20);
}

/*
 * @routine C3:B4EF MenuShopTextOfWare
 * WHAT IT DOES: Reads the text about the thing under the hand in the shop's list.
 * HOW: Points at the texts about items, then takes the item from the shop's list.
 * WAITS: no.
 * Entry: $4B is the hand's place. Exit: nothing.
 */
void MenuShopTextOfWare(void)
{
    MenuItemDescriptionTables();
    MenuExplain(ShopChosenGoods().a);
}

/*
 * @routine C3:B4F8 MenuShopTextOfOwned
 * WHAT IT DOES: Reads the text about the thing under the hand in the party's bag.
 * HOW: Points at the texts about items, then takes the item from the bag.
 * WAITS: no.
 * Entry: $4B is the hand's place. Exit: nothing.
 */
void MenuShopTextOfOwned(void)
{
    u16 place;

    MenuItemDescriptionTables();
    place = rd8(menu_hand_number);
    MenuExplain(rd8(bag_items + place));
}

/* Whether the party's money is enough for what is at $F1. */
static bool money_is_enough(void)
{
    u8 have = rd8(party_money);
    u8 price = rd8(menu_scratch_word_1);
    bool enough = have >= price;

    have = rd8(party_money + 1);
    price = rd8(menu_scratch_word_1 + 1);
    (void)sub8(have, price, &enough);
    have = rd8(party_money + 2);
    price = rd8(menu_scratch_word_2);
    (void)sub8(have, price, &enough);
    return enough;
}

/* Up and down: ten more or ten less. True if the step is over for this frame. */
static bool change_by_ten(void)
{
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_UP) != 0) {
        u8 amount;

        MenuSoundHand();
        amount = (u8)(TEN + rd8(menu_chosen_number));
        if (amount > rd8(menu_party_members + 1)) {
            amount = rd8(menu_chosen_number);
        }
        wr8(menu_chosen_number, amount);
        ShopSumToPay();
        if (!money_is_enough()) {
            wr8(menu_chosen_number, (u8)(rd8(menu_chosen_number) - TEN));
        }
        return true;
    }
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_DOWN) != 0) {
        u8 amount;

        MenuSoundHand();
        amount = (u8)(rd8(menu_chosen_number) - TEN);
        if ((amount & 0x80) != 0) {
            wr8(menu_chosen_number, 1);
            return false;
        }
        if (amount == 0) {
            return false;
        }
        wr8(menu_chosen_number, amount);
        return true;
    }
    return false;
}

/*
 * @routine C3:B505 MenuStepShopBuyAmount
 * WHAT IT DOES: The menu step in which how many to buy is chosen.
 * HOW: Shows the amount and its cost. Right and left change it by one, up and down by ten, between 1
 * and what fits into the bag; a step up that the money does not reach is taken back. From exactly ten
 * down does nothing. B goes back to the list, A buys. After most changes the frame ends without a look
 * at A and B.
 * WAITS: no.
 * Entry: $4B is the place in the shop's list, $28 the amount. Exit: nothing.
 */
void MenuStepShopBuyAmount(void)
{
    MenuShopFlagsAmount();
    MenuShopTextOfWare();
    ShopSumToPay();
    ShopShowSumToPay();
    if ((rd8(menu_buttons_repeating + 1) & BUTTON_RIGHT) != 0) {
        u8 amount;

        MenuSoundHand();
        amount = rd8(menu_chosen_number);
        if (amount != rd8(menu_party_members + 1)) {
            inc8(menu_chosen_number);
            ShopSumToPay();
            if (!money_is_enough()) {
                dec8(menu_chosen_number);
            }
            return;
        }
    } else {
        bool at_one = false;

        if ((rd8(menu_buttons_repeating + 1) & BUTTON_LEFT) != 0) {
            MenuSoundHand();
            at_one = rd8(menu_chosen_number) == 1;
            if (!at_one) {
                dec8(menu_chosen_number);
            }
        }
        if (!at_one && change_by_ten()) {
            return;
        }
    }
    if ((rd8(menu_buttons_new + 1) & BUTTON_B) != 0) {
        MenuSoundHandAlways();
        ShopShowGoods();
        return;
    }
    if ((rd8(menu_buttons_new) & BUTTON_A) != 0) {
        MenuEffectBF();
        ShopBuyDo();
    }
}
