/* The shop: where the hand goes. */
#include "menu/menu_shops.h"

static const HandLayout choice_layout = { false, true, 0, 0, 3, 1 };
static const HandPlace choice_places[] = {
    { 0x08, 0x34 }, { VER(0x30, 0x28), 0x34 }, { VER(0x60, 0x48), 0x34 }
};

/* The rows are set to the number of goods when the list is written. */
static const HandLayout goods_layout = { true, false, 0, 0, 1, SHOP_GOODS };
enum { GOODS_X = VER(0, 8) };
static const HandPlace goods_places[SHOP_GOODS] = {
    { GOODS_X, 0x34 }, { GOODS_X, 0x40 }, { GOODS_X, 0x4C }, { GOODS_X, 0x58 },
    { GOODS_X, 0x64 }, { GOODS_X, 0x70 }, { GOODS_X, 0x7C }, { GOODS_X, 0x88 }
};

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
    MenuHandPlaceAcrossFirst(choice_places);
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
    MenuHandPlaceAcrossFirst(goods_places);
}
