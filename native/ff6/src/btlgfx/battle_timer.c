/* battle_timer.c: the event timer as a battle shows it: minutes and seconds under the picture. */
#include "btlgfx/btlgfx_party.h"
#include "field/field_events.h"

enum { TIMER_CELLS = 5, TIMER_COLUMN = 4, TIMER_ROW = WINDOW_ROWS + 7 };
enum { TIMER_BLANK = 0xFF };
#define TIMER_DIGIT_0 VER(0xB4, 0x53)
#define TIMER_POINTS VER(0xC1, 0xCF)

static bool timer_shown;                /* $ECEF bit 6: taken over with each formation */
static u8 timer_wait;                   /* $628F: frames until the figures are worked out again */
static u8 timer_letters[TIMER_CELLS];   /* $6290 */

/*
 * @routine C2:B925 BattleGfxDrawTimer
 * WHAT IT DOES: Works out the figures of the event timer, once a second. Its tens of minutes are blank when 0.
 */
void BattleGfxDrawTimer(void)
{
    enum { A_SECOND = 60, A_MINUTE = 60 };
    u16 seconds, minutes;

    if (!timer_shown) {
        return;
    }
    if (timer_wait != 0) {
        timer_wait--;
        return;
    }
    timer_wait = A_SECOND - 1;
    seconds = game.timers[0].frames / A_SECOND;
    minutes = seconds / A_MINUTE;
    seconds %= A_MINUTE;
    timer_letters[0] = minutes >= 10 ? (u8)(TIMER_DIGIT_0 + minutes / 10) : TIMER_BLANK;
    timer_letters[1] = (u8)(TIMER_DIGIT_0 + minutes % 10);
    timer_letters[2] = TIMER_POINTS;
    timer_letters[3] = (u8)(TIMER_DIGIT_0 + seconds / 10);
    timer_letters[4] = (u8)(TIMER_DIGIT_0 + seconds % 10);
}

/* Puts them on the screen. */
void battle_timer_show(void)
{
    if (!timer_shown) {
        return;
    }
    for (u8 i = 0; i < TIMER_CELLS; i++) {
        battle_map_fill(&battle_map_3, TIMER_COLUMN + i, TIMER_ROW, 1, 1,
                        (Cell){ .tile = (u16)(LETTERS_FONT + timer_letters[i]), .priority = 1 });
    }
}

/* Whether the timer is shown in this formation. */
void battle_timer_take_over(void)
{
    timer_shown = bit_get(game.battle_flags, BATTLE_FLAG_TIMER_SHOWN);
}

void battle_timer_start(void)
{
    timer_shown = false;
    timer_wait = 0;
    for (u8 i = 0; i < TIMER_CELLS; i++) {
        timer_letters[i] = TIMER_BLANK;
    }
}
