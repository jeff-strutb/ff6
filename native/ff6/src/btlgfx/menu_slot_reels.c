/*
 * menu_slot_reels.c: the battle's Slot command: three reels, stopped one after the other by A.
 *
 * Each reel is 16 symbols of 16 lines and turns by four lines a frame. A asks the next reel to stop, which it does at a
 * whole symbol. The outcome is steered: when the first is asked to stop luck is drawn, and each symbol has bits in it
 * that must be clear for the reels to agree. If they are, the second and third reel may slip on by up to four symbols
 * to match the first; if not, the third one never stops on a match.
 */
#include "battle/battle_script.h"
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_targets.h"
#include "input/pads.h"
#include "video/picture.h"

enum { SYMBOL_LINES = 16, SLIPS = 4, TURN = 4 };

typedef enum { STOPS_ANYWHERE, STOPS_ON, STOPS_NOT_ON } ReelAim;

typedef struct Reel {
    u8 place;                           /* $7B8C: the line of the reel that stands in the middle of the window */
    u8 place_shown;
    bool asked;                         /* $7B92: to stop at the next whole symbol */
    bool stopped;                       /* $7B8F */
    ReelAim aim;                        /* $617B, $617C: where it is to stop */
    u8 symbol;
} Reel;
static Reel reels[REELS];
static u8 slips_left;                   /* $617D: symbols the reels may still go on to meet their aim */
static u8 luck;                         /* $6179 */

/* All three turn again, from their first place. */
void slot_reels_start(void)
{
    for (u8 reel = 0; reel < REELS; reel++) {
        reels[reel] = (Reel){ 0 };
    }
    slips_left = 0;
    luck = 0;
}

/*
 * @routine C1:7EE4 BattleGfxFirstReelSymbol
 * @routine C1:7EEF BattleGfxSecondReelSymbol
 * @routine C1:7EFA BattleGfxThirdReelSymbol
 * WHAT IT DOES: The symbol a reel shows.
 */
static u8 reel_symbol(u8 reel)
{
    return slot_reels[reel][reels[reel].place / SYMBOL_LINES];
}

/* Whether the luck that was drawn lets the reels agree on this symbol. */
static bool lucky(u8 symbol)
{
    return !(luck & slot_luck_masks[symbol]);
}

/* A for the first time: draws the luck. In some battles symbol 0 has none. */
static void ask_first_reel(void)
{
    enum { NEVER_SYMBOL_0 = 0x3C };

    luck = BattleGfxRandom();
    if (battle_record.no_reel_luck) {
        luck |= NEVER_SYMBOL_0;
    }
    reels[0].asked = true;
}

/* The second reel is to stop: on the first one's symbol with luck, anywhere without. */
static void ask_second_reel(void)
{
    u8 symbol = reel_symbol(0);

    if (lucky(symbol)) {
        reels[1].aim = STOPS_ON;
        reels[1].symbol = symbol;
        slips_left = SLIPS;
    }
    reels[1].asked = true;
}

/* The third reel is to stop: anywhere when the first two differ, else by luck on their symbol or on any but theirs. */
static void ask_third_reel(void)
{
    u8 symbol = reel_symbol(1);

    if (symbol == reel_symbol(0)) {
        reels[2].symbol = symbol;
        if (lucky(symbol)) {
            reels[2].aim = STOPS_ON;
            slips_left = SLIPS;
        } else {
            reels[2].aim = STOPS_NOT_ON;
        }
    }
    reels[2].asked = true;
}

/* Four lines of a reel. Asked to stop it does so at a whole symbol, but slips on past a wrong one while it may. */
static void turn_reel(u8 number)
{
    Reel *reel = &reels[number];

    if (reel->stopped) {
        return;
    }
    reel->place = (u8)(reel->place - TURN);
    if (!reel->asked || reel->place % SYMBOL_LINES != 0) {
        return;
    }
    if (reel->aim == STOPS_NOT_ON && reel_symbol(number) == reel->symbol) {
        return;
    }
    if (reel->aim == STOPS_ON && reel_symbol(number) != reel->symbol && slips_left != 0) {
        slips_left--;
        return;
    }
    reel->stopped = true;
}

bool slot_reels_asked(void)
{
    return reels[0].asked;
}

bool slot_reels_stand(void)
{
    return reels[REELS - 1].asked && reels[REELS - 1].stopped;
}

