/* The party as the menu keeps it: who is in it, where he stands, and the menu's fresh start. */
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/*
 * @routine C3:68FA MenuClearVariables
 * WHAT IT DOES: Gives all that the menus' parts share its first values.
 */
void MenuClearVariables(void)
{
    MenuVariablesClear();
    MenuClearScroll();
    MenuDescriptionWipe();
    figures_shown = 0;
    menu_looked_at = 0;
    party_swap_left = 0;
    party_swap_drawn = false;
    config_page = 0;
}

/*
 * @routine C3:6904 MenuClearScroll
 * WHAT IT DOES: Puts all three layers back to the upper left corner. A list that slides stops.
 */
void MenuClearScroll(void)
{
    for (unsigned layer = LAYER_1; layer <= LAYER_3; layer++) {
        picture.layer[layer].scroll_x = 0;
        picture.layer[layer].scroll_y = 0;
    }
    menu_list_moved = 0;
}

/*
 * @routine C3:6915 MenuListParty
 * WHAT IT DOES: Lists the members of the party in play: who stands in each of its four places and in which row.
 */
void MenuListParty(void)
{
    MenuPartyListClear();
    for (u8 who = 0; who < CHARACTERS; who++) {
        const CharacterPlace *place = &game.places[who];

        if (place->present && place->party == game.party) {
            menu_party[place->slot] = (MenuMember){
                .character = &game.characters[who], .number = who, .back_row = place->back_row, .slot = place->slot
            };
        }
    }
}

/*
 * @routine C3:6989 MenuKeepPartyOrder
 * WHAT IT DOES: Writes the party's order and rows, as they are now in the menu, back to the characters' places.
 */
void MenuKeepPartyOrder(void)
{
    for (u8 slot = 0; slot < MENU_MEMBERS; slot++) {
        const MenuMember *member = &menu_party[slot];

        if (member->character != NULL) {
            game.places[member->number].slot = slot;
            game.places[member->number].back_row = member->back_row;
        }
    }
}
