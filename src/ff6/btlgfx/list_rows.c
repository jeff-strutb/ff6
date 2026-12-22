/* The rows of the battle's lists: items, hands, tools, magic, lores, rages, dances, Magitek. */
#include "ff6.h"

enum {
    NONE = 0xFF,
    ATTRIBUTES = 0x21,
    ATTR_GRAY = 0x04,
    ATTR_MARKED = 0x08
};

/* Copies a row's codes from ROM to $5755, where numbers and colors are put into them. */
static void load_row(u32 from, u16 bytes)
{
    for (u16 i = 0; i != bytes; i++) {
        wr8(list_row_codes + i, rd8(from + i));
    }
}

/* Draws the row at $5755. */
static u16 draw_row(void)
{
    BattleGfxAimRow();
    return BattleGfxRowTextWrite();
}

/* Puts an item's count into the row. For an empty place, or a count of 0, the count is 0
   and the code before it becomes $FF, a blank. */
static void put_count(u32 item, u32 count, u32 count_to, u32 blank_at)
{
    if (rd8(item) != NONE) {
        u8 number = rd8(count);

        wr8(count_to, number);
        if (number != 0) {
            return;
        }
    }
    wr8(count_to, 0);
    wr8(blank_at, NONE);
}

/* Colors one name of the row by the top bit of its flags: gray when it cannot be used. */
static void put_gray(u32 flags, u32 attributes)
{
    set8(attributes, BattleGfxGrayBit(rd8(flags)));
}

/*
 * @routine C1:4B68 BattleGfxGrayBit
 * WHAT IT DOES: Turns the flag for what cannot be used into the attribute bit for gray.
 * HOW: Bit 7 becomes bit 2.
 * WAITS: no.
 * Entry: the flags. Exit: 4 or 0.
 */
u8 BattleGfxGrayBit(u8 a)
{
    return (a & 0x80) >> 5;
}

/*
 * @routine C1:4B70 BattleGfxHandItemColor
 * WHAT IT DOES: While one item is picked out for a member's hands: says whether an item of
 * the list could change places with it.
 * HOW: Gray for what the member cannot take. Empty places are always allowed. What the
 * other hand ($890D, flags $890E) and the item hold is told by bits 3 and 4 of their
 * flags. Without the relic for two weapons ($2E6E) the two together need both bits; with
 * it they only may not both have bit 3.
 * WAITS: no.
 * Entry: A the bits of who cannot take the item, $0040 the member's bit, $002C the item,
 * $002D its flags. Exit: 4 for gray, 8 for allowed.
 */
u8 BattleGfxHandItemColor(u8 a)
{
    enum { KIND_A = 0x08, KIND_BOTH = 0x18 };
    u8 kinds;

    if (a & rd8(battle_nmi_scratch_11)) {
        return ATTR_GRAY;
    }
    if (rd8(list_pair_item) == NONE) {
        return ATTR_MARKED;
    }
    if (rd8(battle_nmi_scratch_1) == NONE) {
        return ATTR_MARKED;
    }
    if (rd8(two_weapons_allowed + rd16(menu_member)) != 0) {
        if ((rd8(hand_swap_other_flags) & KIND_A) == 0) {
            return ATTR_MARKED;
        }
        return rd8(battle_nmi_scratch_1 + 1) & KIND_A ? ATTR_GRAY : ATTR_MARKED;
    }
    kinds = rd8(battle_nmi_scratch_1 + 1);
    kinds |= rd8(hand_swap_other_flags);
    return (kinds & KIND_BOTH) == KIND_BOTH ? ATTR_MARKED : ATTR_GRAY;
}

