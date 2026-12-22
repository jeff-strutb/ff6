/*
 * echo_delay.c: changing the length of the echo without a burst of noise.
 *
 * The DSP picks a new echo length up only when it has gone round the old
 * one, and writes to the buffer all the while. So writes are switched off,
 * the old length is waited out, then the new.
 */
#include "driver.h"

enum { ECHO_END_PAGE = 0xF5, ECHO_PAGES_SHIFT = 3 };

/*
 * @routine SPC:0FEF WaitEchoTime
 * WHAT IT DOES: Waits as long as an echo delay takes to go round.
 * HOW: Timer 1 ticks every 16 ms, as long as one unit of delay. It is stopped, its
 * count emptied, and restarted; then its ticks are counted up to the delay. Of several
 * ticks read at once only one counts, and a delay of 0 would wait for 256.
 * WAITS: for timer 1.
 * Entry: X the zero page address of the delay. Exit: X kept.
 */
void WaitEchoTime(u16 address)
{
    u8 ticks = 0;

    wr8(CONTROL, 0x05);
    (void)rd8(COUNTER1);
    wr8(CONTROL, 0x07);
    do {
        while (rd8(COUNTER1) == 0)
            ;
        ticks++;
    } while (rd8(address) != ticks);
}

/*
 * @routine SPC:1002 SetEchoDelay
 * WHAT IT DOES: Command $FC, and part of the driver's start: sets the length of the
 * echo.
 * HOW: 0 to 15 units of 16 ms, each 2 KB of memory. BeginEchoDelay sets it with writes
 * off, FinishEchoDelay lets the echo sound again. With no music the echo volume goes to
 * 0.
 * WAITS: for the echo to go round at the old and at the new length, and everything
 * stands still meanwhile.
 * Entry: zParam1 the delay. Exit: nothing kept.
 */
void SetEchoDelay(void)
{
    wr8(zParam1, rd8(zParam1) & 0x0F);
    copy8(zEchoDelay, zParam1);
    BeginEchoDelay();
    FinishEchoDelay();
    if (rd8(zMusicVoices) == 0)
        wr8(zEchoVolume + 1, 0);
}

/*
 * @routine SPC:1015 BeginEchoDelay
 * WHAT IT DOES: Switches the echo's writes off and sets its new length and place.
 * HOW: The old length is read back from the DSP. The buffer ends at $F500, just below
 * the per-track words, and starts eight pages a unit before. Then the old length is
 * waited out; an old length of 0 waits for 256 ticks, four seconds.
 * WAITS: for timer 1.
 * Entry: zEchoDelay the length. Exit: nothing kept.
 */
void BeginEchoDelay(void)
{
    u8 delay;

    wr8(DSP_ADDRESS, DSP_FLAGS);
    set_bits(DSP_DATA, DSP_ECHO_WRITES_OFF);
    wr8(DSP_ADDRESS, DSP_ECHO_DELAY);
    wr8(zEchoDelayOld, rd8(DSP_DATA) & 0x0F);
    delay = rd8(zEchoDelay);
    WriteDsp(DSP_ECHO_DELAY, delay);
    WriteDsp(DSP_ECHO_PAGE, ECHO_END_PAGE - (u8)(delay << ECHO_PAGES_SHIFT));
    WaitEchoTime(zEchoDelayOld);
}

/*
 * @routine SPC:1041 FinishEchoDelay
 * WHAT IT DOES: Waits the new echo length out and switches the echo's writes on again.
 * HOW: A length of 0 needs no wait.
 * WAITS: for timer 1.
 * Entry: zEchoDelay the length. Exit: nothing kept.
 */
void FinishEchoDelay(void)
{
    if (rd8(zEchoDelay) != 0)
        WaitEchoTime(zEchoDelay);
    wr8(DSP_ADDRESS, DSP_FLAGS);
    clear_bits(DSP_DATA, DSP_ECHO_WRITES_OFF);
}
