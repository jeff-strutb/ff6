/* kefka_figaro.h: the battles before Figaro Castle: with its guards by night, and the one in the desert, from the Armors'
   side (tools/convert/kefka_figaro_battles.py). */
#ifndef FF6_KEFKA_FIGARO_H
#define FF6_KEFKA_FIGARO_H

#include "battle/battle.h"

enum { CHARACTER_IN_ARMOR = 0x20 };     /* the soldier who is played: his figures are Wedge's */

bool BattleOfTheArmors(void);

/* One with the guards while nothing burns yet: the desert lies in the dark, as on the map. */
bool BattleInFigarosNight(void);

/* Terra casts Fire: the battle is as good as over, and the one who is played no longer falls. */
bool BattleTerraCastsFire(void);

/* The heroes, for the list of enemies; false in any other battle. */
bool BattleListTheHeroes(void (*list)(u16 monster));

#endif
