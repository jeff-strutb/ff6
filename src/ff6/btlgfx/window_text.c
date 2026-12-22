/* The fixed texts of the battle's menu windows: names, labels, the scale of the SwdTech gauge. */
#include "ff6.h"

enum {
    BLANK_TILE = 0x01FF,
    TECH_LEVELS = 8,

    TEXT_ENEMY_NAMES = 0x00,
    TEXT_PARTY_NAMES = 0x01,
    TEXT_PARTY_HP = 0x02,
    TEXT_PARTY_GAUGES = 0x03,
    TEXT_PARTY_BOTH_HP = 0x07,
    TEXT_ROW = 0x08,
    TEXT_DEFEND = 0x09,
    TEXT_TECH_GAUGE = 0x1E,
    TEXT_CONDITIONS = 0x21
};

static u16 draw_text(u16 a, u8 text)
{
    a = BattleGfxLoadText(W(HI(a), text));
    return BattleGfxDrawWindowText(a);
}

/*
 * @routine C1:4E57 BattleGfxLoadText
 * WHAT IT DOES: Makes one of the fixed texts ready to be drawn: its codes, where in work
 * RAM the letters go and how wide its lines are.
 * HOW: Copies 64 bytes, more than any text has, from the list at C2:E09A to $56D5, where
 * numbers can be put into it. The place and the width are entries of four bytes at
 * C2:DF12. The letters get attributes $21.
 * WAITS: no.
 * Entry: the text's number; the high byte of A is 0. $0000 is zero.
 * Exit: $21, the attributes. $88D7 to $88DC are what the drawing takes.
 */
u16 BattleGfxLoadText(u16 a)
{
    enum { TEXT_BANK = 0xC2, TEXT_BYTES = 0x40, ATTRIBUTES = 0x21 };
    u16 entry = W(HI(a), a << 1);
    u16 i;

    wr8(display_scratch_2, TEXT_BANK);
    wr16(display_scratch_1, rd16(fixed_text_list + entry));
    i = rd16(zero_word);
    do {
        wr16(fixed_text_codes + i, rd16(rd24(display_scratch_1) + i));
        i += 2;
    } while (i != TEXT_BYTES);

    entry = (u8)(a << 2);
    wr8(window_text_map_place, rd8(fixed_text_places + entry));
    wr8(window_text_map_place + 1, rd8(fixed_text_places + 1 + entry));
    wr8(window_text_width, rd8(fixed_text_places + 2 + entry));
    wr8(window_text_attributes_start, ATTRIBUTES);
    wr16(window_text_address, PTR(fixed_text_codes));
    return ATTRIBUTES;
}

/*
 * @routine C1:49FE BattleGfxDrawFixedTexts
 * WHAT IT DOES: Draws all texts of the menu windows at the start of a battle: enemies,
 * names, hit points, gauges, the Row and Def. labels and the scale of the SwdTech gauge.
 * HOW: One after the other. The scale's figures 1 to 8 are white up to the number of
 * techniques known and gray after it: each takes its attributes from a run of eight white
 * and seven gray ones, begun the sooner the fewer are known. $2020 is that number less one.
 * WAITS: no.
 * Entry: nothing. Exit: A as the last drawing left it.
 */
u16 BattleGfxDrawFixedTexts(void)
{
    enum { FIGURE_CODES = 3 };
    u16 a = BattleGfxDrawEnemyNames();
    u16 color;
    u8 attributes = 0;

    a = BattleGfxDrawPartyNames(a);
    a = BattleGfxDrawPartyHp(a);
    BattleGfxDrawPartyBothHp(a);
    a = BattleGfxDrawRowAndDefend();
    a = BattleGfxLoadText(W(HI(a), TEXT_TECH_GAUGE));
    (void)rd16(menu_member);
    color = W(HI(a), TECH_LEVELS - 1 - rd8(swordtechs_beyond_first));
    for (u16 at = 0; at != TECH_LEVELS * FIGURE_CODES; at += FIGURE_CODES) {
        attributes = rd8(tech_figure_colors + color);
        wr8(fixed_text_codes + 3 + at, attributes);
        color++;
    }
    a = BattleGfxDrawWindowText(attributes);
    return BattleGfxDrawPartyGauges(a);
}

/*
 * @routine C1:4A5E BattleGfxDrawEnemyNames
 * WHAT IT DOES: Draws the names of the enemies.
 * HOW: Text 0.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawEnemyNames(void)
{
    return draw_text(0, TEXT_ENEMY_NAMES);
}

/*
 * @routine C1:4A65 BattleGfxDrawRowAndDefend
 * WHAT IT DOES: Draws the small windows' words Row and Def.
 * HOW: Clears both places, 35 tiles each, and draws texts 8 and 9.
 * WAITS: no.
 * Entry: nothing. Exit: A as the last drawing left it.
 */
