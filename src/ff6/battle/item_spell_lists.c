/* The lists a battle's menus work from: the items at hand, and the spells and espers. */
#include "ff6.h"

enum { NONE = 0xFF };

/*
 * @routine C2:546E BattleItemListBuild
 * WHAT IT DOES: Makes the battle's list of items: the bag, and before it what the four
 * characters hold in either hand.
 * HOW: Filled from the end, five bytes an item: the shields' and the weapons' hands first, one of
 * each, then the 256 places of the bag. The word for the count also covers the byte after
 * it, which is set again by the item's own description. The eight tools in the bag, items $A3 to
 * $AA, set their bits at tools_owned.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleItemListBuild(void)
{
    enum { LAST_CHARACTER = 6, FIRST_TOOL = 0xA3, TOOLS = 8, LIST_END = 0x2BAD };
    u16 end = LIST_END, record, item;
    int i;

    wr16(item_described + 3, 0x0001);
    for (i = LAST_CHARACTER; i >= 0; i -= 2) {
        record = rd16(member_record + i);
        item = rd16(character_gear + 1 + record);
        end = BattleItemListAdd(LO(item), end);
    }
    for (i = LAST_CHARACTER; i >= 0; i -= 2) {
        record = rd16(member_record + i);
        item = rd16(character_gear + record);
        end = BattleItemListAdd(LO(item), end);
    }
    for (i = 0xFF; i >= 0; i--) {
        wr16(item_described + 3, rd16(bag_counts + i));
        item = rd16(bag_items + i);
        end = BattleItemListAdd(LO(item), end);
    }
    for (i = 0; i < 256; i++) {
        u8 held = rd8(bag_items + i);

        if (held >= FIRST_TOOL && held < FIRST_TOOL + TOOLS) {
            u8 tool = BattleBitOfNumber((u8)(held - FIRST_TOOL));

            set8(tools_owned, tool);
        }
    }
}

/*
 * @routine C2:54CD BattleItemListAdd
 * WHAT IT DOES: Puts one item into the battle's list, before those already there.
 * HOW: Has it described at item_described and copies the five bytes down from the last one.
 * WAITS: no.
 * Entry: the item; where its last byte goes. Exit: where the last byte
 * of the next one goes.
 */
u16 BattleItemListAdd(u8 item, u16 last)
{
    enum { EACH = 5 };

    BattleItemDescribe_a16x16(item);
    move_down(AT(0x7E, last), item_described + 4, EACH);
    return (u16)(last - EACH);
}

/* Describes an item in the four bytes around its count at (item_described + 3). */
static void describe_item(u8 item)
{
    u16 record, wearers;
    u8 type, kind;
    int i;

    wr8(item_described + 1, 0x80);
    wr8(item_described + 4, NONE);
    wr8(item_described, item);
    if (item == NONE) {
        return;
    }
    record = BattleMultiplyBytes(W(item, 0x1E));
    wr8(item_described + 2, rd8(item_data + 14 + record));
    type = rd8(item_data + record);
    clear8(item_described + 1, (u8)(type << 2) & 0x80);
    set8(item_described + 1, (u8)(type << 1) & 0x20);
    kind = rd8(item_type_flags + (type & 7));
    set8(item_described + 1, (u8)(kind << 1));
    if (kind & 0x80) {
        return;
    }
    wr16(battle_scratch_1, 0);
    wearers = rd16(item_data + 1 + record);
    for (i = 6; i >= 0; i -= 2) {
        u16 wears = wearers & rd16(member_character_bit + i);
        u16 cannot = rd16(battle_scratch_1);

        wr16(battle_scratch_1, (u16)(cannot << 1 | (wears == 0)));
    }
    wr8(item_described + 4, rd8(battle_scratch_1));
}

/*
 * @routine C2:54DC BattleItemDescribe
 * WHAT IT DOES: Describes an item for the battle's list: which it is, what can be done with it,
 * how it is aimed and who cannot hold it.
 * HOW: item_described the item; (item_described + 1) flags, $80 it cannot be used in battle, $20 it can be thrown,
 * the rest by its type (C2:5549); (item_described + 2) how it is aimed; (item_described + 4) a bit for each of the four
 * characters who cannot equip it, or $FF when that means nothing. From the item's 30 bytes of
 * data at D8:5000. With wide registers it does the same.
 * WAITS: no.
 * Entry: the item. Exit: nothing.
 */
void BattleItemDescribe(u8 item)
{
    describe_item(item);
}

void BattleItemDescribe_a16x16(u8 item)
{
    describe_item(item);
}

