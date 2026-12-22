/* The battle's SwdTech bar: numbers that light up one after the other while it fills. */
#include "ff6.h"

enum {
    MENU_SWORDTECH_CLOSING = 0x36,
    BAR_PIECES = 4,
    BAR_COLOUR = 0x35,
    PIECE_FULL = VER(0xF8, 0x18),
    PIECE_EMPTY = VER(0xF0, 0x10),
    NUMBER_REACHED = 0x29
};

/*
 * @routine C1:7D22 BattleGfxSwordTechBar
 * WHAT IT DOES: One frame of the SwdTech bar: fills it, lights the numbers it has reached,
 * draws it, and takes the technique when A is pressed.
 * HOW: The bar ($7B82) grows by one every fourth frame; 32 steps are one technique. Past the last
 * one the member knows ($2020 is how many beyond the first) it starts again from nothing. The
 * bar is eight pieces: the first four are the first half of the bar, the others the second.
 * When the menu is asked to close the state is set, but the frame is still worked through.
 * WAITS: no.
 * Entry: the high byte of A goes into an index. Exit: A the last value stored.
 */
struct r_a16_c BattleGfxSwordTechBar(u16 a)
{
    struct r_x16_y16_c drawn;
    u16 colour;
    u16 number;
    u8 reached;

    wr8(battle_menu_open, 0);
    wr8(hand_cursors, 0);
    if (rd8(menu_close_asked) != 0) {
        wr8(menu_steps, MENU_SWORDTECH_CLOSING);
    }
    if (rd8(battle_pad_repeating) & 0x80) {
        struct r_y16_c record;
        u8 filled;
        u8 member;

        inc8(sound_chosen_asked);
        record = BattleGfxCommandRecord(a);
        filled = rd8(swordtech_bar);
        wr8(command_records + 2 + record.y, filled >> 5);
        member = rd8(menu_member);
        wr8(command_records + record.y, member);
        inc8(command_records_filled);
        inc8(menu_close_asked);
        return (struct r_a16_c){W(HI(a), member), (filled & 0x10) != 0};
    }
    if (rd8(battle_pad_new + 1) & 0x80) {
        inc8(sound_chosen_asked);
        return BattleGfxStepCloseSwdTech();
    }

    /* the numbers the member knows in one colour, the rest in the next one of the table */
    colour = W(HI(a), 7 - rd8(swordtechs_beyond_first));
    for (number = 0; number != 0x10; number += 2) {
        wr8(swordtech_bar_upper + 1 + number, rd8(tech_figure_colors + colour));
        colour++;
    }
    wr8(battle_nmi_scratch_6, (u8)(rd8(swordtechs_beyond_first) + 1));
    if ((rd8(battle_clock) & 3) == 0) {
        inc8(swordtech_bar);
    }
    reached = rd8(swordtech_bar) >> 5;
    if (reached == rd8(battle_nmi_scratch_6)) {
        reached = 0;
        wr8(swordtech_bar, 0);
    }
    wr8(battle_nmi_scratch_6, reached + 1);
    number = 0;
    do {
        wr8(swordtech_bar_upper + 1 + number, NUMBER_REACHED);
        number += 2;
    } while (dec8(battle_nmi_scratch_6) != 0);

    if (rd8(swordtech_bar) & 0x80) {
        u16 next = BattleGfxDrawSwordTechPlain(PIECE_FULL, number, 0);

        drawn = BattleGfxDrawSwordTechPart(rd8(swordtech_bar), next);
    } else {
        drawn = BattleGfxDrawSwordTechPart(rd8(swordtech_bar), 0);
        (void)BattleGfxDrawSwordTechPlain(PIECE_EMPTY, drawn.x, drawn.y);
    }
    inc8(swordtech_bar_send);
    return (struct r_a16_c){BAR_COLOUR, drawn.c};
}

/*
 * @routine C1:7DCB BattleGfxDrawSwordTechPart
 * WHAT IT DOES: Draws the half of the SwdTech bar that is being filled.
 * HOW: Four tiles by the filling, in steps of four, from the table of bars in the ROM.
 * WAITS: no.
 * Entry: A the filling, bit 7 without effect; the high byte goes into the index. Y the place in
 * the tiles at $7A73. Exit: X the place in the table, Y the place behind the tiles, carry clear.
 */
struct r_x16_y16_c BattleGfxDrawSwordTechPart(u16 a, u16 y)
{
    u16 piece = W(HI(a), a & 0x7C);

    wr8(battle_nmi_scratch_6, BAR_PIECES);
    do {
        wr8(swordtech_bar_lower + y, rd8(gauge_tiles + piece));
        wr8(swordtech_bar_lower + 1 + y, BAR_COLOUR);
        piece++;
        y += 2;
    } while (dec8(battle_nmi_scratch_6) != 0);
    return (struct r_x16_y16_c){piece, y, false};
}

/*
 * @routine C1:7DEA BattleGfxDrawSwordTechPlain
 * WHAT IT DOES: Draws the half of the SwdTech bar that is all full or all empty.
 * HOW: The same tile four times. X is counted along for nothing.
 * WAITS: no.
 * Entry: A the tile, Y the place in the tiles at $7A73. Exit: Y the place behind them.
 */
u16 BattleGfxDrawSwordTechPlain(u8 a, u16 x, u16 y)
{
    (void)x;
    wr8(battle_nmi_scratch_6, a);
    wr8(battle_nmi_scratch_7, BAR_PIECES);
    do {
        wr8(swordtech_bar_lower + y, rd8(battle_nmi_scratch_6));
        wr8(swordtech_bar_lower + 1 + y, BAR_COLOUR);
        y += 2;
    } while (dec8(battle_nmi_scratch_7) != 0);
    return y;
}