u16 BattleGfxDrawRowAndDefend(void)
{
    enum { LABEL_BYTES = 0x46 };
    u16 a;

    for (u16 i = 0; i != LABEL_BYTES; i += 2) {
        wr16(drawn_word_row + i, BLANK_TILE);
        wr16(drawn_word_defend + i, BLANK_TILE);
    }
    a = draw_text(0, TEXT_ROW);
    return draw_text(a, TEXT_DEFEND);
}

/*
 * @routine C1:4A8C BattleGfxDrawPartyNames
 * WHAT IT DOES: Draws the names of the party's members.
 * HOW: Text 1.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawPartyNames(u16 a)
{
    return draw_text(a, TEXT_PARTY_NAMES);
}

/*
 * @routine C1:4B20 BattleGfxDrawPartyHp
 * WHAT IT DOES: Draws the hit points of the party's members.
 * HOW: Text 2.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawPartyHp(u16 a)
{
    return draw_text(a, TEXT_PARTY_HP);
}

/*
 * @routine C1:4B48 BattleGfxDrawPartyBothHp
 * WHAT IT DOES: Draws hit points and maximum of the party's members.
 * HOW: Text 7.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: nothing.
 */
void BattleGfxDrawPartyBothHp(u16 a)
{
    (void)draw_text(a, TEXT_PARTY_BOTH_HP);
}

/*
 * @routine C1:4B50 BattleGfxDrawPartyGauges
 * WHAT IT DOES: Draws the waiting gauges of the party's members.
 * HOW: Text 3.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawPartyGauges(u16 a)
{
    return draw_text(a, TEXT_PARTY_GAUGES);
}

/* How many bits stand above the first one set, counted on from `number` and up to `end`. */
static u16 first_condition(u16 conditions, u16 number, u16 end)
{
    u16 bits = W(LO(conditions), HI(conditions));

    while (number != end && !(bits & 0x8000)) {
        bits <<= 1;
        number++;
    }
    return number;
}

/*
 * @routine C1:4584 BattleGfxWorstCondition
 * WHAT IT DOES: Picks the one condition that is shown for a party member who has several.
 * HOW: The first bit set in the four status bytes, each from bit 7 down.
 * WAITS: no.
 * Entry: the member's display record, 32 bytes apart. Exit: the condition's number, $1F
 * for the last one or for none.
 */
u16 BattleGfxWorstCondition(u16 x)
{
    u16 conditions = rd16(member_roulette_barred + x);

    if (conditions != 0) {
        return first_condition(conditions, 0x00, 0x10);
    }
    return first_condition(rd16(party_display_records + 17 + x), 0x10, 0x1F);
}

#if !JP
/*
 * @routine C1:45B0 BattleGfxRecordOfLine
 * WHAT IT DOES: Finds the display record of the member on a line of the party window.
 * HOW: The member's number times 32. The Japanese version has no such routine and takes
 * line and member for the same.
 * WAITS: no.
 * Entry: the line. Exit: carry set and X the record's offset; carry clear for an empty
 * line, X then the line.
 */
struct r_x16_c BattleGfxRecordOfLine(u16 a)
{
    u8 member = rd8(party_window_order + a);

    if (member & 0x80) {
        return (struct r_x16_c){ a, false };
    }
    return (struct r_x16_c){ W(HI(a), member << 5), true };
}
#endif

/* Where the four lines' condition numbers stand in the loaded text. */
static const u32 condition_codes[4] = { fixed_text_codes + 1, fixed_text_codes + 4, fixed_text_codes + 7, (fixed_text_codes + 10) };

/*
 * @routine C1:45C0 BattleGfxDrawConditions
 * WHAT IT DOES: Draws the conditions of the four party members, one name each.
 * HOW: Puts the condition's number into each line of text $21 and draws it. The US version
 * goes by the order of the party window and stops at the first empty line.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawConditions(u16 a)
{
    (void)BattleGfxLoadText(W(HI(a), TEXT_CONDITIONS));
    a = 0;
    for (u8 line = 0; line < 4; line++) {
#if JP
        a = BattleGfxWorstCondition((u16)(line << 5));
#else
        struct r_x16_c record;

        a = W(HI(a), line);
        record = BattleGfxRecordOfLine(a);
        if (!record.c) {
            break;
        }
        a = BattleGfxWorstCondition(record.x);
#endif
        wr8(condition_codes[line], LO(a));
    }
    return BattleGfxDrawWindowText(a);
}
