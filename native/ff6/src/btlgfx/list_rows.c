/* list_rows.c: the rows of the battle's lists: items, hands, tools, magic, lores, rages, dances, Magitek. */
#include "battle/kefka_judgment.h"
#include "battle/kefka_figaro.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_party_tables.h"
#include "btlgfx/btlgfx_windows.h"

/* A row's letters and codes, with numbers and colours to be put in. */
typedef struct RowText { u16 codes[ROW_CODES]; } RowText;

/* Where they go. A row of two names has them at the same places in all lists but the lores'. */
enum { FIRST_LOOK = 3, FIRST_NAME = 5, SECOND_NAME = 11 };

/* An item with its count; the Japanese rows have a second one. */
typedef struct ItemPlaces { u8 look, name, colon, count; } ItemPlaces;
static const ItemPlaces first_item = { 3, 5, 6, 8 };
static const ItemPlaces second_item = { 12, 14, 15, 17 };
enum { ITEM_KIND = 12 };                /* in the English rows, where the second item would be */

static RowText row_from(const u8 *text)
{
    RowText row;

    for (u8 i = 0; i < ROW_CODES; i++) {
        row.codes[i] = text[i];
    }
    return row;
}

/*
 * @routine C1:4E04 BattleGfxAimRow
 * WHAT IT DOES: Draws the finished text into list_row.
 */
static void draw_row(const RowText *row)
{
    BattleGfxRowTextWrite(row->codes, &list_row.cells[0][0], LIST_ROW_CELLS, ROW_WHITE);
}

/* An item and its count. An empty place, or a count of 0, shows no count. */
static void put_item(RowText *row, const ItemPlaces *at, u16 item, u8 count)
{
    enum { BLANK = 0xFF };

    row->codes[at->name] = item;
    if (item != NOTHING && count != 0) {
        row->codes[at->count] = count;
    } else {
        row->codes[at->count] = 0;
        row->codes[at->colon] = BLANK;
    }
}

/*
 * @routine C1:4B70 BattleGfxHandItemColor
 * WHAT IT DOES: While one item is picked out for a member's hands: the colours of an item of the
 * list, which say whether it could change places with that one.
 * HOW: Gray for what the member cannot take. Empty places are always allowed. With the item of the
 * other hand it has to be a weapon and a shield; a member who may have two weapons only cannot
 * have two shields.
 */
static u8 BattleGfxHandItemColor(const BattleItem *item)
{
    enum { BOTH = BATTLE_ITEM_WEAPON | BATTLE_ITEM_SHIELD };
    bool fits;

    if (item->cannot_hold & (1 << open_menu_member)) {
        return ROW_GRAY;
    }
    if (held_item.other_item == NOTHING || item->item == NOTHING) {
        return ROW_MARKED;
    }
    if (two_weapons_allowed[open_menu_member]) {
        fits = !(item->flags & held_item.other_flags & BATTLE_ITEM_SHIELD);
    } else {
        fits = ((item->flags | held_item.other_flags) & BOTH) == BOTH;
    }
    return fits ? ROW_MARKED : ROW_GRAY;
}

/*
 * @routine C1:4BB7 BattleGfxDrawHandsRow
 * WHAT IT DOES: Draws the names of what the member with the open menu has in his hands.
 */
void BattleGfxDrawHandsRow(void)
{
    RowText row = row_from(item_pair_row_text);
    u16 right = hand_items[0][open_menu_member].item;
    u16 left = hand_items[1][open_menu_member].item;

    if (JP) {
        put_item(&row, &first_item, right, 0);
        put_item(&row, &second_item, left, 0);
    } else {
        row.codes[FIRST_NAME] = right;
        row.codes[SECOND_NAME] = left;
    }
    draw_row(&row);
}

/*
 * @routine C1:4BF4 BattleGfxDrawToolPairRow
 * WHAT IT DOES: Draws a line of the picked out items with two names; the Japanese version has
 * their counts too.
 */
