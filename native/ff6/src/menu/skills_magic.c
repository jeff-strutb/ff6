/* The spell list of the skills screen: its order, its lines, what a spell costs and who knows it. */
#include "battle/battle_rules.h"
#include "data/battle_rules_tables.h"
#include "data/bonus_tables.h"
#include "data/btlgfx_targets_tables.h"
#include "menu/menu_items.h"
#include <string.h>

enum { MAP_ROWS = 32, GOGO = 12, LEARNING_COLOUR = 3 };
enum { LETTER_PER_CENT = 0xCD, LETTER_DOTS = 0xC7 };
enum { SPELL_X_ZONE = 0x12, SPELL_IMP = 0x23, SPELL_WARP = 0x2A };

bool menu_spell_costs;
bool menu_spell_castable[LIST_PLACES];

/*
 * @routine C3:4F61 MenuMagicListKind
 * WHAT IT DOES: Puts the spells of one kind into the list, from a place on; tells the place behind them.
 * HOW: The Japanese version, with three spells to a line, leaves a line free behind each kind.
 */
static unsigned list_kind(u8 first, unsigned place)
{
    enum { ATTACK = 0, EFFECT = 24, HEALING = 45 };     /* the first of each */
    u8 end = first == ATTACK ? EFFECT : first == HEALING ? OLD_SPELLS : HEALING;

    for (u8 spell = first; spell < end; spell++) {
        menu_list_entries[place++] = spell;
    }
    return place + VER(0, 3);
}

/*
 * @routine C3:4F1C MenuMagicList
 * WHAT IT DOES: Lists the spells in the order the player has chosen for the three kinds of magic, and the new ones
 * behind them all.
 */
void MenuMagicList(void)
{
    const u8 *first = magic_orders[game.settings.magic_order];
    unsigned place = 0;

    memset(menu_list_entries, NOTHING, sizeof menu_list_entries);
    while (*first != NOTHING) {
        place = list_kind(*first++, place);
    }
    for (u8 spell = OLD_SPELLS; spell < SPELLS; spell++) {
        menu_list_entries[place++] = spell;
    }
}

/*
 * @routine C3:50AE MenuCharacterSpell
 * WHAT IT DOES: Tells how far a character has learned a spell; those past the twelve who can learn know nothing.
 */
static u8 character_spell(u8 character, u8 spell)
{
    return character < MAGIC_USERS ? game.spells[character][spell] : 0;
}

/*
 * @routine C3:50C5 MenuPartyKnowsSpell
 * WHAT IT DOES: Tells if somebody else in the party knows a spell in full: SPELL_LEARNT, or 0.
 */
static u8 others_know(u8 spell)
{
    for (u8 member = 0; member < MENU_MEMBERS; member++) {
        const Character *character = menu_party[member].character;

        if (member != menu_chosen_number && character != NULL
            && character_spell(character->number, spell) == SPELL_LEARNT) {
            return SPELL_LEARNT;
        }
    }
    return 0;
}

/*
 * @routine C3:50A2 MenuSpellProgress
 * WHAT IT DOES: Tells how far the member on view has learned a spell. Gogo, who learns nothing himself, knows what the
 * others in the party know.
 */
u8 MenuSpellProgress(u8 spell)
{
    u8 who = menu_party[menu_chosen_number].character->number;

    return who == GOGO ? others_know(spell) : character_spell(who, spell);
}

/*
 * @routine C3:510D MenuAttackCost
 * WHAT IT DOES: Tells how many magic points an attack costs the member on view.
 * HOW: One lore costs a point for each half hour of play. Then what he wears counts: everything for one point, or for
 * half, rounded up.
 */
u8 MenuAttackCost(u16 attack)
{
    enum { LORE_BY_PLAY_TIME = 0x99, COSTS_ONE = 0x40, COSTS_HALF = 0x20 };
    u8 cost = attack_records[attack].mp_cost;

    if (attack == LORE_BY_PLAY_TIME) {
        cost = game.hours * 2 + (game.minutes >= 30);
    }
    if (worn.effects_magic & COSTS_ONE) {
        return 1;
    }
    if (worn.effects_magic & COSTS_HALF) {
        return (cost + 1) / 2;
    }
    return cost;
}

/*
 * @routine C3:514D MenuSpellUsable
 * WHAT IT DOES: Finds out if a spell can be cast from the menu now.
 * HOW: X-Zone and Warp need a place that one may leave so. An imp can cast Imp only. The cost must not be above his
 * magic points.
 */
