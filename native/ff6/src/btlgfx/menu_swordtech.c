/* menu_swordtech.c: the battle's SwdTech bar: numbers that light up one after the other while it fills. */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "btlgfx/btlgfx_windows.h"
#include "input/pads.h"

enum { STEPS_TO_A_TECHNIQUE = 32, HALF_PIECES = SWORDTECH_CELLS / 2 };

static u8 swordtech_bar;                /* $7B82: how far it is filled, of 256 */

/* It begins empty. */
void swordtech_bar_start(void)
{
    swordtech_bar = 0;
}

static void put_piece(u8 piece, u8 letter)
{
    swordtech_bar_lower[piece] = (Cell){ .tile = (u16)(LETTERS_FONT + letter), .palette = TEXT_GAUGE, .priority = 1 };
}

/*
 * @routine C1:7DCB BattleGfxDrawSwordTechPart
 * @routine C1:7DEA BattleGfxDrawSwordTechPlain
 * WHAT IT DOES: Draws the bar: one half is being filled, the other is all full or all empty.
 */
static void draw_bar(void)
{
    enum { HALF = 4 * STEPS_TO_A_TECHNIQUE };
    const int PIECE_FULL = VER(0xF8, 0x18);
    const int PIECE_EMPTY = VER(0xF0, 0x10);
    const u8 *part = gauge_tiles[swordtech_bar % HALF * GAUGE_FILLINGS / HALF];
    bool second_half = swordtech_bar >= HALF;

    for (u8 i = 0; i < HALF_PIECES; i++) {
        put_piece(i, second_half ? PIECE_FULL : part[i]);
        put_piece((u8)(HALF_PIECES + i), second_half ? part[i] : PIECE_EMPTY);
    }
}

/*
 * @routine C1:7D22 BattleGfxSwordTechBar
 * WHAT IT DOES: One frame of the SwdTech bar: fills it, lights the numbers it has reached, draws
 * it, and takes the technique when A is pressed.
 * HOW: The bar grows by one every fourth frame; 32 steps are one technique. Past the last one the
 * member knows it starts again from nothing. The clock of the battle goes on meanwhile.
 */
void BattleGfxSwordTechBar(void)
{
    enum { FRAMES_TO_A_STEP = 4 };
    u8 reached;

    battle_menu_open = false;
    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = MENU_STEP_CLOSE_SWORDTECH;
        return;
    }
    if (buttons.repeating & BUTTON_A) {
        sound_asks.chosen = true;
        BattleGfxCommandRecord()->first.what = swordtech_bar / STEPS_TO_A_TECHNIQUE;
        menu_order_given();
        return;
    }
    if (buttons.pressed & BUTTON_B) {
        sound_asks.chosen = true;
        menu_step_now(MENU_STEP_CLOSE_SWORDTECH);
        return;
    }

    if (battle_frames % FRAMES_TO_A_STEP == 0) {
        swordtech_bar++;
    }
    reached = swordtech_bar / STEPS_TO_A_TECHNIQUE;
    if (reached == swordtechs_known) {
        reached = 0;
        swordtech_bar = 0;
    }
    for (u8 technique = 0; technique < SWORDTECH_CELLS; technique++) {
        drawn_tech_scale[1][SWORDTECH_COLUMN + technique].palette =
            technique <= reached ? ROW_MARKED : tech_figure_colors[SWORDTECH_CELLS - swordtechs_known + technique];
    }
    draw_bar();
    swordtech_bar_send = true;
}
