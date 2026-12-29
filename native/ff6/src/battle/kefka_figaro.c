/* kefka_figaro.c: Figaro's battles: which of them are in the dark, and the two suits of Armor against Locke, Edgar and
 * Terra, with the player in one of them.
 *
 * The last is a battle from Kefka's side (kefkas_side.c), but he is not in it. The one who has the menu is a soldier
 * among the enemies. He himself is not drawn: a monster's picture stands where he does, for the party's own drawing of
 * the armour would put all four into one. That picture cannot be aimed at; what strikes him is shown at the same place.
 * Nobody falls before Terra casts Fire but he, and then the battle is lost. Her Fire itself loses it no more.
 */
#include "battle/battle_flow.h"
#include "battle/kefka_figaro.h"
#include "system/game.h"

/* tools/convert/kefka_slots.py: battles of the chapter, and two of its event flags */
enum { AT_THE_SIDE = 723, AT_THE_LIBRARY, AT_THE_GATE, THE_ARMORS };
enum { WEST_BURNS = 0x4CC, EAST_BURNS };
enum { LOCKE = 491, EDGAR, TERRA };     /* no monsters: their scripts, and their names in the list */

bool BattleOfTheArmors(void)
{
    return battle_request.formation == THE_ARMORS;
}

bool BattleInFigarosNight(void)
{
    return (battle_request.formation == AT_THE_SIDE || battle_request.formation == AT_THE_LIBRARY)
        && !event_flag(WEST_BURNS) && !event_flag(EAST_BURNS);
}

/* Her script notes it before she casts (kefka_figaro_battles.py). */
bool BattleTerraCastsFire(void)
{
    enum { HER_FIRE = 1 << 4 };

    return BattleOfTheArmors() && (script_variables[0] & HER_FIRE);
}

bool BattleListTheHeroes(void (*list)(u16 monster))
{
    if (!BattleOfTheArmors()) {
        return false;
    }
    list(LOCKE);
    list(EDGAR);
    list(TERRA);
    return true;
}
