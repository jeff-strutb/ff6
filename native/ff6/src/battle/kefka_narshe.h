/* kefka_narshe.h: the battles of Narshe from below (tools/convert/kefka_narshe.py): those of Kefka's three columns with
   the heroes on their way down, and his own. In all of them the heroes stand on the right and go by scripts. */
#ifndef FF6_KEFKA_NARSHE_H
#define FF6_KEFKA_NARSHE_H

#include "battle/battle_rules.h"
#include "battle/battle_script.h"

enum { FIRST_OF_COLUMNS = 735, LAST_OF_COLUMNS = 743, WITH_CELES = 744 };

/* Two of his soldiers, who have the menu. */
static inline bool BattleOfNarsheColumn(void)
{
    return battle_request.formation >= FIRST_OF_COLUMNS && battle_request.formation <= LAST_OF_COLUMNS;
}

/* He fights Celes, Cyan and Terra himself, and goes when he has had enough. */
static inline bool BattleWithCeles(void)
{
    return battle_request.formation == WITH_CELES;
}

static inline bool BattleAtNarshe(void)
{
    return BattleOfNarsheColumn() || BattleWithCeles();
}

/* His soldiers go on with what their last battle left them. */
static inline bool BattleNarsheKeepsPoints(u8 member)
{
    return BattleOfNarsheColumn() && (party_as_enemies & battler_bit(member)) != 0;
}

/* A spell was caught by her sword. If it was his, her script has something said of it. */
void BattleNarsheSpellCaught(u8 attacker);

/* The heroes who do nothing more in a battle at Narshe: set of members. */
u8 BattleNarsheOnTheirKnees(void);

/* Who is listed as the enemies, as BattleListKefkasFoes. */
bool BattleListNarshesHeroes(void (*list)(u16 monster));

#endif
