/* Putting things into the party's bag and taking them out, one at a time. */
#include "menu/menu_items.h"

/*
 * @routine C3:9D5E MenuBagAdd
 * WHAT IT DOES: Puts one thing in the bag: one more where it is already, else into the first empty place. NOTHING, from
 * an empty slot, changes nothing.
 * HOW: Past 99 it is lost. There is always an empty place for a new thing: the bag has one more than there are things.
 */
void MenuBagAdd(u8 item)
{
    if (item == NOTHING) {
        return;
    }
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        if (game.bag_items[place] == item) {
            if (game.bag_counts[place] < MOST_IN_BAG) {
                game.bag_counts[place]++;
            }
            return;
        }
    }
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        if (game.bag_items[place] == NOTHING) {
            game.bag_counts[place] = 1;
            game.bag_items[place] = item;
            return;
        }
    }
}

/*
 * @routine C3:9D97 MenuBagTake
 * WHAT IT DOES: Takes one thing out of the bag; the last one leaves its place empty. NOTHING, and what is not there,
 * change nothing.
 */
void MenuBagTake(u8 item)
{
    if (item == NOTHING) {
        return;
    }
    for (unsigned place = 0; place < BAG_PLACES; place++) {
        if (game.bag_items[place] != item) {
            continue;
        }
        if (game.bag_counts[place] <= 1) {
            game.bag_counts[place] = 0;
            game.bag_items[place] = NOTHING;
        } else {
            game.bag_counts[place]--;
        }
        return;
    }
}
