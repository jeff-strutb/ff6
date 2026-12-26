/* number_tiles.c: the numbers for damage and healing that come up over battlers: their tiles. */
#include "btlgfx/btlgfx_acts.h"
#include "data/btlgfx_party_tables.h"
#include <string.h>

u8 single_number_next;

enum {
    TILES_DAMAGE_DIGITS = 194,          /* of shared_battle_tiles, behind the word for a miss */
    MISS_TILES = 2,
    MISS_HALF_WIDTH = 8
};

/* A number's row of four tiles: its digits from the left on, or the word for a miss one place further in. Gives half
   the width in dots, by which it is moved to the left of the figure's middle. */
static u8 number_picture(u16 amount, Tile tiles[NUMBER_PLACES])
{
    enum { DIGIT_HALF_WIDTH = 4 };
    u8 digits[NUMBER_PLACES];
    int count = 0;

    if (amount & NUMBER_MISS) {
        memcpy(&tiles[1], &shared_battle_tiles[SHARED_TILES_MISS], MISS_TILES * sizeof(Tile));
        return MISS_HALF_WIDTH;
    }
    BattleGfxNumberDigits(amount & NUMBER_DIGITS, 0, digits);
    BattleGfxBlankLeadingZeros(0, digits);
    for (int place = 0; place < NUMBER_PLACES; place++) {
        if (digits[place] != NO_DIGIT) {
            tiles[count++] = shared_battle_tiles[TILES_DAMAGE_DIGITS + digits[place]];
        }
    }
    return (u8)(count * DIGIT_HALF_WIDTH);
}

/* Whether one of the numbers of hits in a row is still over the figure. */
static bool has_single_number(u8 figure)
{
    for (int i = 0; i < SINGLE_NUMBERS; i++) {
        if (single_numbers[i].shown && single_numbers[i].over == figure) {
            return true;
        }
    }
    return false;
}

/*
 * @routine C1:A4B0 BattleGfxShowSingleNumber
 * @routine C1:A5D8 BattleGfxCopyDigitLow
 * WHAT IT DOES: The order SHOW_NUMBER: shows one number over one battler, and his points in the window change with it.
 * HOW: Four numbers can be on the screen at once, used in turn. If the battler still has one, 8 frames go by first. An
 * order without a number only takes the old one away.
 */
Flow BattleGfxShowSingleNumber(void)
{
    enum { START, CLEARED, WAITING, BLANKED, SHOWN };
    enum { FRAMES_BETWEEN = 8, ROW_TILES = 16, FIRST_TILE = TILES_SPRITES + SPRITE_TILES_SINGLE_NUMBERS };
    FlowStep *step = FLOW_ENTER_PLAIN();
    SingleNumber *number = &single_numbers[single_number_next % SINGLE_NUMBERS];
    u16 first_tile = FIRST_TILE + single_number_next % SINGLE_NUMBERS * NUMBER_PLACES;

    switch (step->at) {
    case START:
        number->shown = false;
        number->step = 0;
        step->at = CLEARED;
        /* fall through */
    case CLEARED:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!has_single_number(shown_order->what)) {
            battle_tiles_clear(first_tile + ROW_TILES, NUMBER_PLACES);
            step->at = BLANKED;
            break;
        }
        step->at = WAITING;
        /* fall through */
    case WAITING:
        if (BattleGfxWaitFrames(FRAMES_BETWEEN) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_tiles_clear(first_tile + ROW_TILES, NUMBER_PLACES);
        step->at = BLANKED;
        break;
    }
    if (step->at == BLANKED) {
        u16 amount = shown_order->amount;
        Tile tiles[NUMBER_PLACES] = { 0 };

        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (amount == NO_NUMBER) {
            return flow_done();
        }
        number->half_width = number_picture(amount, tiles);
        number->over = shown_order->what;
        number->step = 0;
        number->heals = (amount & NUMBER_HEALS) != 0;
        number->shown = true;
        BattlePanelPointsOf(&shown_order->points, shown_order->what);
        battle_tiles_write(first_tile, tiles, NUMBER_PLACES);
        step->at = SHOWN;
    }
    if (BattleGfxFrameStep() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    single_number_next = (single_number_next + 1) % SINGLE_NUMBERS;
    return flow_done();
}

/* Whether a figure can be seen, so that a number belongs over it. */
static bool can_be_seen(u8 figure)
{
    if (figure_is_enemy(figure)) {
        return (enemies_in_battle & enemies_shown) >> enemy_of(figure) & 1;
    }
    return (members_in_battle & members_shown & members_not_hidden) >> figure & 1;
}

/*
 * @routine C1:A5F7 BattleGfxShowNumbers
 * @routine C1:A484 BattleGfxClearNumberTiles
 * @routine C1:A712 BattleGfxCopyDigitHigh
 * WHAT IT DOES: Shows the numbers of all battlers who were hit together: the next of number_sets.
 */
Flow BattleGfxShowNumbers(void)
{
    enum { START, SENDING };
    enum { NUMBERS_IN_ROW = 4, ROW_TILES = 32, TILES = 96 };
    static Tile tiles[TILES];           /* being sent */
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START: {
        const u16 *amounts = number_sets[number_row % NUMBER_SETS];

        number_row++;
        numbers_ready = false;
        memset(tiles, 0, sizeof tiles);
        for (u8 figure = 0; figure < BATTLERS; figure++) {
            ShownNumber *number = &shown_numbers[figure];
            int place = figure % NUMBERS_IN_ROW * NUMBER_PLACES + figure / NUMBERS_IN_ROW * ROW_TILES;

            *number = (ShownNumber){ 0 };
            if (amounts[figure] != NO_NUMBER) {
                number->half_width = number_picture(amounts[figure], &tiles[place]);
                number->heals = (amounts[figure] & NUMBER_HEALS) != 0;
                number->shown = can_be_seen(figure);
            }
        }
        step->at = SENDING;
    }
        /* fall through */
    case SENDING:
        if (BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_NUMBERS, tiles, TILES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        numbers_ready = true;
    }
    return flow_done();
}
