/* A character's level, hit points and magic points in the menu, and the limits they keep to. */
#include "ff6.h"

/* Where a character's record keeps them: 14 bits, and for the two limits a boost above that. */
static void take_number(u32 low, u32 high)
{
    wr8(menu_scratch_word_2, rd8(low));
    wr8(menu_scratch_word_2 + 1, rd8(high));
}

/*
 * @routine C3:0C6C MenuVitals
 * WHAT IT DOES: Writes a character's level, hit points and most hit points, and, if he has any
 * use for them, magic points and most magic points; if not, blanks their place.
 * HOW: The caller's list has five words with places in the tile map: level, hit points, their
 * limit, magic points, their limit. The present points are first brought down to the limit. For
 * the blank a text of twelve blanks is put together at $7E:9E89, whose place is three letters
 * to the left of the magic points.
 * WAITS: no.
 * Entry: X is the list's address in bank $C3, the character's record at $67, the attribute at
 * $29. Exit: carry set; clear only if the place for magic points is below 6.
 */
bool MenuVitals(u16 x)
{
    enum { AT_HP = 2, AT_HP_MOST = 4, AT_MP = 6, AT_MP_MOST = 8 };
    enum { BLANKS = 12, BLANK = 0xFF, TEXT = 0x9E89 };
    u16 who, place;
    int i;

    wr16(menu_scratch_address_3, x);
    wr8(menu_scratch_word_1, 0xC3);
    who = rd16(menu_member_record);
    (void)MenuNumberByte(rd8(menu_buttons_new + who));
    (void)MenuDigitsLastTwoOfThree(rd16(rd24(menu_scratch_address_3)));

    who = rd16(menu_member_record);
    take_number(menu_buttons_repeating + 1 + who, menu_buttons_before + who);
    MenuAddBoost();
    MenuLimitHitPoints();
    MenuNumberWord();
    (void)MenuVitalsNumber(AT_HP_MOST);
    who = rd16(menu_member_record);
    (void)MenuCapHitPoints(who);
    take_number(menu_buttons_new + 1 + who, menu_buttons_repeating + who);
    MenuNumberWord();

    (void)MenuVitalsNumber(AT_HP);
    if (MenuHasMagic(0).c) {       /* A only passes through it, and is not looked at here */
        who = rd16(menu_member_record);
        take_number(menu_sprite_place + 1 + who, menu_sprite_bits_place + who);
        MenuAddBoost();
        MenuLimitMagicPoints();
        MenuNumberWord();
        (void)MenuVitalsNumber(AT_MP_MOST);
        who = rd16(menu_member_record);
        (void)MenuCapMagicPoints(who);
        take_number(menu_buttons_before + 1 + who, menu_sprite_place + who);
        MenuNumberWord();
        return MenuVitalsNumber(AT_MP);
    }

    wr16(WMADDL, TEXT + 2);
    place = rd16(rd24(menu_scratch_address_3) + AT_MP);
    wr16(menu_built_text, (u16)(place - 6));
    for (i = 0; i < BLANKS; i++) {
        wr8(WMDATA, BLANK);
    }
    wr8(WMDATA, 0);
    wr16(menu_scratch_address_1, TEXT);
    wr8(menu_scratch_bank_1, 0x7E);
    (void)MenuText();
    return place >= 6;
}

/*
 * @routine C3:0D21 MenuVitalsNumber
 * WHAT IT DOES: Writes four digits at one of the places in the list of MenuVitals.
 * HOW: The digits are the last four of the five at $F7.
 * WAITS: no.
 * Entry: Y is the offset in the list whose pointer is at $EF. Exit: carry set.
 */
bool MenuVitalsNumber(u16 y)
{
    u16 place = rd16(rd24(menu_scratch_address_3) + y);

    return MenuDigitsLastFourOfFive(place);
}

/*
 * @routine C3:0D2B MenuHasMagic
 * WHAT IT DOES: Tells if a character has a use for magic points.
 * HOW: Yes for everyone once the party owns an esper, and always for character 12; no for the
 * ones after him. For the others, yes if one of their 54 spells at $1A6E is known in full.
 * WAITS: no.
 * Entry: A's high byte as the caller has it, the character's record at $67. Exit: carry set for
 * yes; A's high byte is 0, or as it was if an esper decided it.
 */
