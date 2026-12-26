/* kefkas_pupil.h: the battles in which Terra copies Kefka. Elsewhere all of these answer no or do nothing. */
#ifndef FF6_KEFKAS_PUPIL_H
#define FF6_KEFKAS_PUPIL_H

#include "battle/battle.h"

bool BattleIsPupil(u8 battler);         /* he is the one who copies, and gets no menu */
bool BattlePupilWaits(u8 battler);      /* the same, and she has nothing to do by herself: her full gauge rests */
void BattlePupilCures(u8 pupil);        /* her gauge is full and Kefka is low: Cure on both */
void BattlePupilFollows(u8 battler);    /* somebody's turn is done: if it was Kefka's she does the same */
bool BattleArenaLost(void);             /* one of the two has fallen */
bool BattleArenaGoesOn(void);           /* nobody is left to fight: the next enemies come in, if there are more */

void BattleNextFormation(u16 formation);        /* other enemies take the place of the fallen, in any battle */

#endif
