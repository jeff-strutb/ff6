/* Putting things into the party's bag and taking them out, one at a time. */
#include "ff6.h"

enum { BAG_PLACES = 0x100, EMPTY = 0xFF, MOST = 99 };

/*
 * @routine C3:9D5E MenuBagAdd
 * WHAT IT DOES: Puts one item in the bag.
 * HOW: Looks for the item; if it is there its count goes up, to 99 at most, and what is over is
 * lost. Else it takes the first empty place with a count of 1. The item $FF, from an empty slot,
 * is turned away only after it was compared with the first place: if that place is empty, its
 * count goes up. With all 256 places in use by other items the search for an empty one runs on
 * through memory.
 * WAITS: no.
 * Entry: the item. Exit: nothing.
 */
void MenuBagAdd(u8 a)
{
    u16 place;

    wr8(menu_scratch_byte_1, a);
    place = rd16(zero_word);
    do {
        if (rd8(bag_items + place) == a) {
            u8 count = rd8(bag_counts + place);

            if (count != MOST) {
                wr8(bag_counts + place, (u8)(count + 1));
            }
            return;
        }
        if (a == EMPTY) {
            return;
        }
        place++;
    } while (place != BAG_PLACES);
    place = rd16(zero_word);
    while (rd8(bag_items + place) != EMPTY) {
        place++;
    }
    wr8(bag_counts + place, 1);
    wr8(bag_items + place, rd8(menu_scratch_byte_1));
}

/*
 * @routine C3:9D97 MenuBagTake
 * WHAT IT DOES: Takes one item out of the bag.
 * HOW: Looks for the item and counts it down; the last one leaves the place empty. An item that
 * is not there changes nothing. The item $FF finds the first empty place, whose count of 0
 * becomes 255.
 * WAITS: no.
 * Entry: the item. Exit: nothing.
 */
void MenuBagTake(u8 a)
{
    u16 place;

    wr8(menu_scratch_byte_1, a);
    place = rd16(zero_word);
    while (rd8(bag_items + place) != a) {
        place++;
        if (place == BAG_PLACES) {
            return;
        }
    }
    if (rd8(bag_counts + place) == 1) {
        wr8(bag_counts + place, 0);
        wr8(bag_items + place, EMPTY);
    } else {
        (void)dec8(bag_counts + place);
    }
}
