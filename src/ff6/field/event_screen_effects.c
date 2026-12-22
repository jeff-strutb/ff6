/* Event commands for fades, flashes, shaking, mosaic, the spotlight and moving tiles. */
#include "ff6.h"

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/*
 * @routine C0:A784 EventStopColourMath
 * WHAT IT DOES: Event command $54: ends a tint of the whole screen at once.
 * HOW: Zeroes the strength and its step and brings back the layer settings that were
 * put aside at $4F and $53.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventStopColourMath(u16 a_in)
{
    wr8(tint_strength, 0);
    wr8(tint_step, 0);
    wr8(colour_math_layers, rd8(colour_math_layers_kept));
    wr8(sub_screen_layers, rd8(sub_screen_layers_kept));
    return next_command(a_in, 1);
}

/*
 * @routine C0:A795 EventFlashScreen
 * WHAT IT DOES: Event command $55: flashes the screen in a colour, which then dies down.
 * HOW: Puts the layer settings aside unless a tint is on already, adds the fixed colour
 * to the first three layers at full strength and lets it fall by 8 each time.
 * WAITS: no.
 * Entry: the colour in the top three bits of the byte after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventFlashScreen(u16 a_in)
{
    if (rd8(tint_strength) == 0) {
        wr8(colour_math_layers_kept, rd8(colour_math_layers));
        wr8(sub_screen_layers_kept, rd8(sub_screen_layers));
        wr8(sub_screen_layers, 0);
    }
    wr8(colour_math_layers, 0x07);
    wr8(tint_colour, rd8(event_parameters) & 0xE0);
    wr8(tint_strength, 0xF8);
    wr8(tint_step, 0x08);
    return next_command(a_in, 2);
}

/*
 * @routine C0:A7BA EventAddColour
 * WHAT IT DOES: Event command $56: brings up a colour added to the screen, or lets one that is on go.
 * HOW: With no tint on, the parameter starts one. With one on, its step loses the top
 * bit, which makes it fall instead of rise, and the parameter is not looked at.
 * WAITS: no.
 * Entry: colour, speed and strength in the byte after the command. Exit: what the script's
 * next commands leave.
 */
u16 EventAddColour(u16 a_in)
{
    if (rd8(tint_strength) == 0) {
        FieldColourAddFade(W(HI(a_in), rd8(event_parameters)));
    } else {
        clear8(tint_step, 0x80);
    }
    return next_command(a_in, 2);
}

/*
 * @routine C0:A7D0 EventSubtractColour
 * WHAT IT DOES: Event command $57: brings up a colour taken from the screen, or lets one that is on go.
 * HOW: As command $56, starting the tint with the routine that subtracts.
 * WAITS: no.
 * Entry: colour, speed and strength in the byte after the command. Exit: what the script's
 * next commands leave.
 */
u16 EventSubtractColour(u16 a_in)
{
    if (rd8(tint_strength) == 0) {
        FieldColourTakeFade(W(HI(a_in), rd8(event_parameters)));
    } else {
        clear8(tint_step, 0x80);
    }
    return next_command(a_in, 2);
}

/*
 * @routine C0:A7E6 EventShakeScreen
 * WHAT IT DOES: Event command $58: shakes the screen, or stops it.
 * HOW: Stores the parameter: bits 0 and 1 how far, 2 and 3 how often, 4 to 6 which
 * backgrounds, 7 the sprites.
 * WAITS: no.
 * Entry: the parameter byte after the command. Exit: what the script's next commands leave.
 */
u16 EventShakeScreen(u16 a_in)
{
    wr8(shake_order, rd8(event_parameters));
    return next_command(a_in, 2);
}