/* A: stops the next reel once the one before it stands. True when all three do: then what they show is the order. */
static bool stop_next_reel(void)
{
    if (!reels[0].asked) {
        ask_first_reel();
    } else if (!reels[1].asked) {
        if (reels[0].stopped) {
            ask_second_reel();
        }
    } else if (!reels[2].asked) {
        if (reels[1].stopped) {
            ask_third_reel();
        }
    } else if (reels[2].stopped) {
        BattleGfxCommandRecord()->first.what = BattleGfxSlotOutcome(reel_symbol(0), reel_symbol(1), reel_symbol(2));
        menu_order_given();
        return true;
    }
    return false;
}

/*
 * @routine C1:7F05 BattleGfxSlotReels
 * WHAT IT DOES: One frame of the Slot command: A stops the next reel or takes the outcome, B
 * leaves as long as no reel has been asked to stop, and the reels turn.
 */
void BattleGfxSlotReels(void)
{
    battle_menu_hand.shown = false;
    if (menu_close_asked) {
        menu_steps[0] = MENU_STEP_SHUT_SLOTS;
        return;
    }
    if (buttons.repeating & BUTTON_A) {
        sound_asks.chosen = true;
        if (stop_next_reel()) {
            return;
        }
    }
    if ((buttons.pressed & BUTTON_B) && !reels[0].asked) {
        sound_asks.chosen = true;
        menu_step_now(MENU_STEP_SHUT_SLOTS);
        return;
    }
    for (u8 reel = 0; reel < REELS; reel++) {
        reels[reel].place_shown = reels[reel].place;
        turn_reel(reel);
    }
}

/* A symbol's picture, 4 cells by 2, in the map of layer 1. */
static void put_symbol(u8 symbol, u8 column, u8 row)
{
    enum { CELLS_ACROSS = 4, CELLS_DOWN = 2, TILES_TO_A_ROW = 16 };
    Cell cells[CELLS_DOWN][CELLS_ACROSS];

    for (u8 down = 0; down < CELLS_DOWN; down++) {
        for (u8 across = 0; across < CELLS_ACROSS; across++) {
            cells[down][across] = slot_picture_cells[symbol];
            cells[down][across].tile += (u16)(TILES_SPRITES + down * TILES_TO_A_ROW + across);
        }
    }
    battle_map_put(&battle_map_1, column, row, CELLS_ACROSS, CELLS_DOWN, &cells[0][0]);
}

/*
 * @routine C1:4903 BattleGfxDrawSlotReel
 * WHAT IT DOES: Shows the reels where they stand: of each the pictures that are in the window, and
 * the scroll of the columns they are in.
 * HOW: The window is three pictures high, so parts of four can be seen. They are drawn from the
 * upper edge of the windows' rows on, and the columns are moved up by the lines of the first that
 * have gone out of sight.
 */
void slot_reels_show(void)
{
    enum { PICTURES_SEEN = 4, REEL_WIDTH = 4, EMPTY_ROW = WINDOW_ROWS + 16 };
    static const u8 reel_columns[REELS] = { 9, 14, 19 };        /* on the screen */
    Layer *layer = &picture.layer[LAYER_1];

    layer->by_column = slots_open;
    if (!slots_open) {
        return;
    }
    for (u8 column = 0; column < SCREEN_COLUMNS; column++) {
        layer->column_scroll_y[column] = EMPTY_ROW * 8 - (LIST_FIRST_LINE + 1);
    }
    for (u8 reel = 0; reel < REELS; reel++) {
        u8 top = (u8)(reels[reel].place_shown - SYMBOL_LINES);  /* the middle picture is the second */
        u8 map_column = (u8)(REEL_COLUMNS + reel_columns[reel]);

        for (u8 i = 0; i < PICTURES_SEEN; i++) {
            u8 symbol = slot_reels[reel][(top / SYMBOL_LINES + i) % REEL_SYMBOLS];

            put_symbol(symbol, map_column, (u8)(WINDOW_ROWS + 2 * i));
        }
        for (u8 i = 0; i < REEL_WIDTH; i++) {
            layer->column_scroll_y[reel_columns[reel] + i] =
                (s16)(WINDOW_ROWS * 8 + top % SYMBOL_LINES - (LIST_FIRST_LINE + 1));
        }
    }
}