void BattleGfxDrawToolPairRow(u8 line)
{
    RowText row = row_from(item_pair_row_text);
    const PickedItem *items = &picked_items[2 * line];

    if (JP) {
        put_item(&row, &first_item, items[0].item, items[0].count);
        put_item(&row, &second_item, items[1].item, items[1].count);
    } else {
        row.codes[FIRST_NAME] = items[0].item;
        row.codes[SECOND_NAME] = items[1].item;
    }
    draw_row(&row);
}

/*
 * @routine C1:4C24 BattleGfxDrawCountedRow
 * WHAT IT DOES: Draws a line of the picked out items for Throw: one name, its count and its kind.
 * The Japanese version shows this list two to a row.
 */
void BattleGfxDrawThrowRow(u8 line)
{
    RowText row;

    if (JP) {
        BattleGfxDrawToolPairRow(line);
        return;
    }
    row = row_from(item_row_text);
    put_item(&row, &first_item, picked_items[line].item, picked_items[line].count);
    row.codes[ITEM_KIND] = picked_items[line].item;
    draw_row(&row);
}

/* An item of the bag in its colours: gray when it cannot be used, or by whether it goes with the picked out one. */
static void put_bag_item(RowText *row, const ItemPlaces *at, const BattleItem *item)
{
    put_item(row, at, item->item, item->count);
    if (held_item.shows_pairs) {
        row->codes[at->look] = BattleGfxHandItemColor(item);
    } else {
        row->codes[at->look] = BattleGfxGrayBit(item->flags & BATTLE_ITEM_NOT_USED);
    }
}

/*
 * @routine C1:4C68 BattleGfxDrawItemRow
 * WHAT IT DOES: Draws a line of the battle's item list: name, count and, in English, the
 * kind. The Japanese list has two items to a line.
 */
void BattleGfxDrawItemRow(u8 line)
{
    RowText row = row_from(item_row_text);

    if (JP) {
        put_bag_item(&row, &first_item, &battle_items[2 * line]);
        put_bag_item(&row, &second_item, &battle_items[2 * line + 1]);
    } else {
        put_bag_item(&row, &first_item, &battle_items[line]);
        row.codes[ITEM_KIND] = battle_items[line].item;
    }
    draw_row(&row);
}

/* A row of two names. */
static void draw_names(const u8 *text, u8 first, u8 second)
{
    RowText row = row_from(text);

    row.codes[FIRST_NAME] = first;
    row.codes[SECOND_NAME] = second;
    draw_row(&row);
}

/* A monster's name, or as many blanks for an empty place: monster 255 has a name too. */
static void put_rage(RowText *row, u8 name_at, u16 rage)
{
    enum { CODE_BLANKS = 0x05 };
    const int NAME_WIDTH = MONSTER_NAME_LETTERS + VER(1, 0);

    if (rage == NO_RAGE) {
        row->codes[name_at - 1] = CODE_BLANKS;          /* in place of the code for a monster's name */
        row->codes[name_at] = (u8)NAME_WIDTH;
    } else {
        row->codes[name_at] = (u8)rage;
    }
}

/*
 * @routine C1:4CDF BattleGfxDrawRageRow
 * WHAT IT DOES: Draws a line of the rage list, two monsters' names.
 */
void BattleGfxDrawRageRow(u8 line)
{
    RowText row = row_from(rage_row_text);

    put_rage(&row, FIRST_NAME, rage_list[2 * line]);
    put_rage(&row, SECOND_NAME, rage_list[2 * line + 1]);
    draw_row(&row);
}

/*
 * @routine C1:4D05 BattleGfxDrawDanceRow
 * WHAT IT DOES: Draws a line of the dance list, two names.
 */
void BattleGfxDrawDanceRow(u8 line)
{
    draw_names(dance_row_text, dance_list[2 * line], dance_list[2 * line + 1]);
}

/* What this member can do in Magitek armour: Terra has all eight, everybody else fewer. */
const u8 *magitek_attacks_of(u8 member)
{
    enum { TERRA = 0 };

    bool all = member_looks[member].picture == TERRA && !BattleOfTheArmors();   /* there it is one of Kefka's soldiers */

    return all ? magitek_attacks_full : magitek_attacks_short;
}

/*
 * @routine C1:4D2B BattleGfxDrawMagitekRow
 * WHAT IT DOES: Draws a line of the Magitek list, two names.
 */
