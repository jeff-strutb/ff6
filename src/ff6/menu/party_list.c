/* The party as the menu keeps it: who is in it, where his record is, and the menu's fresh start. */
#include "ff6.h"

enum { MEMBERS = 4, CHARACTERS = 16, NOBODY = 0xFF };

/*
 * @routine C3:68FA MenuClearVariables
 * WHAT IT DOES: Gives the menu's variables their starting values.
 * HOW: The direct page ones, the scrolling, then the work table at $7E:A271.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearVariables(void)
{
    MenuVariablesClear();
    MenuClearScroll();
    (void)MenuDescriptionWipe();
}

/*
 * @routine C3:6904 MenuClearScroll
 * WHAT IT DOES: Puts all three layers back to the upper left corner.
 * HOW: The six scroll words from $35 to $40, and the word at $41 that says how far a list has moved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearScroll(void)
{
    u16 none = rd16(zero_word);

    wr16(menu_layer1_across, none);
    wr16(menu_layer2_across, none);
    wr16(menu_layer3_across, none);
    wr16(menu_layer1_down, none);
    wr16(menu_layer2_down, none);
    wr16(menu_layer3_down, none);
    wr16(menu_list_scroll_moved, none);
}

/*
 * @routine C3:6915 MenuListParty
 * WHAT IT DOES: Lists the members of the party in play: who stands in each of its four places, his
 * flags, and the address of his record.
 * HOW: Goes through the 16 characters' bytes at $1850: bit 6 says he can be had, bits 0 to 2 the
 * party, bits 3 and 4 the place in it. Numbers go to $69 ($FF for nobody), flags to $75, addresses
 * from a table in ROM to $6D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListParty(void)
{
    enum { CAN_BE_HAD = 0x40, PARTY = 0x07, PLACE = 0x18 };
    u16 who, place;

    MenuPartyListClear();
    for (who = 0; who < CHARACTERS; who++) {
        u8 flags, party;

        if (!(rd8(character_flags + who) & CAN_BE_HAD)) {
            continue;
        }
        party = rd8(character_flags + who) & PARTY;
        if (party != rd8(party_number)) {
            continue;
        }
        flags = rd8(character_flags + who);
        wr8(menu_scratch_byte_1, flags & PLACE);
        place = (flags & PLACE) >> 3;
        wr8(menu_party_flags + place, flags);
        wr8(menu_party_members + place, (u8)who);
    }
    for (place = rd16(zero_word); place != MEMBERS; place++) {
        u8 member = rd8(menu_party_members + place);

        if (member != NOBODY) {
            wr16(DP(menu_member_records, place << 1), rd16(character_record_addresses + (u8)(member << 1)));
        }
    }
}

/*
 * @routine C3:6989 MenuKeepPartyOrder
 * WHAT IT DOES: Writes the party's order, as it is now in the menu, back into the characters' bytes.
 * HOW: Each member's flags at $75, with his place as bits 3 and 4, go to his byte at $1850.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuKeepPartyOrder(void)
{
    enum { ALL_BUT_PLACE = 0xE7 };
    u16 place;

    for (place = 0; place < MEMBERS; place++) {
        u8 who = rd8(DP(menu_party_members, place));

        if (who & 0x80) {
            continue;
        }
        wr8(menu_scratch_byte_1, rd8(DP(menu_party_flags, place)) & ALL_BUT_PLACE);
        wr8(character_flags + who, (u8)((place << 3) + rd8(menu_scratch_byte_1)));
    }
}

/*
 * @routine C3:69A9 MenuRememberParty
 * WHAT IT DOES: Keeps who was in the party when the menu was opened.
 * HOW: The four numbers at $69 go to $7E:AA89.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRememberParty(void)
{
    wr16(menu_party_at_opening, rd16(menu_party_members));
    wr16(menu_party_at_opening + 2, rd16(menu_party_members + 2));
}