/*
 * @routine C1:4BB7 BattleGfxDrawHandsRow
 * WHAT IT DOES: Draws the names of what the member with the open menu has in his hands.
 * HOW: The hands are two inventory entries of five bytes for each member, at $2B86 and
 * $2B9A. The Japanese version shares the item row's codes and blanks its counts.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawHandsRow(void)
{
    u16 member;
    u16 entry;

    load_row(hands_row_text, 0x13);
    member = rd16(menu_member);
    entry = rd8(member_hands_at + member);
    wr8(battle_nmi_scratch_11, rd8(number_bits + member));
#if JP
    wr8(list_row_codes + 8, 0);
    wr8(list_row_codes + VER(15, 17), 0);
    wr8(list_row_codes + 6, NONE);
    wr8(list_row_codes + VER(6, 15), NONE);
#endif
    wr8(list_row_codes + 5, rd8(right_hand_items + entry));
    wr8(VER(list_row_codes + 11, list_row_codes + 14), rd8(left_hand_items + entry));
    return draw_row();
}

/*
 * @routine C1:4BF4 BattleGfxDrawToolPairRow
 * WHAT IT DOES: Draws a row of the list at $4005 with two names; the Japanese version has
 * their counts too.
 * HOW: The list's entries are three bytes, item and count first, two to a row.
 * WAITS: no.
 * Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawToolPairRow(u16 a)
{
    u16 entry;

    wr16(battle_nmi_scratch_11, (u16)(a << 1));
    entry = (u16)((u16)(a << 2) + rd16(battle_nmi_scratch_11));
    load_row(tool_pair_row_text, 0x13);
#if JP
    put_count(picked_items + entry, picked_items + 1 + entry, list_row_codes + 8, list_row_codes + 6);
    put_count(picked_items + 3 + entry, picked_items + 4 + entry, list_row_codes + VER(15, 17), list_row_codes + VER(6, 15));
#endif
    wr8(list_row_codes + 5, rd8(picked_items + entry));
    wr8(VER(list_row_codes + 11, list_row_codes + 14), rd8(picked_items + 3 + entry));
    return draw_row();
}

#if !JP
/*
 * @routine C1:4C24 BattleGfxDrawCountedRow
 * WHAT IT DOES: Draws a row of the list at $4005 with one name, its count and its kind.
 * HOW: As a row of the item list. The Japanese version shows this list two to a row.
 * WAITS: no.
 * Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawCountedRow(u16 a)
{
    u16 entry;
    u8 item;

    wr16(battle_nmi_scratch_11, a);
    entry = (u16)((u16)(a << 1) + rd16(battle_nmi_scratch_11));
    load_row(item_row_text, 0x13);
    put_count(picked_items + entry, picked_items + 1 + entry, list_row_codes + 8, list_row_codes + VER(6, 15));
    item = rd8(picked_items + entry);
    wr8(list_row_codes + 5, item);
    wr8(list_row_codes + VER(12, 14), item);
    return draw_row();
}
#endif

/* Colors an item's name while another is picked out for a hand. */
static void put_hand_color(u32 item, u32 flags, u32 barred, u32 attributes)
{
    wr8(battle_nmi_scratch_1, rd8(item));
    wr8(battle_nmi_scratch_1 + 1, rd8(flags));
    set8(attributes, BattleGfxHandItemColor(rd8(barred)));
}

