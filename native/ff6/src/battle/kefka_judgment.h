/* kefka_judgment.h: the battles of Kefka's last chapter (tools/convert/kefka_judgment.py). The player has the monsters
   there, and his own party of the saved game comes up against them and fights by itself. Elsewhere all of these answer
   no or do nothing. */
#ifndef FF6_KEFKA_JUDGMENT_H
#define FF6_KEFKA_JUDGMENT_H

#include "battle/battle.h"
#include "battle/battle_commands.h"

/* ---- the party, between the battles ---- */

/* What the event command 0xFF asks for (src/field/kefka_events.c). */
enum { JUDGMENT_PARTY_TAKE = 0x40, JUDGMENT_PARTY_RESTS, JUDGMENT_PARTY_COMES };
void judgment_party_take(void);         /* who won the saved game, with all they have */
void judgment_party_rests(void);        /* the fallen are up again, just so. What the others have lost stays lost */
/* The party of a character on the map and his place in it, 0 for none: of all who came, or of the party 1 to 3 alone,
   which then is the first. */
u8 judgment_party_of(u8 record, unsigned which, u8 *slot);

/* ---- who fights ---- */

bool BattleIsJudgment(void);
bool BattleJudgmentBegins(void);        /* a battle or stage begins; true for the first stage of the last one */
bool BattleIsLastStage(u8 stage);       /* of the last battle, from 1 */
u8 BattleJudgmentFighter(int place);    /* the character in a place of the party, NOBODY for none */
u16 BattleJudgmentPoints(u16 most);     /* the hit points of a monster, by how strong the party is */

/* ---- the player's side ---- */

/* The menus are kept by members. The player's monsters have those of the first members, by their order. */
u8 BattleMenuOf(u8 battler);            /* NOBODY: he has no menu */
u8 BattleOfMenu(u8 member);             /* whose menu it is; a member's own, but here */
void BattleMenuMakeReady(u8 battler);   /* what a monster of his can do now */
bool BattleMenuTaken(const MenuChoice *choice, u8 battler);     /* chosen for a monster; false: for a member */
const u8 *BattleNameOfAttack(u8 attack);        /* what it is called in the menu of his monster; NULL: as always */
bool BattleMenuHasMagic(u8 line);       /* the line of the open menu that leads to the list of his spells */
const SpellListEntry *BattleSpellsShown(u8 member);             /* the list that a member's menu shows */

/* Beside the names of his monsters stands what they have left, on a line of its own where there is room. */
typedef struct PointsLine { u16 monster, points; bool name, numbers; } PointsLine;
bool BattlePointsOfLine(u8 line, PointsLine *own);      /* false: the window has its usual lines */
bool BattlePointsStale(void);           /* the points have changed since they were shown */
void BattlePointsShown(void);

/* ---- the party's side ---- */

void BattleHeroActs(u8 member);         /* his gauge is full: raises, heals or attacks */
bool BattleHeroesRise(void);            /* nobody stands: they get up again. True if there is something to show */
bool BattleJudgmentGoesUp(void);        /* and with that this stage of the last battle is over */
bool BattleJudgmentNextStage(void);     /* takes the next one, if there is one */
u16 BattleResolve(u8 target, u16 damage);       /* each time they get up they strike harder and stand more */
void BattleJudgmentRound(void);         /* once in each round of the battle */

#endif