static bool castable(u8 spell)
{
    const Character *caster = menu_party[menu_chosen_number].character;

    if ((spell == SPELL_WARP && !(menu_request.operand & MENU_MAY_WARP))
        || (spell == SPELL_X_ZONE && !(menu_request.operand & MENU_MAY_X_ZONE))) {
        return false;
    }
    if (!(attack_records[attack_of_spell(spell)].flags_2 & ATTACK_IN_MENU)) {
        return false;
    }
    if ((caster->states & STATE_IMP) && spell != SPELL_IMP) {
        return false;
    }
    return MenuAttackCost(attack_of_spell(spell)) <= caster->mp;
}

/*
 * @routine C3:4FC4 MenuMagicEntry
 * @routine C3:51B9 MenuSpellRefused
 * WHAT IT DOES: Writes one spell of the list with its cost, or with how far it is learned.
 * HOW: The player switches between the two. With the cost only learned spells are shown; with the progress, all that
 * are begun. Learned ones are white if they can be cast now and grey if not. An entry not shown is taken out of the
 * list and blanked.
 */
static void draw_entry(u8 entry, u8 column, u8 row)
{
    const int ENTRY_LETTERS = VER(11, 8);
    const int PROGRESS_LETTERS = VER(4, 3);
    BuiltText text = { .length = 0 };
    u8 spell = menu_list_entries[entry], colour = LETTERS_1_GREY;
    u8 progress = spell == NOTHING ? 0 : MenuSpellProgress(spell);

    menu_spell_castable[entry] = false;
    if (progress == 0 || (menu_spell_costs && progress != SPELL_LEARNT)) {
        menu_list_entries[entry] = NOTHING;
        MenuBuildBlanks(&text, ENTRY_LETTERS);
    } else {
        MenuBuildName(&text, spell_names[spell], SPELL_NAME_LETTERS);
        if (progress == SPELL_LEARNT) {
            menu_spell_castable[entry] = castable(spell);
            colour = menu_spell_castable[entry] ? LETTERS_WHITE : LETTERS_1_GREY;
            if (menu_spell_costs) {
                MenuBuildBlanks(&text, 1);
                MenuBuildNumber(&text, MenuAttackCost(attack_of_spell(spell)), 2);
                MenuBuildBlanks(&text, VER(1, 0));
            } else {
                MenuBuildBlanks(&text, PROGRESS_LETTERS);
            }
        } else {
            colour = LEARNING_COLOUR;
            if (!JP) {
                MenuBuildLetter(&text, LETTER_DOTS);
            }
            MenuBuildNumber(&text, progress, 2);
            MenuBuildLetter(&text, LETTER_PER_CENT);
        }
    }
    MenuBuiltText(MENU_PLACE(LAYER_1, column, row + VER(1, 0)), text.letters, colour);
}

/*
 * @routine C3:4F9E MenuMagicLine
 * WHAT IT DOES: Writes one line of the spell list: two spells, Japanese three.
 */
void MenuMagicLine(u16 entry, u8 row)
{
    const u8 COLUMNS[] = { 3, VER(16, 12), 21 };

    for (unsigned n = 0; n < VER(2, 3); n++) {
        draw_entry((u8)(entry + n), COLUMNS[n], row);
    }
}

/*
 * @routine C3:4F87 MenuMagicLines
 * WHAT IT DOES: Writes the lines of the spell list that are on the screen: eight, Japanese nine.
 */
void MenuMagicLines(void)
{
    MenuListRow at = MenuListFirstRow();

    for (unsigned n = 0; n < VER(8, 9); n++) {
        MenuMagicLine(at.entry, at.row);
        at.entry += VER(2, 3);
        at.row = (at.row + 2) % MAP_ROWS;
    }
}

/*
 * @routine C3:51C6 MenuMagicCostNow
 * WHAT IT DOES: Writes beside the heading what the spell under the hand costs; blanks for an empty place.
 */
void MenuMagicCostNow(void)
{
    enum { COST_LETTERS = 2 };
    BuiltText text = { .length = 0 };
    u8 spell = MenuChosenEntry();

    if (spell == NOTHING) {
        MenuBuildBlanks(&text, COST_LETTERS);
    } else {
        MenuBuildNumber(&text, MenuAttackCost(attack_of_spell(spell)), COST_LETTERS);
    }
    MenuBuiltText(MENU_PLACE(LAYER_3, VER(59, 37), VER(5, 2)), text.letters, LETTERS_WHITE);
}