void BattleGfxDrawMagitekRow(u8 line)
{
    const u8 *attacks = magitek_attacks_of(open_menu_member);

    draw_names(magitek_row_text, attacks[2 * line], attacks[2 * line + 1]);
}

u8 BattleGfxBlitzAt(u8 place)
{
    for (u8 blitz = 0; blitz < BLITZES; blitz++) {
        if ((game.blitzes >> blitz & 1) != 0 && place-- == 0) {
            return blitz;
        }
    }
    return NOTHING;
}

/*
 * WHAT IT DOES: Draws a line of the list of Blitzes, two names: a line of the Magitek list, with the names of attacks.
 */
void BattleGfxDrawBlitzRow(u8 line)
{
    enum { CODE_ATTACK = 0x0F, CODE_BLANKS = 0x05, FIRST_BLITZ = 0x5D };
    const int NAME_WIDTH = ATTACK_NAME_LETTERS;
    RowText row = row_from(magitek_row_text);

    for (u8 i = 0; i < 2; i++) {
        u8 blitz = BattleGfxBlitzAt((u8)(2 * line + i)), name_at = i == 0 ? FIRST_NAME : SECOND_NAME;

        row.codes[name_at - 1] = blitz == NOTHING ? CODE_BLANKS : CODE_ATTACK;
        row.codes[name_at] = blitz == NOTHING ? (u8)NAME_WIDTH : FIRST_BLITZ + blitz;
    }
    draw_row(&row);
}

/* A spell's name and its colours. */
static void put_spell(RowText *row, u8 look_at, u8 name_at, const SpellListEntry *spell)
{
    row->codes[look_at] = BattleGfxGrayBit(spell->barred);
    row->codes[name_at] = spell->spell;
}

/*
 * @routine C1:4D73 BattleGfxDrawLoreRow
 * WHAT IT DOES: Draws a line of the lore list: one name in English, two in Japanese;
 * gray for what cannot be cast.
 */
void BattleGfxDrawLoreRow(u8 line)
{
    const SpellListEntry *lores = &BattleSpellsShown(open_menu_member)[SPELL_LIST_LORES];
    RowText row = row_from(lore_row_text);

    if (JP) {
        put_spell(&row, 4, 6, &lores[2 * line]);
        put_spell(&row, 10, 12, &lores[2 * line + 1]);
    } else {
        put_spell(&row, 4, 6, &lores[line]);
    }
    draw_row(&row);
}

/*
 * @routine C1:4DB2 BattleGfxDrawSpellRow
 * @routine_jp C1:4D82 BattleGfxDrawSpellTripleRow
 * WHAT IT DOES: Draws a line of the magic list, two names, or three in Japanese; gray
 * for what cannot be cast.
 */
void BattleGfxDrawSpellRow(u8 line)
{
    const int IN_LINE = VER(2, 3);
    const SpellListEntry *spells = &BattleSpellsShown(open_menu_member)[SPELL_LIST_SPELLS + IN_LINE * line];
    RowText row = row_from(spell_row_text);

    for (u8 i = 0; i < IN_LINE; i++) {
        u8 further = (u8)(i * (SECOND_NAME - FIRST_NAME));

        put_spell(&row, (u8)(FIRST_LOOK + further), (u8)(FIRST_NAME + further), &spells[i]);
        /* Kefka's own list has an attack among them (src/battle/kefka_judgment.c). */
        row.codes[FIRST_NAME + further] = spells[i].spell > SPELL_VALOR ? spells[i].spell : attack_of_spell(spells[i].spell);
    }
    draw_row(&row);
}

/*
 * @routine C1:4E1B BattleGfxDrawEsperRow
 * WHAT IT DOES: Draws the esper of the member with the open menu, with what it costs.
 */
void BattleGfxDrawEsperRow(void)
{
    enum { LOOK = 10, NAME = 12, COST = 21 };
    const SpellListEntry *esper = BattleGfxEsperOfMember();
    RowText row = row_from(esper_row_text);

    put_spell(&row, LOOK, NAME, esper);
    row.codes[COST] = esper->cost;
    draw_row(&row);
}
