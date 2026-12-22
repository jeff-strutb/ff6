/* party_order.c: what a scene does with a character: the party window lists him or not, he comes or goes. */
#include <string.h>

#include "battle/battle_script.h"
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"

/*
 * @routine C2:BA27 BattleGfxFindSceneCharacter
 * WHAT IT DOES: Finds which member of the party a character is; NOBODY if he is not in it.
 */
static u8 BattleGfxFindSceneCharacter(u8 character)
{
    for (u8 member = 0; member < MEMBERS; member++) {
        if (member_looks[member].character == character) {
            return member;
        }
    }
    return NOBODY;
}

/*
 * @routine C2:BA4B BattleGfxSceneListCharacter
 * WHAT IT DOES: Puts a character into the party window's list or takes him out. The drawn names are blanked in any
 * case.
 * HOW: Who goes leaves no gap in the list. Who comes gets his place by his number, and the others with him.
 */
void BattleGfxSceneListCharacter(u8 character, bool goes)
{
    const Cell blank = { .tile = LETTERS_FONT + 0xFF, .priority = 1 };
    u8 member = BattleGfxFindSceneCharacter(character);
    u8 listed = 0, line = 0;

    if (member != NOBODY) {
        for (u8 i = 0; i < MEMBERS; i++) {
            if (party_window_order[i] != NOBODY) {
                listed |= (u8)(1u << party_window_order[i]);
            }
        }
        if (goes) {
            listed &= (u8)~(1u << member);
        } else {
            listed |= (u8)(1u << member);
        }
        memset(party_window_order, NOBODY, sizeof party_window_order);
        for (u8 i = 0; i < MEMBERS; i++) {
            if ((listed & 1u << i) != 0) {
                party_window_order[line++] = i;
            }
        }
    }
    for (u8 row = 0; row < WINDOW_TEXT_ROWS; row++) {
        for (u8 i = 0; i < COUNT(drawn_party_names[row]); i++) {
            drawn_party_names[row][i] = blank;
        }
    }
}

/*
 * @routine C2:BAE2 BattleGfxSceneShowCharacter
 * WHAT IT DOES: Asks for a character to be shown in the battle or to be taken away. Who goes also leaves the line for
 * the command menu.
 */
void BattleGfxSceneShowCharacter(u8 character, bool goes)
{
    u8 member = BattleGfxFindSceneCharacter(character);

    if (member == NOBODY) {
        return;
    }
    if (goes) {
        battlers_going |= battler_bit(member);
        menu_queue_place[member] = NOT_QUEUED;
    } else {
        battlers_coming |= battler_bit(member);
    }
}
