/* item_spell_lists.c: the lists a battle's menus work from: the items at hand, and the spells and lores. */
#include "battle/battle_commands.h"
#include "battle/battle_flow.h"
#include "battle/battle_rules.h"
#include "battle/kefkas_pupil.h"
#include "data/menu_items_tables.h"

SpellListEntry member_spell_lists[MEMBERS][SPELL_LIST_ENTRIES];
u8 member_esper[MEMBERS];
u8 member_spells_known[MEMBERS];
BattleItem item_described;
u8 spell_place[ATTACKS];
u8 lores_known_count;
u8 tools_owned;

enum { FIRST_LORE = 0x8B };             /* the attack that is the first lore */

/*
 * @routine C2:54DC BattleItemDescribe
 * WHAT IT DOES: Describes an item for the battle's list: which it is, what can be done with it, how it is aimed and who
 * cannot hold it.
 */
void BattleItemDescribe(u16 item)
{
    const ItemRecord *record = &item_records[item];

    item_described.item = item;
    item_described.flags = BATTLE_ITEM_NOT_USED;
    item_described.aim = 0;
    item_described.cannot_hold = NOTHING;
    if (item == NOTHING) {
        return;
    }
    item_described.aim = record->aim;
    item_described.flags = record->used_in_battle ? 0 : BATTLE_ITEM_NOT_USED;
    if (record->thrown) {
        item_described.flags |= BATTLE_ITEM_THROWN;
    }
    switch (record->kind) {
    case ITEM_TOOL:
        item_described.flags |= BATTLE_ITEM_TOOL;
        return;
    case ITEM_BODY_ARMOUR:
    case ITEM_HELMET:
    case ITEM_RELIC:
        return;
    case ITEM_WEAPON:
        item_described.flags |= BATTLE_ITEM_WEAPON;
        break;
    case ITEM_SHIELD:
        item_described.flags |= BATTLE_ITEM_SHIELD;
        break;
    default:
        break;
    }
    item_described.cannot_hold = 0;
    for (int member = 0; member < MEMBERS; member++) {
        if (!(record->wearers & battlers[member].wearer_bit)) {
            item_described.cannot_hold |= (u8)(1 << member);
        }
    }
}

/*
 * @routine C2:54CD BattleItemListAdd
 * WHAT IT DOES: Puts one item into a place of the battle's lists.
 */
static void BattleItemListAdd(BattleItem *place, u16 item, u8 count)
{
    BattleItemDescribe(item);
    item_described.count = count;
    *place = item_described;
}

/*
 * @routine C2:546E BattleItemListBuild
 * WHAT IT DOES: Makes the battle's lists of items, the bag and what the members hold in either hand, and notes which of
 * the eight tools the party has.
 */
void BattleItemListBuild(void)
{
    enum { FIRST_TOOL = 0xA3, TOOLS = 8 };

    for (int hand = 0; hand < HANDS; hand++) {
        for (int member = 0; member < MEMBERS; member++) {
            bool empty = battlers[member].character == NOBODY;

            BattleItemListAdd(&hand_items[hand][member],
                              empty ? NOTHING : member_character((u8)member)->gear[GEAR_RIGHT_HAND + hand], 1);
        }
    }
    tools_owned = 0;
    for (int place = 0; place < BAG_PLACES; place++) {
        u16 item = game.bag_items[place];

        BattleItemListAdd(&battle_items[place], item, game.bag_counts[place]);
        if (item >= FIRST_TOOL && item < FIRST_TOOL + TOOLS) {
            tools_owned |= (u8)(1 << (item - FIRST_TOOL));
        }
    }
}

/* Whether anybody in the party who chooses for himself has learnt a spell. */
static bool party_knows(u8 spell)
{
    for (int member = 0; member < MEMBERS; member++) {
        const u8 *spells = BattleSpellsOf(battlers[member].character);

        if (spells != NULL && spells[spell] == SPELL_LEARNT && !BattleIsPupil((u8)member)) {
            return true;
        }
    }
    return false;
}

/* The spells in the order the player has set: whole schools change places, but the new ones always come last. A spell
   that nobody knows leaves its place empty. */
static void spells_in_order(u8 order[SPELL_PLACES])
{
    const SpellOrderMoves *moves = &spell_order_moves[game.settings.magic_order];

    for (int place = 0; place < SPELL_PLACES; place++) {
        order[place] = NOTHING;
    }
    for (int spell = 0; spell < SPELLS; spell++) {
        if (party_knows((u8)spell)) {
            int move = spell >= OLD_SPELLS ? 0 : spell < SPELLS_EFFECT_FIRST ? moves->attack
                     : spell < SPELLS_HEALING_FIRST ? moves->effect : moves->healing;

            order[spell + move] = (u8)spell;
        }
    }
}

/* The list shows three spells to a row. A row falls away only when all of it is empty. */
static void close_up_rows(u8 order[SPELL_PLACES])
{
    enum { ROW = 3 };
    int filled = 0;

    for (int from = 0; from < SPELL_PLACES; from += ROW) {
        if (order[from] == NOTHING && order[from + 1] == NOTHING && order[from + 2] == NOTHING) {
            continue;
        }
        for (int i = 0; i < ROW; i++) {
            u8 spell = order[from + i];

            order[from + i] = NOTHING;
            order[filled + i] = spell;
        }
        filled += ROW;
    }
}

/* Puts a spell or a lore into its place of all four lists. */
static void list_attack(u16 number, u8 place, u8 spell, SpellCost cost)
{
    SpellListEntry entry = { .spell = spell, .barred = true, .aim = cost.aim, .cost = cost.mp_cost };

    spell_place[number] = place;
    for (int member = 0; member < MEMBERS; member++) {
        member_spell_lists[member][place] = entry;
    }
}

/*
 * @routine C2:5551 BattleSpellListsSetUp
 * WHAT IT DOES: Lays out the spell lists of the battle, alike for all members: every spell that anybody in the party
 * knows, in the order the player has set, then the lores that are known. BattleSpellListBuild then fits each to its
 * member.
 * HOW: One lore costs twice the hours played, and one point more past the half hour.
 */
void BattleSpellListsSetUp(void)
{
    enum { LORE_BY_CLOCK = 14 };
    u8 order[SPELL_PLACES];

    for (u16 number = 0; number < ATTACKS; number++) {
        spell_place[number] = esper_of_attack(number) != NOTHING ? SPELL_LIST_SUMMON : NOTHING;
    }
    spells_in_order(order);
    close_up_rows(order);
    for (int place = 0; place < SPELL_PLACES; place++) {
        if (order[place] != NOTHING) {
            u16 number = attack_of_spell(order[place]);

            list_attack(number, (u8)(SPELL_LIST_SPELLS + place), order[place], BattleSpellAimAndCost(number));
        }
    }

    lores_known_count = 0;
    for (int lore = 0; lore < LORES; lore++) {
        SpellCost cost = BattleSpellAimAndCost((u8)(FIRST_LORE + lore));

        if (!bit_get(game.lores, (unsigned)lore)) {
            continue;
        }
        lores_known_count++;
        if (lore == LORE_BY_CLOCK) {
            cost.mp_cost = (u8)(game.hours * 2 + (game.minutes >= 30 ? 1 : 0));
        }
        list_attack((u8)(FIRST_LORE + lore), (u8)(SPELL_LIST_LORES + lore), (u8)lore, cost);
    }
}
