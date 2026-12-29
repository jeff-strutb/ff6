/* kefka_statues.h: Kefka and the Emperor before the three Statues. Elsewhere all of these answer no or do nothing. */
#ifndef FF6_KEFKA_STATUES_H
#define FF6_KEFKA_STATUES_H

#include "battle/battle.h"

bool BattleWithEmperor(void);
void BattleEmperorsMenu(u8 member);             /* his menu is made: it has one command, by how far they are */
bool BattleEmperorSpeaks(u8 battler);           /* the first words are not over: his gauge rests */
bool BattleGaugeAtOnce(u8 battler);             /* after that it is full as soon as it runs */
bool BattleEmperorsAct(u8 command, u8 battler); /* a command is carried out here and not where all others are */
u8 BattleCommandNameOf(u8 command);             /* by which name in command_names the menu has it */

#endif
