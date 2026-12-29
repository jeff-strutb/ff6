/* party_window.c: the party window at the bottom of the battle screen: hit points and gauges, a piece at a time. */
#include "battle/battle.h"
#include "battle/kefka_judgment.h"
#include "btlgfx/btlgfx_windows.h"

enum { PARTY_LINES = WINDOW_TEXT_LINES };

bool party_window_held;
PartyWindowShare party_window_share;

/*
 * @routine C1:4B28 BattleGfxFindActingLine
 * WHAT IT DOES: Finds the line of the party window that the member with the open menu is on, NO_ACTING_LINE if he is
 * on none.
 */
u8 BattleGfxFindActingLine(void)
{
    for (u8 line = 0; line < PARTY_LINES && BattleOfMenu(open_menu_member) == open_menu_member; line++) {
        if (party_window_order[line] == open_menu_member) {
            return line;
        }
    }
    return NO_ACTING_LINE;
}

/*
 * @routine C1:4A94 BattleGfxTakeLineGauge
 * WHAT IT DOES: Takes over the gauge values of the member on one line of the party window from the battle's rules. True
 * if he has a Morph gauge that is not empty: it is shown in place of the waiting one.
 */
static bool BattleGfxTakeLineGauge(u8 line)
{
    u8 member = party_window_order[line];

    if (member >= MEMBERS) {
        return false;
    }
    shown_wait_gauge[member] = member_panels[member].wait_gauge;
    shown_morph_gauge[member] = member_panels[member].morph_gauge;
    return shown_morph_gauge[member] != 0;
}

/*
 * @routine C1:4AFA BattleGfxPartyHpLine1
 * @routine C1:4B01 BattleGfxPartyHpLine2
 * @routine C1:4B0A BattleGfxPartyHpLine3
 * @routine C1:4B13 BattleGfxPartyHpLine4
 * @routine C1:44FD BattleGfxPartyStepSendLine
 * @routine C1:44FA BattleGfxPartyStepActingLine
 * @routine C1:4B3B BattleGfxPartyActingLine
 * WHAT IT DOES: The next of eight steps that keep the hit points up to date: they draw a line and ask for it to be
 * shown by turns. The last one draws the magic points of the member whose menu is open as well.
 */
static void party_hp_step(void)
{
    u8 step = party_window_share.hp_step;

    if (step % 2 == 0) {
        party_window_share.hp_line = step / 2;
        BattleGfxDrawLineHp(party_window_share.hp_line);
    } else {
        if (step / 2 == PARTY_LINES - 1) {
            u8 acting = BattleGfxFindActingLine();

            if (acting != NO_ACTING_LINE) {
                BattleGfxDrawLineMp(acting);
            }
        }
        party_window_share.hp_send = true;
    }
    party_window_share.hp_step = (u8)((step + 1) % (2 * PARTY_LINES));
}

/*
 * @routine C1:44BB BattleGfxPartyWindowStep
 * @routine C1:4AB9 BattleGfxPartyGaugeLine1
 * @routine C1:4AC7 BattleGfxPartyGaugeLine2
 * @routine C1:4AD8 BattleGfxPartyGaugeLine3
 * @routine C1:4AE9 BattleGfxPartyGaugeLine4
 * WHAT IT DOES: This frame's share of keeping the party window up to date: a line's hit points now and then, and one
 * line's gauge every time.
 * HOW: The hit points stand still while a menu opens and until the line drawn last has been shown.
 */
void BattleGfxPartyWindowStep(void)
{
    u8 line = (u8)((party_window_share.gauge_line + 1) % PARTY_LINES);

    if (!party_window_held && !party_window_share.hp_send) {
        party_hp_step();
    }
    party_window_share.gauge_line = line;
    BattleGfxDrawLineGauge(line, BattleGfxTakeLineGauge(line));
}

void party_window_start(void)
{
    party_window_held = false;
    party_window_share = (PartyWindowShare){ .hp_step = 0 };
    swordtech_bar_send = false;
    for (unsigned i = 0; i < SWORDTECH_CELLS; i++) {
        swordtech_bar_lower[i] = (Cell){ .tile = EMPTY_LETTER };
    }
}