/*
 * @routine C1:4C68 BattleGfxDrawItemRow
 * WHAT IT DOES: Draws a row of the battle's item list: name, count and, in the US version,
 * the kind. The Japanese list has two items to a row.
 * HOW: Inventory entries at $2686 are five bytes: item, flags, aim, count, who cannot take
 * it. What cannot be used is gray; while an item is picked out for a hand ($890C) the
 * color says whether they could change places.
 * WAITS: no.
 * Entry: the row, all 16 bits. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawItemRow(u16 a)
{
    u16 entry;
    u16 member;
    u8 item;

#if JP
    a <<= 1;
#endif
    wr16(battle_nmi_scratch_11, a);
    entry = (u16)((u16)(a << 2) + rd16(battle_nmi_scratch_11));
    load_row(item_row_text, 0x13);
    member = rd16(menu_member);
    wr8(battle_nmi_scratch_11, rd8(number_bits + member));
#if JP
    put_count(battle_inventory + entry, battle_inventory + 3 + entry, list_row_codes + 8, list_row_codes + 6);
    put_count(battle_inventory + 5 + entry, battle_inventory + 8 + entry, list_row_codes + VER(15, 17), list_row_codes + VER(6, 15));
#else
    put_count(battle_inventory + entry, battle_inventory + 3 + entry, list_row_codes + 8, list_row_codes + VER(6, 15));
#endif
    item = rd8(battle_inventory + entry);
    wr8(list_row_codes + 5, item);
#if JP
    item = rd8(battle_inventory + 5 + entry);
#endif
    wr8(list_row_codes + VER(12, 14), item);
    if (rd8(list_shows_pairs) != 0) {
        put_hand_color(battle_inventory + entry, battle_inventory + 1 + entry, battle_inventory + 4 + entry, list_row_codes + 3);
#if JP
        put_hand_color(battle_inventory + 5 + entry, battle_inventory + 6 + entry, battle_inventory + 9 + entry, list_row_codes + 12);
#endif
    } else {
        put_gray(battle_inventory + 1 + entry, list_row_codes + 3);
#if JP
        put_gray(battle_inventory + 6 + entry, list_row_codes + 12);
#endif
    }
    return draw_row();
}

/*
 * @routine C1:4CDF BattleGfxDrawRageRow
 * WHAT IT DOES: Draws a row of the rage list, two names.
 * HOW: The list at $257E is the enemies' numbers, one byte each.
 * WAITS: no.
 * Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawRageRow(u16 a)
{
    u16 entry = W(HI(a), a << 1);

    load_row(rage_row_text, 0x0D);
    wr8(list_row_codes + 5, rd8(rage_list + entry));
    wr8(list_row_codes + 11, rd8(rage_list + 1 + entry));
    return draw_row();
}

/*
 * @routine C1:4D05 BattleGfxDrawDanceRow
 * WHAT IT DOES: Draws a row of the dance list, two names.
 * HOW: The list at $267E is the dances' numbers, one byte each.
 * WAITS: no.
 * Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawDanceRow(u16 a)
{
    u16 entry = W(HI(a), a << 1);

    load_row(dance_row_text, 0x0D);
    wr8(list_row_codes + 5, rd8(dance_list + entry));
    wr8(list_row_codes + 11, rd8(dance_list + 1 + entry));
    return draw_row();
}

/*
 * @routine C1:4D2B BattleGfxDrawMagitekRow
 * WHAT IT DOES: Draws a row of the Magitek list, two names.
 * HOW: The lists are in ROM. Character 0, Terra, has all eight at C1:9109, everybody else
 * the shorter list at C1:9111.
 * WAITS: no.
 * Entry: the row. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawMagitekRow(u8 a)
{
    u8 entry = (u8)(a << 1);
    u8 record;

    load_row(magitek_row_text, 0x0D);
    record = (u8)(rd8(menu_member) << 5);
    if (rd8(party_display_records + record) == 0) {
        wr8(list_row_codes + 5, rd8(magitek_attacks_full + entry));
        wr8(list_row_codes + 11, rd8(magitek_attacks_full + 1 + entry));
    } else {
        wr8(list_row_codes + 5, rd8(magitek_attacks_short + entry));
        wr8(list_row_codes + 11, rd8(magitek_attacks_short + 1 + entry));
    }
    return draw_row();
}

/* Offset of an entry in the spell lists of the member with the open menu. Each member has
   316 bytes: his esper, 54 spells and 24 lores of four bytes each. */
static u16 spell_entry(u16 number)
{
    u16 member = W(HI(number), rd8(menu_member) << 1);

    return (u16)((u16)(number << 2) + rd16(member_spells_at + member));
}

