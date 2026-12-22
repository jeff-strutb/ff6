/* The line at the top of a list that explains what the hand is on. */
#include "menu/menu_items.h"

/*
 * @routine C3:56DF MenuExplainEsper
 * @routine C3:56E5 MenuExplainSpell
 * @routine C3:56EB MenuExplainLore
 * @routine C3:5700 MenuExplainSwordTech
 * @routine C3:5715 MenuExplainBlitz
 * @routine C3:572A MenuExplainListed
 * WHAT IT DOES: Explains the esper, spell, lore, sword skill or blitz under the hand: `texts` are those of its kind.
 */
void MenuExplainListed(const BlockSet *texts)
{
    MenuExplain(texts, MenuChosenEntry());
}
