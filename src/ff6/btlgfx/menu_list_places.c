/* Which entry of a battle menu's list the cursor is on: from the top row, the row and the column
   to the entry's place in memory. */
#include "ff6.h"

/*
 * Every member has 316 bytes from $208E on, four bytes to an entry: the esper, 54 spells and 24
 * lores. The table at C1:4B5C says where each member's begin.
 */

/* A member's entry in those lists, from its number in the list. The number is multiplied by four at
   16 bits with the high byte of A still in it. */
static struct r_a16_x16_c spell_entry(u16 a, u16 member, u8 number)
{
    u16 offset = (u16)(W(HI(a), number) << 2);
    bool c = false;
    u16 place = add16(offset, rd16(member_spells_at + W(HI(member), member << 1)), &c);

    return (struct r_a16_x16_c){0, place, c};
}

/* Three bytes an entry, for the lists of things: twice the number, then the number once more. */
static struct r_a16_x16 thing_entry(u16 a, u8 number)
{
    u16 offset = W(HI(a), number);

    wr16(battle_nmi_scratch_11, offset);
    return (struct r_a16_x16){0, (u16)((u16)(offset << 1) + rd16(battle_nmi_scratch_11))};
}

/*
 * @routine C1:8298 BattleGfxEsperBarred
 * WHAT IT DOES: Finds a member's esper and tells whether it cannot be called.
 * HOW: Bit 7 of the entry's flags at $208F, the first entry of the member's lists.
 * WAITS: no.
 * Entry: the high byte of A goes into the index. Exit: A the flags, X the member's lists, carry set
 * when the esper is barred or there is none.
 */
struct r_a16_x16_c BattleGfxEsperBarred(u16 a)
{
    u8 member = rd8(menu_member);
    u16 place = rd16(member_spells_at + W(HI(a), member << 1));
    u8 flags = rd8(member_spell_lists + 1 + place);

    return (struct r_a16_x16_c){flags, place, (flags & 0x80) != 0};
}

/*
 * @routine C1:83F4 BattleGfxPlaceOfLore
 * WHAT IT DOES: Finds the lore the cursor is on.
 * HOW: One lore a row in the US version, two in the Japanese one; four bytes each, added to
 * the member's lists.
 * WAITS: no.
 * Entry: the high byte of A goes into the sums. Exit: A 0, X the place, counted from $216A, and the
 * carry of the last sum.
 */
struct r_a16_x16_c BattleGfxPlaceOfLore(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member));
    u8 number = rd8(lore_list_top + member);

    number += rd8(lore_list_row + member);
#if JP
    number <<= 1;
    number += rd8(lore_list_column + member);
#endif
    return spell_entry(a, member, number);
}

/*
 * @routine C1:8411 BattleGfxPlaceOfSpell
 * WHAT IT DOES: Finds the spell the cursor is on.
 * HOW: Two spells a row in the US version, three in the Japanese one; four bytes each, added
 * to the member's lists.
 * WAITS: no.
 * Entry: the high byte of A goes into the sums. Exit: A 0, X the place, counted from $2092, and the
 * carry of the last sum.
 */
struct r_a16_x16_c BattleGfxPlaceOfSpell(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member));
    u8 row = rd8(spell_list_top + member);
    u8 number;

    row += rd8(spell_list_row + member);
    wr8(battle_nmi_scratch_11, row);
    number = (u8)(row << 1);
#if JP
    number += rd8(battle_nmi_scratch_11);
#endif
    number += rd8(spell_list_column + member);
    return spell_entry(a, member, number);
}

/*
 * @routine C1:8435 BattleGfxPlaceOfRage
 * WHAT IT DOES: Finds the rage the cursor is on.
 * HOW: Two a row, one byte each. The row is doubled at 16 bits.
 * WAITS: no.
 * Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $257E.
 */
struct r_a16_x16 BattleGfxPlaceOfRage(u16 a)
{
    u16 member = rd16(menu_member);
    u8 row;

    wr8(battle_nmi_scratch_11, rd8(rage_list_column + member));
    wr8(battle_nmi_scratch_11 + 1, 0);
    row = rd8(rage_list_top + member);
    row += rd8(rage_list_row + member);
    return (struct r_a16_x16){0, (u16)((u16)(W(HI(a), row) << 1) + rd16(battle_nmi_scratch_11))};
}

/*
 * @routine C1:8451 BattleGfxPlaceOfThrow
 * WHAT IT DOES: Finds the thing to throw the cursor is on.
 * HOW: One a row in the US version, two in the Japanese one; three bytes each.
 * WAITS: no.
 * Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $4005.
 */
struct r_a16_x16 BattleGfxPlaceOfThrow(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member));
    u8 number = rd8(throw_list_top + member);

    number += rd8(throw_list_row + member);
#if JP
    number <<= 1;
    number += rd8(throw_list_column + member);
#endif
    return thing_entry(a, number);
}

/*
 * @routine C1:846D BattleGfxPlaceOfTool
 * WHAT IT DOES: Finds the tool the cursor is on.
 * HOW: Two a row, three bytes each.
 * WAITS: no.
 * Entry: the high byte of A goes into the sum. Exit: A 0, X the place, counted from $4005.
 */
struct r_a16_x16 BattleGfxPlaceOfTool(u16 a)
{
    u16 member = W(HI(a), rd8(menu_member));
    u8 number = rd8(tools_list_top + member);

    number += rd8(tool_list_row + member);
    number <<= 1;
    number += rd8(tool_list_column + member);
    return thing_entry(a, number);
}

/*
 * @routine C1:848E BattleGfxPlaceOfMagitek
 * WHAT IT DOES: Finds the Magitek attack the cursor is on.
 * HOW: Two a row, no scrolling.
 * WAITS: no.
 * Entry: the high byte of A is kept. Exit: the attack's number in the list.
 */
u16 BattleGfxPlaceOfMagitek(u16 a)
{
    u16 member = rd16(menu_member);
    u8 number = (u8)(rd8(magitek_list_row + member) << 1);

    number += rd8(magitek_list_column + member);
    return W(HI(a), number);
}

/*
 * @routine C1:849B BattleGfxPlaceOfDance
 * WHAT IT DOES: Finds the dance the cursor is on.
 * HOW: Two a row, no scrolling.
 * WAITS: no.
 * Entry: the high byte of A is kept. Exit: X the dance's number in the list, and the sum's carry,
 * always clear.
 */
struct r_x16_c BattleGfxPlaceOfDance(u16 a)
{
    u16 member = rd16(menu_member);
    u8 number = (u8)(rd8(dance_list_row + member) << 1);
    bool c = false;

    number = add8(number, rd8(dance_list_column + member), &c);
    return (struct r_x16_c){W(HI(a), number), c};
}