/*
 * @routine C0:A7F0 EventFadeIn
 * WHAT IT DOES: Event command $96: starts fading the screen in at the usual speed.
 * HOW: Step $10 in $4A, brightness starting from $10 in $4C.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventFadeIn(u16 a_in)
{
    wr8(field_fade_step, 0x10);
    wr8(fade_brightness, 0x10);
    return next_command(a_in, 1);
}

/*
 * @routine C0:A7FD EventFadeOut
 * WHAT IT DOES: Event command $97: starts fading the screen out at the usual speed.
 * HOW: Step $10 in $4A with the top bit for down, brightness starting from $F0 in $4C.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventFadeOut(u16 a_in)
{
    wr8(field_fade_step, 0x90);
    wr8(fade_brightness, 0xF0);
    return next_command(a_in, 1);
}

/*
 * @routine C0:A80A EventFadeInAtSpeed
 * WHAT IT DOES: Event command $59: starts fading the screen in at a given speed.
 * HOW: As command $96, with the step from the script.
 * WAITS: no.
 * Entry: the step in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventFadeInAtSpeed(u16 a_in)
{
    wr8(field_fade_step, rd8(event_parameters));
    wr8(fade_brightness, 0x10);
    return next_command(a_in, 2);
}

/*
 * @routine C0:A817 EventFadeOutAtSpeed
 * WHAT IT DOES: Event command $5A: starts fading the screen out at a given speed.
 * HOW: As command $97, with the step from the script.
 * WAITS: no.
 * Entry: the step in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventFadeOutAtSpeed(u16 a_in)
{
    wr8(field_fade_step, rd8(event_parameters) | 0x80);
    wr8(fade_brightness, 0xF0);
    return next_command(a_in, 2);
}

/*
 * @routine C0:A826 EventStopFade
 * WHAT IT DOES: Event command $5B: stops a fade where it is.
 * HOW: Zeroes its step.
 * WAITS: no.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventStopFade(u16 a_in)
{
    wr8(field_fade_step, 0);
    return next_command(a_in, 1);
}

/*
 * @routine C0:A82D EventHoldForFade
 * WHAT IT DOES: Event command $5C: holds the script until the fade is over.
 * HOW: Sets the flag $40 in $E1; the command loop then waits for $4A to be zero.
 * WAITS: no; the script is held, not the program.
 * Entry: nothing of its own. Exit: what the script's next commands leave.
 */
u16 EventHoldForFade(u16 a_in)
{
    set8(event_wait_for, 0x40);
    return next_command(a_in, 1);
}

/*
 * @routine C0:AACB EventMosaic
 * WHAT IT DOES: Event command $62: breaks the picture into large blocks that get smaller again.
 * HOW: Stores the speed and starts the countdown at $1E00.
 * WAITS: no.
 * Entry: the speed in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventMosaic(u16 a_in)
{
    wr8(mosaic_speed, rd8(event_parameters));
    wr16(mosaic_count, 0x1E00);
    return next_command(a_in, 2);
}

/*
 * @routine C0:AADB EventSpotlight
 * WHAT IT DOES: Event command $63: opens or closes the circle of light round the leader.
 * HOW: The size wanted, 0 to 31, with the top bit set to say it is on; the size on
 * show moves towards twice that, and at zero the light goes off by itself.
 * WAITS: no.
 * Entry: the size in the byte after the command. Exit: what the script's next commands leave.
 */
u16 EventSpotlight(u16 a_in)
{
    wr8(lamp_order, (rd8(event_parameters) & 0x1F) | 0x80);
    return next_command(a_in, 2);
}

/* The record of a group of moving tiles, 13 bytes each from $1069. */
static u16 moving_tiles_record(void)
{
    enum { RECORD_SIZE = 13 };

    wr8(WRMPYA, rd8(event_parameters));
    wr8(WRMPYB, RECORD_SIZE);
    return rd16(RDMPYL);
}

/*
 * @routine C0:AAE9 EventMovingTilesFrame
 * WHAT IT DOES: Event command $64: meant to choose the picture a group of moving tiles shows.
 * HOW: Writes twice the number to the low byte of the group's counter and zero to the
 * high byte. The picture is taken from bits 1 and 2 of the high byte, so in effect
 * every number starts the group again at its first picture.
 * WAITS: no.
 * Entry: the group and the picture after the command. Exit: what the script's next commands leave.
 */
u16 EventMovingTilesFrame(u16 a_in)
{
    u16 group = moving_tiles_record();

    wr8(tile_anim_clock + group, (u8)((rd8(event_parameters + 1) & 3) << 1));
    wr8(tile_anim_clock + 1 + group, 0);
    return next_command(a_in, 3);
}

/*
 * @routine C0:AB09 EventMovingTilesSpeed
 * WHAT IT DOES: Event command $65: sets how fast, and which way, a group of moving tiles runs.
 * HOW: The low seven bits times 16 are what is added to the counter each time; with the top
 * bit set it is taken away instead.
 * WAITS: no.
 * Entry: the group and the speed after the command. Exit: what the script's next commands leave.
 */
u16 EventMovingTilesSpeed(u16 a_in)
{
    u16 group = moving_tiles_record();

    wr16(field_scratch_3, (u16)(W(HI(a_in), rd8(event_parameters + 1) & 0x7F) << 4));
    if (rd8(event_parameters + 1) & 0x80) {
        u16 speed = rd16(field_scratch_3);

        speed ^= rd16(all_ones_word);
        wr16(field_scratch_3, (u16)(speed + 1));
    }
    wr16(tile_anim_speed + group, rd16(field_scratch_3));
    return next_command(0, 3);
}
