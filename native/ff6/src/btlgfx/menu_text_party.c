/* menu_text_party.c: what the party window shows of each member: name, points, gauges. */
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_targets.h"
#include "data/btlgfx_menus_tables.h"

#define DIGIT_ZERO VER(0xB4, 0x53)
enum { GAUGE_MIDDLE_TILES = 4, GAUGE_TILES = GAUGE_MIDDLE_TILES + 2 };
enum { HP_DIGITS = NUMBER_PLACES, MP_DIGITS = 3 };

u8 shown_wait_gauge[MEMBERS];
u8 shown_morph_gauge[MEMBERS];

/*
 * @routine C1:6851 BattleGfxTextGauge
 * WHAT IT DOES: Draws a gauge of six tiles: two ends and four between them. filled: 0 to 255.
 */
static void BattleGfxTextGauge(TextPen *pen, u8 filled)
{
    enum { VALUES_TO_A_FILLING = 256 / GAUGE_FILLINGS };
    const int LEFT_END = VER(0xF9, 0x19);
    const int RIGHT_END = VER(0xFA, 0x1A);

    BattleGfxPutTile(pen, LEFT_END);
    for (u8 n = 0; n < GAUGE_MIDDLE_TILES; n++) {
        BattleGfxPutTile(pen, gauge_tiles[filled / VALUES_TO_A_FILLING][n]);
    }
    BattleGfxPutTile(pen, RIGHT_END);
}

/*
 * @routine C1:6972 BattleGfxTextFourDigits
 * @routine C1:692E BattleGfxDigitsBlank
 * WHAT IT DOES: Writes hit points with four digits, blanks for leading zeros.
 */
static void BattleGfxTextFourDigits(TextPen *pen, u16 points)
{
    u8 digits[NUMBER_PLACES];

    BattleGfxNumberDigits(points, DIGIT_ZERO, digits);
    BattleGfxBlankLeadingZeros(DIGIT_ZERO, digits);
    for (u8 place = 0; place < NUMBER_PLACES; place++) {
        BattleGfxPutTile(pen, digits[place]);
    }
}

/*
 * @routine C1:6981 BattleGfxTextThreeDigits
 * @routine C1:6946 BattleGfxDigitsBlankSpecial
 * @routine C1:695E BattleGfxReplaceLeadingZeros
 * WHAT IT DOES: Writes magic points with three digits, a tile of their own for leading zeros.
 */
static void BattleGfxTextThreeDigits(TextPen *pen, u16 points)
{
    const int NO_DIGIT_HERE = VER(0xC8, 0x67);
    u8 digits[NUMBER_PLACES];
    bool leading = true;

    BattleGfxNumberDigits(points, DIGIT_ZERO, digits);
    for (u8 place = NUMBER_PLACES - MP_DIGITS; place < NUMBER_PLACES; place++) {
        leading = leading && digits[place] == DIGIT_ZERO && place != NUMBER_PLACES - 1;
        BattleGfxPutTile(pen, leading ? NO_DIGIT_HERE : digits[place]);
    }
}

/*
 * @routine C1:686F BattleGfxTextMemberGaugeOrMostHp
 * WHAT IT DOES: Shows a member's waiting gauge, or, with gauges switched off, a stroke and the most hit points he can
 * have. A full gauge has a colour of its own.
 */
static void BattleGfxTextMemberGaugeOrMostHp(TextPen *pen, u8 member)
{
    enum { FULL = 0xFF, STROKE = 0xCE };

    if (gauges_on) {
        u8 palette = pen->palette;

        pen->palette = shown_wait_gauge[member] == FULL ? TEXT_YELLOW : TEXT_GAUGE;
        BattleGfxTextGauge(pen, shown_wait_gauge[member]);
        pen->palette = palette;
    } else {
        BattleGfxPutTile(pen, STROKE);
        BattleGfxTextFourDigits(pen, member_panels[member].hp_most);
        BattleGfxTextBlanks(pen, 1);
    }
}

/*
 * @routine C1:67BF BattleGfxTextPartyLine
 * @routine C1:67B2 BattleGfxTextPartyLine1
 * @routine C1:67B5 BattleGfxTextPartyLine2
 * @routine C1:67B9 BattleGfxTextPartyLine3
 * @routine C1:67BD BattleGfxTextPartyLine4
 * @routine C1:6802 BattleGfxTextMember
 * @routine C1:67E8 BattleGfxTextMember1
 * @routine C1:67EF BattleGfxTextMember2
 * @routine C1:67F6 BattleGfxTextMember3
 * @routine C1:67FD BattleGfxTextMember4
 * @routine C1:682C BattleGfxTextMemberName
 * @routine C1:683E BattleGfxTextMemberHp
 * @routine C1:684B BattleGfxTextMemberGaugeA
 * @routine C1:68A4 BattleGfxTextMemberMp
 * @routine C1:6929 BattleGfxTextMemberMostMp
 * WHAT IT DOES: Shows something of the member on a line of the party window, or as many blanks when nobody is there.
 */
void BattleGfxTextPartyLine(TextPen *pen, u8 line, MemberText what)
{
    static const u8 cells[] = {
        [SHOWS_NAME] = NAME_LETTERS, [SHOWS_HP] = HP_DIGITS, [SHOWS_GAUGE] = GAUGE_TILES,
        [SHOWS_MP] = MP_DIGITS, [SHOWS_MOST_MP] = MP_DIGITS, [SHOWS_MORPH_GAUGE] = GAUGE_TILES
    };
    u8 member = party_window_order[line];

    if (member == NOBODY) {
        BattleGfxTextBlanks(pen, cells[what]);
        return;
    }
    switch (what) {
    case SHOWS_NAME:
        BattleGfxTextLetters(pen, member_looks[member].name, NAME_LETTERS);
        break;
    case SHOWS_HP:
        BattleGfxTextFourDigits(pen, member_panels[member].hp);
        break;
    case SHOWS_GAUGE:
        BattleGfxTextMemberGaugeOrMostHp(pen, member);
        break;
    case SHOWS_MP:
        BattleGfxTextThreeDigits(pen, member_panels[member].mp);
        break;
    case SHOWS_MOST_MP:
        BattleGfxTextThreeDigits(pen, member_panels[member].mp_most);
        break;
    case SHOWS_MORPH_GAUGE:
        BattleGfxTextGauge(pen, shown_morph_gauge[member]);
        break;
    }
}
