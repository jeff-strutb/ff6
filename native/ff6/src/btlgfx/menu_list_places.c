/* menu_list_places.c: which entry of a battle menu's list the cursor of the open menu's member is on. */
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_menus.h"

/* An entry's number in a list that shows `columns` of them in a line. */
static u8 entry_number(const ListCursor *cursor, u8 columns)
{
    return (u8)((cursor->top + cursor->row) * columns + cursor->column);
}

/*
 * @routine C1:8298 BattleGfxEsperBarred
 * WHAT IT DOES: Finds the member's esper. It cannot be called when it is barred, which it is too
 * when there is none.
 */
const SpellListEntry *BattleGfxEsperOfMember(void)
{
    return &BattleSpellsShown(open_menu_member)[SPELL_LIST_SUMMON];
}

/*
 * @routine C1:83F4 BattleGfxPlaceOfLore
 * WHAT IT DOES: Finds the lore the cursor is on: one in a line, two in Japanese.
 */
const SpellListEntry *BattleGfxPlaceOfLore(void)
{
    u8 number = entry_number(&menu_cursors[open_menu_member].lores, VER(1, 2));

    return &BattleSpellsShown(open_menu_member)[SPELL_LIST_LORES + number];
}

/*
 * @routine C1:8411 BattleGfxPlaceOfSpell
 * WHAT IT DOES: Finds the spell the cursor is on: two in a line, three in Japanese.
 */
const SpellListEntry *BattleGfxPlaceOfSpell(void)
{
    u8 number = entry_number(&menu_cursors[open_menu_member].spells, VER(2, 3));

    return &BattleSpellsShown(open_menu_member)[SPELL_LIST_SPELLS + number];
}

/*
 * @routine C1:8435 BattleGfxPlaceOfRage
 * WHAT IT DOES: Finds the rage the cursor is on, two in a line.
 */
u8 BattleGfxPlaceOfRage(void)
{
    return entry_number(&menu_cursors[open_menu_member].rages, 2);
}

/*
 * @routine C1:8451 BattleGfxPlaceOfThrow
 * WHAT IT DOES: Finds the thing to throw the cursor is on: one in a line, two in the Japanese
 * version.
 */
const PickedItem *BattleGfxPlaceOfThrow(void)
{
    return &picked_items[entry_number(&menu_cursors[open_menu_member].throwing, VER(1, 2))];
}

/*
 * @routine C1:846D BattleGfxPlaceOfTool
 * WHAT IT DOES: Finds the tool the cursor is on, two in a line.
 */
const PickedItem *BattleGfxPlaceOfTool(void)
{
    return &picked_items[entry_number(&menu_cursors[open_menu_member].tools, 2)];
}

/*
 * @routine C1:848E BattleGfxPlaceOfMagitek
 * WHAT IT DOES: Finds the Magitek attack the cursor is on, two in a line.
 */
u8 BattleGfxPlaceOfMagitek(void)
{
    return entry_number(&menu_cursors[open_menu_member].magitek, 2);
}

/*
 * @routine C1:849B BattleGfxPlaceOfDance
 * WHAT IT DOES: Finds the dance the cursor is on, two in a line.
 */
u8 BattleGfxPlaceOfDance(void)
{
    return entry_number(&menu_cursors[open_menu_member].dances, 2);
}
