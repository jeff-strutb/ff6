/* The hand where parties are formed: among those in no party, and among one, two or three parties. */
#include "menu/menu_core.h"
#include "menu/menu_party.h"

bool group_hand_below;

/* What the hand has among the parties, by how many there are; its places are counted down the columns, so that each
   party has four in a row. */
typedef struct GroupHand { u8 layout, places; } GroupHand;

static const GroupHand *hand_below(void)
{
    static const GroupHand hands[] = {
        { PARTY_HANDS_ONE_GROUP, PARTY_PLACES_ONE_GROUP },
        { PARTY_HANDS_TWO_GROUPS, PARTY_PLACES_TWO_GROUPS },
        { PARTY_HANDS_THREE_GROUPS, PARTY_PLACES_THREE_GROUPS }
    };
    u8 count = group_count();

    return &hands[count == 1 ? 0 : count == 2 ? 1 : 2];
}

/* The place under the hand. */
u8 group_hand_place(void)
{
    return (u8)(menu_hand.number + (group_hand_below ? POOL_PLACES : 0));
}

/*
 * @routine C3:749A MenuGroupsPlaceOne
 * @routine C3:74A9 MenuGroupsPlaceTwo
 * @routine C3:74B8 MenuGroupsPlaceThree
 * WHAT IT DOES: Finds where the hand is drawn among the parties.
 */
static void place_below(void)
{
    MenuHandPlaceDownFirst(party_hand_places + hand_below()->places);
}

/*
 * @routine C3:73DB MenuGroupsHandDown
 * @routine C3:7432 MenuGroupsColumnDown
 * @routine C3:7491 MenuGroupsLayoutOne
 * @routine C3:74A0 MenuGroupsLayoutTwo
 * @routine C3:74AF MenuGroupsLayoutThree
 * WHAT IT DOES: Puts the hand on the parties when it comes down from the upper part: with one or two of them in its
 * column, but no further than the last one; with three in the one that lies below.
 */
void MenuGroupsHandDown(void)
{
    u8 column = menu_hand.column;
    u8 count = group_count();

    MenuHandLayout(&party_hand_layouts[hand_below()->layout]);
    if (count == 1 || count == 2) {
        u8 last = (u8)(2 * count - 1);

        menu_hand.column = column < last ? column : last;
    } else {
        menu_hand.column = group_columns_down[column];
    }
    place_below();
}

/* Finds where the hand is drawn in the part it is in. */
void MenuGroupsHandPlace(void)
{
    if (group_hand_below) {
        place_below();
    } else {
        MenuGroupsPlaceUpper();
    }
}

/*
 * @routine C3:7415 MenuGroupsHandMove
 * @routine C3:7488 MenuGroupsMoveUpper
 * @routine C3:7497 MenuGroupsMoveOne
 * @routine C3:74A6 MenuGroupsMoveTwo
 * @routine C3:74B5 MenuGroupsMoveThree
 * WHAT IT DOES: Moves the hand inside the part it is in.
 */
void MenuGroupsHandMove(void)
{
    MenuHandMove();
    MenuGroupsHandPlace();
}

/*
 * @routine C3:744C MenuGroupsColumnUp
 * WHAT IT DOES: Puts the hand in the column of the upper part that lies over a column of the parties.
 */
void MenuGroupsColumnUp(u8 column)
{
    menu_hand.column = group_columns_up[column];
}

/*
 * @routine C3:7482 MenuGroupsLayoutUpper
 * WHAT IT DOES: Loads the hand's layout for the characters in no party: eight columns, two rows.
 */
void MenuGroupsLayoutUpper(void)
{
    MenuHandLayout(&party_hand_layouts[PARTY_HANDS_POOL]);
}

/*
 * @routine C3:748B MenuGroupsPlaceUpper
 * WHAT IT DOES: Finds where the hand is drawn among the characters in no party.
 */
void MenuGroupsPlaceUpper(void)
{
    MenuHandPlaceAcrossFirst(party_hand_places + PARTY_PLACES_POOL);
}
