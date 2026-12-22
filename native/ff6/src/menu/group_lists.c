/* Who stands in which place on the screen where parties are formed, and who may not be moved. */
#include <string.h>

#include "menu/menu_core.h"
#include "menu/menu_party.h"

u8 group_places[GROUP_PLACES];

/* How many parties are to be formed. */
u8 group_count(void)
{
    enum { COUNT = 0x07 };

    return menu_request.operand & COUNT;
}

/*
 * @routine C3:790C MenuGroupsLocked
 * WHAT IT DOES: Tells whether a character may not be moved; never so for nobody.
 */
bool group_locked(u8 character)
{
    return character != NOTHING && (menu_request.operand_second >> character & 1) != 0;
}

/*
 * @routine C3:76EA MenuGroupsGather
 * @routine C3:7738 MenuGroupsArrange
 * @routine C3:77C3 MenuGroupsAppendTwo
 * @routine C3:77D6 MenuGroupsAppendOne
 * @routine C3:7B25 MenuGroupOrder
 * WHAT IT DOES: Puts who is in a party into the place he has there. Of two with the same place the later one shows.
 */
static void gather_groups(void)
{
    memset(&group_places[POOL_PLACES], NOTHING, GROUP_PLACES - POOL_PLACES);
    for (u8 who = 0; who < CHARACTERS; who++) {
        const CharacterPlace *place = &game.places[who];

        if (place->present && place->party != 0 && place->party <= group_count()) {
            group_places[POOL_PLACES + (place->party - 1) * GROUP_MEMBERS + place->slot] = who;
        }
    }
}

/*
 * @routine C3:7613 MenuGroupsRebuild
 * @routine C3:7677 MenuGroupsBuildRest
 * WHAT IT DOES: Makes the parties' places and all figures anew. The places of those in no party are left as they are,
 * so that nobody moves up after an exchange.
 */
void MenuGroupsBuildRest(void)
{
    gather_groups();
    MenuFiguresGroups();
    MenuFiguresUpper();
}

/*
 * @routine C3:762A MenuGroupsBuild
 * WHAT IT DOES: Fills all places from where the characters are. If the screen was asked for with all of them out,
 * everyone is first taken out of his party.
 */
void MenuGroupsBuild(void)
{
    enum { ALL_OUT = 0x80 };
    unsigned pool = 0;

    memset(group_places, NOTHING, sizeof group_places);
    if (menu_request.operand & ALL_OUT) {
        for (unsigned who = 0; who < CHARACTERS; who++) {
            game.places[who].party = 0;
        }
    }
    for (u8 who = 0; who < CHARACTERS; who++) {
        if (game.places[who].present && game.places[who].party == 0) {
            group_places[pool] = who;
            pool++;
        }
    }
    MenuGroupsBuildRest();
}
