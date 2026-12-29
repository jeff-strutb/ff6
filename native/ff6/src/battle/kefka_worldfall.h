/* kefka_worldfall.h: the battles of The Day the World Fell (tools/convert/kefka_worldfall.py). Elsewhere all of these
   answer no or do nothing. */
#ifndef FF6_KEFKA_WORLDFALL_H
#define FF6_KEFKA_WORLDFALL_H

#include "battle/battle.h"

bool BattleWithGoddess(void);           /* one of the three Statues, from whom he draws */
u8 BattleHisWord(void);                 /* the attack he learned last, which has the place of his Stab; NOTHING if none */
bool BattleWordTooDear(u8 member);      /* he has not the magic points for it */
void BattleWreckageMenu(u8 member);     /* his menu has been made: Draw and the word get their places */
void BattleCommandDraw(u8 battler);
void BattleCommandHisWord(u8 battler);

void BattleGoddessBlow(u8 attacker, u8 target);         /* before the damage counts */
bool BattleGoddessCharms(void);         /* somebody is charmed: whether it is he, by her, which is no lasting tie */
void BattleCharmedKefkaActs(void);      /* nobody is acting: if he is charmed he cures her */
u8 BattleDoomsCount(void);              /* how long he has with Doom; 0 for the usual */
u16 BattleLeastInWreckage(u8 target);   /* as BattleLeastPoints (kefkas_side.h) */

#endif
