/* Event commands that hold the camera and set the backgrounds scrolling by themselves. */
#include "ff6.h"

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/*
 * @routine C0:9D0E EventHoldCamera
 * WHAT IT DOES: Event command $38: the camera no longer follows the leader.
 * HOW: Sets $0559; the camera object then moves the picture instead.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventHoldCamera(u16 a_in)
{
    wr8(camera_held, 1);
    return next_command(a_in, 1);
}

/*
 * @routine C0:9D16 EventReleaseCamera
 * WHAT IT DOES: Event command $39: the camera follows the leader again.
 * HOW: Clears $0559.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventReleaseCamera(u16 a_in)
{
    wr8(camera_held, 0);
    return next_command(a_in, 1);
}

/*
 * One speed from the script, a signed byte, times 16. A negative one is turned
 * over, shifted, and turned back; without the two ones to add it comes out 15 too high.
 */
static void set_scroll_speed(u16 a, u32 parameter, u32 speed_at, u8 one)
{
    u16 speed = W(HI(a), rd8(parameter));

    if (speed & 0x80) {
        u8 low = LO(speed) ^ rd8(all_ones_word);

        speed = (u16)(W(HI(speed), low + one) << 4);
        speed ^= rd16(all_ones_word);
        speed += one;
    } else {
        speed = (u16)(speed << 4);
    }
    wr16(speed_at, speed);
}

/* Across from the first byte after the command, down from the second. */
static u16 set_scroll(u16 a, u32 across_at, u32 down_at, u8 one)
{
    set_scroll_speed(a, event_parameters, across_at, one);
    set_scroll_speed(0, event_parameters + 1, down_at, one);
    return next_command(0, 3);
}

/*
 * @routine C0:A838 EventScrollLayer1
 * WHAT IT DOES: Event command $5D: sets background 1 scrolling at a steady speed.
 * HOW: Two signed bytes, across and down, times 16. Negative speeds come out 15
 * too high; command $70 is the same without that.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer1(u16 a_in)
{
    return set_scroll(a_in, pan_speed_1_x, pan_speed_1_y, 0);
}

/*
 * @routine C0:A881 EventScrollLayer1Exact
 * WHAT IT DOES: Event command $70: sets background 1 scrolling at a steady speed.
 * HOW: Two signed bytes, across and down, times 16, negative ones exact too.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer1Exact(u16 a_in)
{
    return set_scroll(a_in, pan_speed_1_x, pan_speed_1_y, 1);
}

/*
 * @routine C0:A8CE EventScrollLayer2
 * WHAT IT DOES: Event command $5E: sets background 2 scrolling at a steady speed.
 * HOW: As command $5D for background 1.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer2(u16 a_in)
{
    return set_scroll(a_in, pan_speed_2_x, pan_speed_2_y, 0);
}

/*
 * @routine C0:A917 EventScrollLayer2Exact
 * WHAT IT DOES: Event command $71: sets background 2 scrolling at a steady speed.
 * HOW: As command $70 for background 1.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer2Exact(u16 a_in)
{
    return set_scroll(a_in, pan_speed_2_x, pan_speed_2_y, 1);
}

/*
 * @routine C0:A964 EventScrollLayer3
 * WHAT IT DOES: Event command $5F: sets background 3 scrolling at a steady speed.
 * HOW: As command $5D for background 1.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer3(u16 a_in)
{
    return set_scroll(a_in, pan_speed_3_x, pan_speed_3_y, 0);
}

/*
 * @routine C0:A9AD EventScrollLayer3Exact
 * WHAT IT DOES: Event command $72: sets background 3 scrolling at a steady speed.
 * HOW: As command $70 for background 1.
 * WAITS: no.
 * Entry: the two speeds after the command. Exit: what the script's next commands leave.
 */
u16 EventScrollLayer3Exact(u16 a_in)
{
    return set_scroll(a_in, pan_speed_3_x, pan_speed_3_y, 1);
}