/*
 * @routine C1:4D73 BattleGfxDrawLoreRow
 * WHAT IT DOES: Draws a row of the lore list: one name in the US version, two in the
 * Japanese.
 * HOW: Entries of four bytes, number and flags first, from $216A on; gray for what cannot
 * be cast.
 * WAITS: no.
 * Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawLoreRow(u16 a)
{
    u16 entry;

#if JP
    a = W(HI(a), a << 1);
    wr8(battle_nmi_scratch_11, LO(a));
    entry = spell_entry(a);
    load_row(spell_row_text, 0x0E);
    wr8(list_row_codes + 6, rd8(spell_entries + entry));
    wr8(list_row_codes + 12, rd8(spell_entries + 4 + entry));
    put_gray(spell_entries + 1 + entry, list_row_codes + 4);
    put_gray(spell_entries + 5 + entry, list_row_codes + 10);
#else
    wr8(battle_nmi_scratch_11, LO(a));
    entry = spell_entry(a);
    load_row(lore_row_text, 0x0E);
    wr8(list_row_codes + VER(6, 15), rd8(lore_entries + entry));
    put_gray(lore_entries + 1 + entry, list_row_codes + 4);
#endif
    return draw_row();
}

#if JP
/*
 * @routine_jp C1:4D82 BattleGfxDrawSpellTripleRow
 * WHAT IT DOES: Draws a row of the magic list, three names.
 * HOW: Entries of four bytes, number and flags first, from $2092 on; gray for what cannot
 * be cast.
 * WAITS: no.
 * Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawSpellTripleRow(u16 a)
{
    u16 entry;
    u8 first;

    wr8(battle_nmi_scratch_11, LO(a));
    first = (u8)(a << 1);
    first += rd8(battle_nmi_scratch_11);
    wr8(battle_nmi_scratch_11, first);
    entry = spell_entry(W(HI(a), first));
    load_row(text_blocks + VER(131, 152), 0x15);
    wr8(list_row_codes + 5, rd8(jp_spell_entries + entry));
    wr8(list_row_codes + 11, rd8(jp_spell_entries + 4 + entry));
    wr8(list_row_codes + VER(15, 17), rd8(jp_spell_entries + 8 + entry));
    put_gray(jp_spell_entries + 1 + entry, list_row_codes + 3);
    put_gray(jp_spell_entries + 5 + entry, list_row_codes + 9);
    put_gray(jp_spell_entries + 9 + entry, list_row_codes + VER(9, 15));
    return draw_row();
}
#endif

#if !JP
/*
 * @routine C1:4DB2 BattleGfxDrawSpellRow
 * WHAT IT DOES: Draws a row of the magic list, two names.
 * HOW: Entries of four bytes, number and flags first, from $2092 on; gray for what cannot
 * be cast.
 * WAITS: no.
 * Entry: the row; the high byte of A is 0. Exit: A as the drawing left it. Y is kept.
 */
u16 BattleGfxDrawSpellRow(u16 a)
{
    u16 entry;

    a = W(HI(a), a << 1);
    wr8(battle_nmi_scratch_11, LO(a));
    entry = spell_entry(a);
    load_row(spell_row_text, 0x10);
    wr8(list_row_codes + 5, rd8(spell_entries + entry));
    wr8(list_row_codes + 11, rd8(spell_entries + 4 + entry));
    put_gray(spell_entries + 1 + entry, list_row_codes + 3);
    put_gray(spell_entries + 5 + entry, list_row_codes + VER(9, 15));
    return draw_row();
}
#endif

/*
 * @routine C1:4E04 BattleGfxAimRow
 * WHAT IT DOES: Points the drawing at the row at $5755 and at where its letters go.
 * HOW: Text address, target $5E4D, width of 32 tiles and attributes $21 go to $88DD.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the low byte of A is left $21.
 */
void BattleGfxAimRow(void)
{
    enum { LETTERS_TO = 0x5E4D, ROW_TILES = 0x20 };

    wr16(list_row_text_address, PTR(list_row_codes));
    wr16(list_row_map_place, LETTERS_TO);
    wr8(list_row_width, ROW_TILES);
    wr8(list_row_attributes, ATTRIBUTES);
}

/*
 * @routine C1:4E1B BattleGfxDrawEsperRow
 * WHAT IT DOES: Draws the esper of the member with the open menu, with what it costs.
 * HOW: The first entry of the member's spell lists: number, flags and, last, the cost.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawEsperRow(void)
{
    u16 entry;

    load_row(esper_row_text, 0x17);
    entry = rd16(member_spells_at + (u8)(rd8(menu_member) << 1));
    wr8(VER(list_row_codes + 12, list_row_codes + 12), rd8(member_spell_lists + entry));
    wr8(list_row_codes + 21, rd8(member_spell_lists + 3 + entry));
    put_gray(member_spell_lists + 1 + entry, list_row_codes + 10);
    return draw_row();
}
