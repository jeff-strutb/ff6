/* party_window_send.c: the party window's share of each frame: one gauge, and one line of hit points if it has changed.
   The window stands at three places of the text layer's map, for the main window, the commands and the side windows, so
   everything goes there three times. */
#include "btlgfx/btlgfx_party.h"
#include "btlgfx/btlgfx_windows.h"

Cell swordtech_bar_lower[SWORDTECH_CELLS];
bool swordtech_bar_send;

enum {
    PAGES = 3, PAGE_ROWS = 8,
    HP_COLUMN = 21, HP_CELLS = 4, GAUGE_COLUMN = 25, GAUGE_CELLS = 6
};

/* The letters of a party window's line, whose upper cells never change, into all three windows. */
static void put_in_pages(const Cell *cells, u8 count, u8 column, u8 line)
{
    for (u8 page = 0; page < PAGES; page++) {
        battle_map_put(&battle_map_3, column, (u8)(WINDOW_ROWS + page * PAGE_ROWS + 2 * line + 1), count, 1, cells);
    }
}

/*
 * @routine C2:AC84 BattleGfxSendGauge1
 * @routine C2:ACBD BattleGfxSendGauge2
 * @routine C2:ACF6 BattleGfxSendGauge3
 * @routine C2:AD2F BattleGfxSendGauge4
 * WHAT IT DOES: Shows one line's gauge.
 */
static void party_gauge_send(u8 line)
{
    put_in_pages(drawn_party_gauges[2 * line + 1], GAUGE_CELLS, GAUGE_COLUMN, line);
}

/*
 * @routine C2:AD65 BattleGfxSendHitPoints
 * WHAT IT DOES: Shows the line of hit points that was drawn last, if it waits for that.
 */
static void BattleGfxSendHitPoints(void)
{
    if (party_window_share.hp_send) {
        party_window_share.hp_send = false;
        put_in_pages(drawn_party_hp[2 * party_window_share.hp_line + 1], HP_CELLS, HP_COLUMN,
                     party_window_share.hp_line);
    }
}

/* The figures and the bar of the SwdTech window. */
static void swordtech_bar_show(void)
{
    enum { FIGURES_ROW = WINDOW_ROWS + 17, BAR_ROW = WINDOW_ROWS + 19, BAR_COLUMN = 4 };

    battle_map_put(&battle_map_3, BAR_COLUMN, FIGURES_ROW, SWORDTECH_CELLS, 1, &drawn_tech_scale[1][SWORDTECH_COLUMN]);
    battle_map_put(&battle_map_3, BAR_COLUMN, BAR_ROW, SWORDTECH_CELLS, 1, swordtech_bar_lower);
}

/*
 * @routine C2:AB8A BattleGfxSendPartyWindow
 * WHAT IT DOES: Shows what may have changed: the esper's or the spell's name and its cost, the SwdTech bar if it was
 * drawn, and one line's gauge with a line of hit points.
 * HOW: The gauge is the one before that drawn last. In a frame in which a window's row went to the map the frame count
 * picks it, so that none is left out for as long as rows are sent.
 */
void BattleGfxSendPartyWindow(void)
{
    enum { LABEL_COLUMN = 23, NAME_ROW = WINDOW_ROWS + 21 };
    const int NUMBER_ROW = WINDOW_ROWS + VER(23, 25);
    u8 line = (u8)((party_window_share.gauge_line + WINDOW_TEXT_LINES - 1) % WINDOW_TEXT_LINES);

    battle_map_put(&battle_map_1, LABEL_COLUMN, NAME_ROW, LABEL_CELLS, 1, name_line_cells);
    battle_map_put(&battle_map_1, LABEL_COLUMN, NUMBER_ROW, LABEL_CELLS, 1, number_line_cells);

    if (swordtech_bar_send) {
        swordtech_bar_send = false;
        swordtech_bar_show();
    }
    if (window_row_sent) {
        window_row_sent = false;
        line = (u8)(display_frame_count / 2 % WINDOW_TEXT_LINES);
    }
    party_gauge_send(line);
    BattleGfxSendHitPoints();
}