struct r_a16_c MenuHasMagic(u16 a)
{
    enum { GOGO = 12, SPELLS = 54, KNOWN = 0xFF };
    u8 espers, who;
    u16 spell, left;

    espers = rd8(espers_owned);
    espers |= rd8(espers_owned + 1);
    espers |= rd8(espers_owned + 2);
    espers |= rd8(espers_owned + 3);
    if (espers != 0) {
        return (struct r_a16_c){ a, true };
    }
    who = rd8(zero_word + rd16(menu_member_record));
    if (who == GOGO) {
        return (struct r_a16_c){ 0, true };
    }
    if (who > GOGO) {
        return (struct r_a16_c){ 0, false };
    }
    wr8(WRMPYA, who);
    wr8(WRMPYB, SPELLS);
    spell = rd16(RDMPYL);
    for (left = SPELLS; left != 0; left--) {
        if (rd8(spells_known + spell) == KNOWN) {
            return (struct r_a16_c){ 0, true };
        }
        spell++;
    }
    return (struct r_a16_c){ 0, false };
}

/*
 * @routine C3:0D65 MenuAddBoost
 * WHAT IT DOES: Adds to a limit of hit or magic points the share that equipment gives.
 * HOW: The number is the low 14 bits; the top two choose the share by a jump table: 0 none, 1 a
 * quarter, 2 a half, 3 an eighth.
 * WAITS: no.
 * Entry: the word at $F3. Exit: the sum at $F3.
 */
void MenuAddBoost(void)
{
    u16 share;

    wr16(menu_scratch_address_1, rd16(menu_scratch_word_2) & 0x3FFF);
    share = (u16)((rd16(menu_scratch_word_2) >> 14) << 1);
    MenuBoostTable(share, rd16(menu_scratch_address_1));
}

/*
 * @routine C3:0D86 MenuBoostNone
 * WHAT IT DOES: Adds nothing to the number.
 * HOW: Goes on through the halvings with 0.
 * WAITS: no.
 * Entry: the number at $E7. Exit: the sum at $F3.
 */
void MenuBoostNone(void)
{
    MenuBoostEighth(0);
}

/*
 * @routine C3:0D87 MenuBoostEighth
 * WHAT IT DOES: Adds an eighth of the number.
 * HOW: The first of three halvings.
 * WAITS: no.
 * Entry: A is the number, which is also at $E7. Exit: the sum at $F3.
 */
void MenuBoostEighth(u16 a)
{
    MenuBoostQuarter(a >> 1);
}

/*
 * @routine C3:0D88 MenuBoostQuarter
 * WHAT IT DOES: Adds a quarter of the number.
 * HOW: The first of two halvings.
 * WAITS: no.
 * Entry: A is the number, which is also at $E7. Exit: the sum at $F3.
 */
void MenuBoostQuarter(u16 a)
{
    MenuBoostHalf(a >> 1);
}

/*
 * @routine C3:0D89 MenuBoostHalf
 * WHAT IT DOES: Adds half of the number.
 * HOW: One halving, then the sum.
 * WAITS: no.
 * Entry: A is the number, or what earlier halvings left of it; the number is at $E7. Exit: the
 * sum at $F3.
 */
void MenuBoostHalf(u16 a)
{
    wr16(menu_scratch_word_2, (u16)((a >> 1) + rd16(menu_scratch_address_1)));
}

/*
 * @routine C3:0D92 MenuLimitHitPoints
 * WHAT IT DOES: Keeps the number at $F3 to 9999.
 * HOW: Unsigned compare.
 * WAITS: no.
 * Entry: the number at $F3. Exit: the same place.
 */
void MenuLimitHitPoints(void)
{
    enum { MOST = 9999 };

    if (rd16(menu_scratch_word_2) > MOST) {
        wr16(menu_scratch_word_2, MOST);
    }
}

/*
 * @routine C3:0D9F MenuLimitMagicPoints
 * WHAT IT DOES: Keeps the number at $F3 to 999.
 * HOW: Unsigned compare.
 * WAITS: no.
 * Entry: the number at $F3. Exit: the same place.
 */
void MenuLimitMagicPoints(void)
{
    enum { MOST = 999 };

    if (rd16(menu_scratch_word_2) > MOST) {
        wr16(menu_scratch_word_2, MOST);
    }
}
