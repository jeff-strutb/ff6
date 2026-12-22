/* event_screen_effects.c: event commands for fades, flashes, shaking, mosaic, the lamp and moving tiles. */
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * @routine C0:A784 EventStopColourMath
 * WHAT IT DOES: Event command 0x54: ends a tint of the whole screen at once, and brings back the map's own settings of
 * the layers.
 */
EventTurn EventStopColourMath(const u8 *operand)
{
    (void)operand;
    screen_tint.strength = 0;
    screen_tint.step = 0;
    screen_tint.growing = false;
    layer_math = layer_math_kept;
    sub_layers = sub_layers_kept;
    return EventNextCommand(1);
}

/*
 * @routine C0:A795 EventFlashScreen
 * WHAT IT DOES: Event command 0x55: flashes the screen in a colour, which then dies down.
 * HOW: Puts the settings of the layers aside unless a tint runs already, which has done so, and adds the colour to the
 * three layers of the map at full strength.
 */
EventTurn EventFlashScreen(const u8 *operand)
{
    enum { PARTS = TINT_RED | TINT_GREEN | TINT_BLUE, FULL_STRENGTH = 0xF8, FALL = 8 };

    if (!screen_tint_runs()) {
        layer_math_kept = layer_math;
        sub_layers_kept = sub_layers;
    }
    sub_layers = 0;
    layer_math = (LayerMath){ .subtract = false, .half = false, .layers = SHOW_1 | SHOW_2 | SHOW_3 };
    screen_tint = (ScreenTint){ .parts = operand[0] & PARTS, .strength = FULL_STRENGTH, .step = FALL };
    return EventNextCommand(2);
}

/*
 * @routine C0:A7BA EventAddColour
 * WHAT IT DOES: Event command 0x56: brings up a colour added to the screen; or, with a tint on, has that one fall, and
 * does not look at the operand.
 * HOW: A tint that has no strength yet, or none any more, gives way to the new one.
 */
EventTurn EventAddColour(const u8 *operand)
{
    if (screen_tint.strength == 0) {
        FieldColourAddFade(operand[0]);
    } else {
        screen_tint.growing = false;
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:A7D0 EventSubtractColour
 * WHAT IT DOES: Event command 0x57: as command 0x56, but the colour is taken from the screen.
 */
EventTurn EventSubtractColour(const u8 *operand)
{
    if (screen_tint.strength == 0) {
        FieldColourTakeFade(operand[0]);
    } else {
        screen_tint.growing = false;
    }
    return EventNextCommand(2);
}

/*
 * @routine C0:A7E6 EventShakeScreen
 * WHAT IT DOES: Event command 0x58: shakes the screen, or stops it.
 */
EventTurn EventShakeScreen(const u8 *operand)
{
    FieldShakeSet(operand[0]);
    return EventNextCommand(2);
}

/*
 * @routine C0:A7F0 EventFadeIn
 * WHAT IT DOES: Event command 0x96: starts fading the screen in at the usual speed.
 */
EventTurn EventFadeIn(const u8 *operand)
{
    (void)operand;
    FieldFadeIn();
    return EventNextCommand(1);
}

/*
 * @routine C0:A7FD EventFadeOut
 * WHAT IT DOES: Event command 0x97: starts fading the screen out at the usual speed.
 */
EventTurn EventFadeOut(const u8 *operand)
{
    (void)operand;
    FieldFadeOut();
    return EventNextCommand(1);
}

/*
 * @routine C0:A80A EventFadeInAtSpeed
 * WHAT IT DOES: Event command 0x59: starts fading the screen in at a given speed.
 */
EventTurn EventFadeInAtSpeed(const u8 *operand)
{
    FieldFadeAtSpeed(false, operand[0]);
    return EventNextCommand(2);
}

/*
 * @routine C0:A817 EventFadeOutAtSpeed
 * WHAT IT DOES: Event command 0x5A: starts fading the screen out at a given speed.
 */
EventTurn EventFadeOutAtSpeed(const u8 *operand)
{
    FieldFadeAtSpeed(true, operand[0]);
    return EventNextCommand(2);
}

/*
 * @routine C0:A826 EventStopFade
 * WHAT IT DOES: Event command 0x5B: stops a fade where it is.
 */
EventTurn EventStopFade(const u8 *operand)
{
    (void)operand;
    field_fade_stop();
    return EventNextCommand(1);
}

/*
 * @routine C0:A82D EventHoldForFade
 * WHAT IT DOES: Event command 0x5C: holds the script until the fade is over.
 */
EventTurn EventHoldForFade(const u8 *operand)
{
    (void)operand;
    event_waits_for |= EVENT_WAITS_FOR_FADE;
    return EventNextCommand(1);
}

/*
 * @routine C0:AACB EventMosaic
 * WHAT IT DOES: Event command 0x62: breaks the picture into large blocks that get smaller again, at a given speed.
 */
EventTurn EventMosaic(const u8 *operand)
{
    enum { WHOLE_FLASH = 30 * 256 };

    map_change.mosaic_speed = operand[0];
    mosaic_left = WHOLE_FLASH;
    return EventNextCommand(2);
}

/*
 * @routine C0:AADB EventSpotlight
 * WHAT IT DOES: Event command 0x63: opens or closes the circle of light round the leader.
 * HOW: Gives the size to reach; at nothing the light goes off by itself.
 */
EventTurn EventSpotlight(const u8 *operand)
{
    enum { SIZE = 0x1F };

    field_lamp.half_radius = operand[0] & SIZE;
    field_lamp.on = true;
    return EventNextCommand(2);
}

/*
 * @routine C0:AAE9 EventMovingTilesFrame
 * WHAT IT DOES: Event command 0x64: chooses the picture a group of moving tiles shows, from which it then runs on.
 */
EventTurn EventMovingTilesFrame(const u8 *operand)
{
    enum { CLOCK_TO_PICTURE = 512 };    /* the clock's bits 9 and 10 pick it */

    moving_tiles[operand[0]].clock = (u16)(operand[1] % MOVING_PICTURES * CLOCK_TO_PICTURE);
    return EventNextCommand(3);
}

/*
 * @routine C0:AB09 EventMovingTilesSpeed
 * WHAT IT DOES: Event command 0x65: sets how fast, and which way, a group of moving tiles runs.
 */
EventTurn EventMovingTilesSpeed(const u8 *operand)
{
    enum { BACKWARDS = 0x80, SPEED = 0x7F, SPEED_UNIT = 16 };
    int speed = (operand[1] & SPEED) * SPEED_UNIT;

    moving_tiles[operand[0]].speed = (s16)((operand[1] & BACKWARDS) ? -speed : speed);
    return EventNextCommand(3);
}
