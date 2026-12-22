/* The party window at the bottom of the battle screen: hit points and gauges, a piece at a time. */
#include "ff6.h"

enum {
    PARTY_LINES = 4,
    TEXT_LINE_BOTH_HP = 0x0A,   /* and the three after it: one line's hit points and maximum */
    TEXT_LINE_HP = 0x0E,        /* and the three after it: one line's hit points */
    TEXT_LINE_GAUGE = 0x12,     /* and the three after it: one line's waiting gauge */
    MORPH_GAUGE = 4             /* added to these: the Morph gauge in its place */
};

/* Works out and draws the gauge of one line. */
static u16 draw_line_gauge(u16 a, u8 line)
{
    a = BattleGfxTakeLineGauge(a);
    return BattleGfxDrawText(W(HI(a), LO(a) + TEXT_LINE_GAUGE + line));
}

/*
 * @routine C1:44BB BattleGfxPartyWindowStep
 * WHAT IT DOES: This frame's share of keeping the party window up to date: a line's hit
 * points now and then, and one line's gauge every time.
 * HOW: Unless a menu is opening ($7B98) or the last drawn line has not been sent, takes
 * the next of eight steps from the table at C1:44EA; they draw a line and ask for its
 * transfer by turns. Then the next of four from C1:44E2 draws one gauge.
 * WAITS: no.
 * Entry: the high byte of A goes into the table indexes; it is 0.
 * Exit: A as the gauge's step left it.
 */
u16 BattleGfxPartyWindowStep(u16 a)
{
    u8 held = rd8(party_window_held);
    u8 step;
    u16 index;

    held |= rd8(VER(party_hp_send_asked, jp_party_hp_send_asked));
    a = W(HI(a), held);
    if (held == 0) {
        index = W(HI(a), rd8(party_hp_step) << 1);
        a = BattleGfxPartyHpStepTable(index, index);
        step = (u8)(rd8(party_hp_step) + 1) & 7;
        wr8(party_hp_step, step);
    }
    step = (u8)(rd8(party_gauge_step) + 1) & 3;
    wr8(party_gauge_step, step);
    index = W(HI(a), step << 1);
    return BattleGfxPartyGaugeLineTable(index, index);
}

/*
 * @routine C1:44FA BattleGfxPartyStepActingLine
 * WHAT IT DOES: The last of the eight steps: draws the hit points and maximum of the
 * member whose menu is open, and asks for the last line's transfer.
 * HOW: Draws, then runs into the step that asks.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyStepActingLine(void)
{
    u16 a = BattleGfxPartyActingLine();

    BattleGfxPartyStepSendLine();
    return a;
}

/*
 * @routine C1:44FD BattleGfxPartyStepSendLine
 * WHAT IT DOES: The steps between the drawing ones: asks for the line just drawn to be
 * sent to video memory.
 * HOW: Raises a flag; which line it is stands at $7B9D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; A is kept.
 */
void BattleGfxPartyStepSendLine(void)
{
    inc8(VER(party_hp_send_asked, jp_party_hp_send_asked));
}

/*
 * @routine C1:4A94 BattleGfxTakeLineGauge
 * WHAT IT DOES: Takes over the three gauge values of the member on one line of the party
 * window from the battle program, and says which gauge to draw.
 * HOW: Copies the waiting gauge, the Morph gauge and the third value at $202A. A Morph
 * gauge that is not empty is shown in place of the waiting one.
 * WAITS: no.
 * Entry: the line, all 16 bits. Exit: 4 for the Morph gauge, 0 for the waiting gauge or
 * an empty line.
 */
u16 BattleGfxTakeLineGauge(u16 a)
{
    u8 member = rd8(party_window_order + a);
    u16 m;

    if (member & 0x80) {
        return 0;
    }
    m = W(HI(a), member & 3);
    wr8(shown_wait_gauge + m, rd8(member_wait_gauge + m));
    wr8(shown_morph_gauge + m, rd8(member_morph_gauge + m));
    wr8(third_gauges + m, rd8(member_countdown + m));
    if (rd8(member_morph_gauge + m) == 0) {
        return 0;
    }
    return W(HI(a), MORPH_GAUGE);
}

/*
 * @routine C1:4AB9 BattleGfxPartyGaugeLine1
 * WHAT IT DOES: Draws the gauge on the first line and marks it as the one to send.
 * HOW: Text $12, or $16 for a Morph gauge.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyGaugeLine1(void)
{
    u16 a = draw_line_gauge(0, 0);

    wr8(party_gauge_line, 0);
    return a;
}

/*
 * @routine C1:4AC7 BattleGfxPartyGaugeLine2
 * WHAT IT DOES: Draws the gauge on the second line and marks it as the one to send.
 * HOW: Text $13, or $17 for a Morph gauge.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 1.
 */
