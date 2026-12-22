/* Fading the picture in and out, fading a colour that is added or taken away, and the mosaic flash. */
#include "data/field_frame_tables.h"
#include "field/field_frame.h"

ScreenFade field_fade;
u8 fade_brightness;

u16 mosaic_left;
u8 map_mosaic = 1;

LayerMath layer_math;
LayerMath layer_math_kept;
u8 sub_layers;
u8 sub_layers_kept;

/*
 * @routine C0:0E37 FieldMosaicFlash
 * WHAT IT DOES: The coarse blocks that run over the picture when poison hurts the party, or an event asks for them:
 * they grow and shrink again.
 * HOW: What is left goes down by the speed, and its whole part picks the size from a table that goes up and down.
 */
void FieldMosaicFlash(void)
{
    unsigned step = (map_change.mosaic_speed + 1u) * 16;

    if (map_change.mosaic_speed == 0) {
        map_mosaic = 1;
        return;
    }
    if (mosaic_left >= step) {
        mosaic_left = (u16)(mosaic_left - step);
    } else {
        mosaic_left = 0;
        map_change.mosaic_speed = 0;
    }
    map_mosaic = mosaic_flash[mosaic_left >> 8];
}

/* A fade of the picture's brightness, from its first or its last level. */
void FieldFadeAtSpeed(bool out, u8 step)
{
    field_fade = (ScreenFade){ .out = out, .step = step };
    fade_brightness = out ? FULL_BRIGHTNESS : 0x10;
}

/*
 * @routine C0:0F4D FieldFadeIn
 * WHAT IT DOES: Starts the fade in after a map was brought in.
 */
void FieldFadeIn(void)
{
    FieldFadeAtSpeed(false, 0x10);
}

/*
 * @routine C0:0F56 FieldFadeOut
 * WHAT IT DOES: Starts the fade out before a map, a battle or the menu.
 */
void FieldFadeOut(void)
{
    FieldFadeAtSpeed(true, 0x10);
}

/*
 * @routine C0:0F5F FieldFadeFrame
 * WHAT IT DOES: Moves the picture's fade on by a frame and sets the brightness.
 * HOW: The brightness is in sixteenths, so that slow fades are possible. It stops at nothing or at full brightness,
 * whether or not the step divides it.
 */
void FieldFadeFrame(void)
{
    bool there = field_fade.out ? fade_brightness == 0 : fade_brightness >= FULL_BRIGHTNESS;

    if (there) {
        field_fade_stop();
    } else if (field_fade.out) {
        fade_brightness -= fade_brightness < field_fade.step ? fade_brightness : field_fade.step;
    } else {
        unsigned brighter = fade_brightness + field_fade.step;

        fade_brightness = brighter > FULL_BRIGHTNESS ? FULL_BRIGHTNESS : (u8)brighter;
    }
    picture.brightness = fade_brightness >> 4;
}

/* The map's own settings are kept, to be put back when the colour has gone; while a tint runs they are kept already,
   and those in use are the tint's. The second screen is taken away, so that what is added is the colour alone. */
static void start_colour_fade(bool subtract, u8 order)
{
    if (!screen_tint_runs()) {
        layer_math_kept = layer_math;
        sub_layers_kept = sub_layers;
    }
    sub_layers = 0;
    layer_math = (LayerMath){ .subtract = subtract, .half = false, .layers = SHOW_1 | SHOW_2 | SHOW_3 };
    FieldTintStart(order);
    screen_tint.strength = 0;
}

/*
 * @routine C0:102B FieldColourAddFade
 * @routine C0:104D FieldColourFadeSet
 * WHAT IT DOES: Starts a fade that adds a colour to the picture.
 */
void FieldColourAddFade(u8 order)
{
    start_colour_fade(false, order);
}

/*
 * @routine C0:103D FieldColourTakeFade
 * WHAT IT DOES: Starts a fade that takes a colour away from the picture.
 */
void FieldColourTakeFade(u8 order)
{
    start_colour_fade(true, order);
}

/*
 * @routine C0:1053 FieldColourFadeFrame
 * WHAT IT DOES: Moves the colour fade on by a frame. FieldColourLines shows it.
 * HOW: Growing, the strength is held once it is past the one asked for by dropping what it has over whole steps of the
 * picture. Falling, the settings kept when the fade began come back at nothing.
 */
void FieldColourFadeFrame(void)
{
    ScreenTint *tint = &screen_tint;

    if (tint->growing) {
        tint->strength = (u8)(tint->strength + tint->step);
        if (tint->strength > tint->most * 8) {
            tint->strength -= tint->strength % 8;
        }
    } else if (tint->strength != 0) {
        tint->strength = (u8)(tint->strength - tint->step);
    } else {
        layer_math = layer_math_kept;
        sub_layers = sub_layers_kept;
        tint->step = 0;
    }
}
