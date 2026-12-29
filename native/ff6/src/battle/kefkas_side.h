/* kefkas_side.h: the battles of the original that Kefka is played in, from his side, and those between them
   (tools/convert/kefka_battles.py). Elsewhere all of these answer no or do nothing. */
#ifndef FF6_KEFKAS_SIDE_H
#define FF6_KEFKAS_SIDE_H

#include "battle/battle.h"

bool BattleFromKefkasSide(void);        /* he stands among the enemies and is the one who gets the menu */
bool BattleIsPlayed(u8 character);      /* who that is: Kefka himself, or his soldier in the Armor (kefka_figaro.h) */
bool BattleOneAgainstKefka(void);       /* and there is only one on the other side: Shadow, or Sabin */
bool BattleKefkaUnseen(void);           /* and only the player can see him: his shadow stands in front of him */
bool BattleShadowIsDown(void);          /* the shadow is */
bool BattleWithEspers(void);            /* they fly in, one after the other, and past him when they have had enough */

/* The least points somebody is left with, however hard he is struck; 0 for whoever may fall. */
u16 BattleLeastPoints(u8 target);
bool BattleRunsFromSabin(void);         /* the battle with him, the only one with a member as an enemy that can be run from */
bool BattleMemberRuns(u8 member);       /* whether he is of the side that runs when the player has it run */
bool BattleWardsOffAll(u8 target);      /* Sabin at the camp: Kefka cannot touch him, and has to run */
bool BattleKefkaMayFall(void);          /* only the scripted loss against Bahamut advances the story */
bool BattleEspersGoOn(void);            /* nobody is left to fight: the next one comes, if there is one more */

/* Who is listed as his enemies: `list` is called for each. False if the list is to be made as always. */
bool BattleListKefkasFoes(void (*list)(u16 monster));

#endif