u16 BattleGfxPartyGaugeLine2(u16 a)
{
    a = draw_line_gauge(W(HI(a), 1), 1);
    wr8(party_gauge_line, 1);
    return W(HI(a), 1);
}

/*
 * @routine C1:4AD8 BattleGfxPartyGaugeLine3
 * WHAT IT DOES: Draws the gauge on the third line and marks it as the one to send.
 * HOW: Text $14, or $18 for a Morph gauge.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 2.
 */
u16 BattleGfxPartyGaugeLine3(u16 a)
{
    a = draw_line_gauge(W(HI(a), 2), 2);
    wr8(party_gauge_line, 2);
    return W(HI(a), 2);
}

/*
 * @routine C1:4AE9 BattleGfxPartyGaugeLine4
 * WHAT IT DOES: Draws the gauge on the fourth line and marks it as the one to send.
 * HOW: Text $15, or $19 for a Morph gauge.
 * WAITS: no.
 * Entry: the high byte of A is 0. Exit: 3.
 */
u16 BattleGfxPartyGaugeLine4(u16 a)
{
    a = draw_line_gauge(W(HI(a), 3), 3);
    wr8(party_gauge_line, 3);
    return W(HI(a), 3);
}

/*
 * @routine C1:4AFA BattleGfxPartyHpLine1
 * WHAT IT DOES: Draws the hit points on the first line and notes the line for sending.
 * HOW: Text $0E.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyHpLine1(u16 a)
{
    wr8(party_hp_line, 0);
    return BattleGfxDrawText(W(HI(a), TEXT_LINE_HP));
}

/*
 * @routine C1:4B01 BattleGfxPartyHpLine2
 * WHAT IT DOES: Draws the hit points on the second line and notes the line for sending.
 * HOW: Text $0F.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyHpLine2(u16 a)
{
    wr8(party_hp_line, 1);
    return BattleGfxDrawText(W(HI(a), TEXT_LINE_HP + 1));
}

/*
 * @routine C1:4B0A BattleGfxPartyHpLine3
 * WHAT IT DOES: Draws the hit points on the third line and notes the line for sending.
 * HOW: Text $10.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyHpLine3(u16 a)
{
    wr8(party_hp_line, 2);
    return BattleGfxDrawText(W(HI(a), TEXT_LINE_HP + 2));
}

/*
 * @routine C1:4B13 BattleGfxPartyHpLine4
 * WHAT IT DOES: Draws the hit points on the fourth line and notes the line for sending.
 * HOW: Text $11.
 * WAITS: no.
 * Entry: the high byte of A is passed on. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyHpLine4(u16 a)
{
    wr8(party_hp_line, 3);
    return BattleGfxDrawText(W(HI(a), TEXT_LINE_HP + 3));
}

/*
 * @routine C1:4B1A BattleGfxDrawText
 * WHAT IT DOES: Draws one of the fixed texts into its place in work RAM.
 * HOW: Loads the text and its place, then runs the text through the menu font.
 * WAITS: no.
 * Entry: the text's number. Exit: A as the drawing left it.
 */
u16 BattleGfxDrawText(u16 a)
{
    a = BattleGfxLoadText(a);
    return BattleGfxDrawWindowText(a);
}

/*
 * @routine C1:4B28 BattleGfxFindActingLine
 * WHAT IT DOES: Finds the line of the party window that the member with the open menu is on.
 * HOW: Looks through the four bytes at $64D6; if he is not there the first line stands in.
 * WAITS: no.
 * Entry: nothing. Exit: X the line, 0 to 3; A the member, or 0 if not found.
 */
struct r_a16_x16 BattleGfxFindActingLine(void)
{
    u8 member = rd8(menu_member);

    for (u16 line = 0; line != PARTY_LINES; line++) {
        if (rd8(party_window_order + line) == member) {
            return (struct r_a16_x16){ member, line };
        }
    }
    return (struct r_a16_x16){ 0, 0 };
}

/*
 * @routine C1:4B3B BattleGfxPartyActingLine
 * WHAT IT DOES: Draws hit points and maximum of the member whose menu is open.
 * HOW: Texts $0A to $0D, one for each line.
 * WAITS: no.
 * Entry: nothing. Exit: A as the drawing left it.
 */
u16 BattleGfxPartyActingLine(void)
{
    struct r_a16_x16 acting = BattleGfxFindActingLine();
    u16 a = BattleGfxLoadText(W(HI(acting.a), acting.x + TEXT_LINE_BOTH_HP));

    return BattleGfxDrawWindowText(a);
}
