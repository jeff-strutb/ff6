/* The shop: where the hand goes. */
#include "menu/menu_shops.h"

static const HandLayout choice_layout = { false, true, 0, 0, 3, 1 };

/* The rows are set to the number of goods when the list is written. */
static const HandLayout goods_layout = { true, false, 0, 0, 1, SHOP_GOODS };

/*
 * @routine C3:B886 ShopChoiceHandLayout
 * WHAT IT DOES: Lays out the hand for the choice of buying, selling and leaving.
 */
void ShopChoiceHandLayout(void)
{
    MenuHandLayout(&choice_layout);
}

/*
 * @routine C3:B88C ShopChoiceHandMove
 * WHAT IT DOES: Moves the hand among buying, selling and leaving.
 */
void ShopChoiceHandMove(void)
{
    MenuHandMove();
    ShopChoiceHandPlace();
}

/*
 * @routine C3:B88F ShopChoiceHandPlace
 * WHAT IT DOES: Places the hand at buying, selling or leaving.
 */
void ShopChoiceHandPlace(void)
{
    const HandPlace places[] = { { 0x08, 0x34 }, { VER(0x30, 0x28), 0x34 }, { VER(0x60, 0x48), 0x34 } };

    MenuHandPlaceAcrossFirst(places);
}

/*
 * @routine C3:B8A0 ShopGoodsHandLayout
 * WHAT IT DOES: Lays out the hand for the list of goods.
 */
void ShopGoodsHandLayout(void)
{
    MenuHandLayout(&goods_layout);
}

/*
 * @routine C3:B8A6 ShopGoodsHandMove
 * WHAT IT DOES: Moves the hand in the list of goods.
 */
void ShopGoodsHandMove(void)
{
    MenuHandMove();
    ShopGoodsHandPlace();
}

/*
 * @routine C3:B8A9 ShopGoodsHandPlace
 * WHAT IT DOES: Places the hand at one of the goods.
 */
void ShopGoodsHandPlace(void)
{
    enum { FIRST_Y = 0x34, ROWS_APART = 12 };
    HandPlace places[SHOP_GOODS];

    for (unsigned row = 0; row < SHOP_GOODS; row++) {
        places[row] = (HandPlace){ VER(0, 8), (u8)(FIRST_Y + ROWS_APART * row) };
    }
    MenuHandPlaceAcrossFirst(places);
}
