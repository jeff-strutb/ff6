/* The page on which a spell's target in the party is chosen: its windows, the spell and its cost. */
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"

/*
 * @routine C3:5807 MenuPortraitAskAway
 * WHAT IT DOES: Asks the portrait beside a list to go.
 */
void MenuPortraitAskAway(void)
{
    menu_portrait_tasks[0]->ends = true;
}

/*
 * @routine C3:5812 MenuCastDraw
 * @routine C3:584B MenuCastSpell
 * WHAT IT DOES: Draws the page for casting a spell on the party: three windows, the members, the spell's name and what
 * it costs.
 */
void MenuCastDraw(void)
{
    enum { MEMBERS_ACROSS = -64 };
    BuiltText name = { .length = 0 };
    u8 spell = MenuSpellChosen();

    MenuClearMap(LAYER_2, SCREEN_FIRST);
    for (unsigned n = ITEMS_BOX_CAST; n < ITEMS_BOX_SKILLS; n++) {
        MenuWindow(&menu_items_boxes[n]);
    }
    MenuClearMap(LAYER_1, SCREEN_RIGHT);
    picture.layer[LAYER_1].scroll_x = MEMBERS_ACROSS;
    menu_shows.one_column = true;
    MenuMembersDrawClean();
    MenuTextList(&menu_items_texts, ITEMS_TEXT_MP_NEEDED, VER(2, 1), LETTERS_WHITE);
    MenuBuildName(&name, spell_names[spell], sizeof spell_names[spell]);
    MenuBuiltText(MENU_PLACE(LAYER_3, VER(2, 3), VER(3, 2)), name.letters, LETTERS_WHITE);
    MenuNumber(MENU_PLACE(LAYER_3, VER(3, 5), VER(7, 8)), MenuAttackCost(spell), 2, LETTERS_WHITE);
}