/* Where the four characters' lists begin, all alike at this point. */
static void write_four(u32 first, u32 second, u32 third, u32 fourth, u16 place, u8 v)
{
    wr8(first + place, v);
    wr8(second + place, v);
    wr8(third + place, v);
    wr8(fourth + place, v);
}

/*
 * @routine C2:5551 BattleSpellListsSetUp
 * WHAT IT DOES: Lays out the battle's spell lists: every spell that anybody in the party
 * knows, in the order the player has set, then the lores that are known.
 * HOW: The 24 lores that are known (bits at lores_known) are counted at lores_known_count and noted by
 * their places. Of the 54 spells those known to one of the party ($FF) are put into the chosen
 * order of the three schools (config_other, tables at C2:574B, 5751 and 5757) and closed up in
 * rows of three, a row falling away only when all of it is empty. spell_place then has each spell's
 * place, and the four characters' lists get number (lores count from 0 again), aim and cost of
 * each. The entry at $44, the lore whose cost goes by the clock, costs
 * twice the hours played, and one more past the half hour.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleSpellListsSetUp(void)
{
    enum { SPELLS = 54, FIRST_LORE = 0x8B, LAST_ENTRY = 0x4D, COSTS_TIME = 0x44 };
    u8 order, free_place;
    int i;

    for (i = 0x1A; i >= 0; i--) {
        wr8(spell_place + 54 + i, 0);
    }
    for (i = SPELLS - 1; i >= 0; i--) {
        wr8(attack_aim + i, NONE);
    }
    for (i = 23; i >= 0; i--) {
        if (rd8(lores_known + i / 8) & (1 << (i & 7))) {
            inc8(lores_known_count);
            wr8(spell_place + 139 + i, (u8)(i + SPELLS + 1));
            wr8(spell_order + 54 + i, (u8)(i + FIRST_LORE));
        }
    }

    for (i = 6; i >= 0; i -= 2) {
        u8 who = rd8(battler_character + i);
        int spell;

        if (who >= 0x0C) {
            continue;
        }
        wr16(battle_scratch_2, (u16)(BattleMultiplyBytes(W(who, SPELLS)) + PTR(spells_known)));
        for (spell = SPELLS - 1; spell >= 0; spell--) {
            u16 known = rd16(battle_scratch_2);

            if (rd8(AT(0x7E, known) + spell) == NONE) {
                wr8(spell_order + spell, (u8)spell);
            }
        }
    }

    order = rd8(config_other) & 0x07;
    for (i = SPELLS - 1; i >= 0; i--) {
        u8 spell = rd8(spell_order + i), place;

        if (spell < 0x18) {
            place = (u8)(spell + rd8(spells_first_moved + order));
        } else if (spell < 0x2D) {
            place = (u8)(spell + rd8(spells_second_moved + order));
        } else if (spell < SPELLS) {
            place = (u8)(spell + rd8(spells_third_moved + order));
        } else {
            continue;
        }
        wr8(attack_aim + place, (u8)i);
    }

    for (i = SPELLS - 1; i >= 0; i--) {
        wr8(spell_order + i, NONE);
    }
    free_place = 0;
    for (i = 0; i < SPELLS; i += 3) {
        if (rd8(attack_aim + i) != NONE || rd8(attack_element + i) != NONE || rd8(attack_flags_1 + i) != NONE) {
            wr8(spell_order + free_place, rd8(attack_aim + i));
            wr8(spell_order + 1 + free_place, rd8(attack_element + i));
            wr8(spell_order + 2 + free_place, rd8(attack_flags_1 + i));
            free_place += 3;
        }
    }
    for (i = SPELLS - 1; i >= 0; i--) {
        u8 spell = rd8(spell_order + i);

        if (spell != NONE) {
            wr8(spell_place + spell, (u8)(i + 1));
        }
    }

    for (i = LAST_ENTRY; i >= 0; i--) {
        u8 spell = rd8(spell_order + i), cost;
        u16 place, data;

        if (spell == NONE) {
            continue;
        }
        place = (u16)(rd8(spell_place + spell) * 4);
        write_four(spell_list_first, spell_list_second, spell_list_third, spell_list_fourth, place,
                   spell >= FIRST_LORE ? (u8)(spell - FIRST_LORE) : spell);
        data = BattleSpellAimAndCost(spell);
        write_four(spell_list_first + 2, spell_list_second + 2, spell_list_third + 2, spell_list_fourth + 2, place, LO(data));
        cost = HI(data);
        if (i == COSTS_TIME) {
            u8 minutes = rd8(minutes_played);
            u8 hours = rd8(hours_played);

            cost = (u8)(hours << 1 | (minutes >= 30));
        }
        write_four(spell_list_first + 3, spell_list_second + 3, spell_list_third + 3, spell_list_fourth + 3, place, cost);
    }
}
