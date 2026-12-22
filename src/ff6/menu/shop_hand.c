/* The shop: where the hand goes. */
#include "ff6.h"

/*
 * @routine C3:B886 ShopChoiceHandLayout
 * WHAT IT DOES: Lays out the hand for the choice of buying, selling and leaving.
 * HOW: Hands the layout, three choices in a row, to the common routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopChoiceHandLayout(void)
{
    MenuHandLayoutHere(VER(0xB895, 0xC7EC));
}

/*
 * @routine C3:B88C ShopChoiceHandMove
 * WHAT IT DOES: Moves the hand among buying, selling and leaving.
 * HOW: The common move, then on into the placing.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopChoiceHandMove(void)
{
    MenuHandMove();
    ShopChoiceHandPlace();
}

/*
 * @routine C3:B88F ShopChoiceHandPlace
 * WHAT IT DOES: Places the hand at buying, selling or leaving.
 * HOW: Hands the list of places to the common routine.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopChoiceHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0xB89A, 0xC7F1));
}

/*
 * @routine C3:B8A0 ShopGoodsHandLayout
 * WHAT IT DOES: Lays out the hand for the list of goods.
 * HOW: Hands the layout, one column of eight rows, to the common routine. The rows are set to the
 * number of goods when the list is written.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopGoodsHandLayout(void)
{
    MenuHandLayoutHere(VER(0xB8AF, 0xC806));
}

/*
 * @routine C3:B8A6 ShopGoodsHandMove
 * WHAT IT DOES: Moves the hand in the list of goods.
 * HOW: The common move, then on into the placing.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopGoodsHandMove(void)
{
    MenuHandMove();
    ShopGoodsHandPlace();
}

/*
 * @routine C3:B8A9 ShopGoodsHandPlace
 * WHAT IT DOES: Places the hand at one of the goods.
 * HOW: Hands the list of places to the common routine.
 * WAITS: for the parts of lines outside the picture.
 * Entry: nothing. Exit: nothing.
 */
void ShopGoodsHandPlace(void)
{
    (void)MenuHandPlaceAcrossFirst(VER(0xB8B4, 0xC80B));
}
