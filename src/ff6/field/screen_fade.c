/* Fading the picture in and out, fading the added or subtracted colour, and the mosaic flash. */
#include "ff6.h"

/* Bit 7 of the fade's order means out; the low bits are how much a frame. */
enum { FADE_OUT = 0x80, FADE_STEP = 0x1F, BRIGHTEST = 0xF0 };

/* Colour mathematics on layers 1 to 3: add the colour, or take it away. */
enum { ADD_COLOUR = 0x07, TAKE_COLOUR = 0x87 };

/* The layer settings that a colour fade changes are kept, to be put back when it ends. */
static void start_colour_fade(u8 mathematics)
{
    wr8(colour_math_layers_kept, rd8(colour_math_layers));
    wr8(sub_screen_layers_kept, rd8(sub_screen_layers));
    wr8(sub_screen_layers, 0);
    wr8(colour_math_layers, mathematics);
}

/* Eight places of a line by line table, `apart` bytes from one to the next. */
static void fill_eight(u32 table, u8 apart, u8 value)
{
    for (u8 i = 0; i < 8; i++) {
        wr8(table + (u32)i * apart, value);
    }
}

/*
 * @routine C0:0E37 FieldMosaicFlash
 * WHAT IT DOES: The mosaic that runs over the picture when poison hurts the party, or an event
 * asks for it: the blocks grow and shrink again.
 * HOW: $0796 counts down by sixteen times the speed plus one each frame; its high byte picks the
 * mosaic register's value from a table that goes up and down. That value goes to the eight
 * lines' worth of the mosaic column in the table sent line by line. When the count falls below 0
 * it is held at 0 and the speed is cleared (a 16-bit write, which also clears $11F1). At speed 0 the
 * mosaic is off.
 * WAITS: no.
 * Entry: what the accumulator holds; its high byte counts in the first sum and should be 0. Exit: nothing.
 */
void FieldMosaicFlash(u16 left)
{
    u8 mosaic = rd8(mosaic_speed);

    if (mosaic != 0) {
        u16 step = (u16)(W(HI(left), mosaic + 1) << 4);
        u16 count;

        wr16(vblank_scratch_2, step);
        count = rd16(mosaic_count);
        step = rd16(vblank_scratch_2);
        count = (u16)(count - step);
        wr16(mosaic_count, count);
        if (count & 0x8000) {
            wr16(mosaic_count, 0);
            wr16(mosaic_speed, 0);
        }
        mosaic = rd8(mosaic_flash_table + rd8(mosaic_count + 1));
    }
    fill_eight(tilemap_set_map, 4, mosaic);
}

/*
 * @routine C0:0F4D FieldFadeIn
 * WHAT IT DOES: Starts the fade in after a map was brought in.
 * HOW: One step of brightness a frame, from the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldFadeIn(void)
{
    wr8(field_fade_step, 0x10);
    wr8(fade_brightness, 0x10);
}

/*
 * @routine C0:0F56 FieldFadeOut
 * WHAT IT DOES: Starts the fade out before a map, a battle or the menu.
 * HOW: One step of brightness a frame, from the brightest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldFadeOut(void)
{
    wr8(field_fade_step, FADE_OUT | 0x10);
    wr8(fade_brightness, BRIGHTEST);
}

/*
 * @routine C0:0F5F FieldFadeFrame
 * WHAT IT DOES: Moves the picture's fade on by a frame and sets the brightness.
 * HOW: The level at $4C has the brightness in its upper four bits, so that slow fades are possible.
 * Going in stops when those are full, going out when the whole level is 0; a finished fade
 * clears its order at $4A. A step that does not divide the level would run past the end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldFadeFrame(void)
{
    if (rd8(field_fade_step) & FADE_OUT) {
        if (rd8(fade_brightness) != 0) {
            u8 level, step;

            wr8(vblank_scratch_2, rd8(field_fade_step) & FADE_STEP);
            level = rd8(fade_brightness);
            step = rd8(vblank_scratch_2);
            wr8(fade_brightness, (u8)(level - step));
        } else {
            wr8(field_fade_step, 0);
        }
    } else if ((rd8(fade_brightness) & 0xF0) != BRIGHTEST) {
        u8 step = rd8(field_fade_step) & FADE_STEP;
        u8 level = rd8(fade_brightness);

        wr8(fade_brightness, (u8)(step + level));
    } else {
        wr8(field_fade_step, 0);
    }
    wr8(INIDISP, rd8(fade_brightness) >> 4);
}

/*
 * @routine C0:102B FieldColourAddFade
 * WHAT IT DOES: Starts a fade that adds a colour to the picture.
 * HOW: Keeps the layers' settings, takes the second screen away so that the fixed colour is
 * what is added, and sets the adding.
 * WAITS: no.
 * Entry: the event's byte: colour in the top three bits, speed in the next two, strength in
 * the low three. Exit: nothing.
 */
void FieldColourAddFade(u16 order)
{
    start_colour_fade(ADD_COLOUR);
    FieldColourFadeSet(order);
}

/*
 * @routine C0:103D FieldColourTakeFade
 * WHAT IT DOES: Starts a fade that takes a colour away from the picture.
 * HOW: As the adding one, with the mathematics set to subtract.
 * WAITS: no.
 * Entry: the event's byte: colour, speed and strength. Exit: nothing.
 */
void FieldColourTakeFade(u16 order)
{
    start_colour_fade(TAKE_COLOUR);
    FieldColourFadeSet(order);
}

/*
 * @routine C0:104D FieldColourFadeSet
 * WHAT IT DOES: The end both colour fades share: takes the event's byte apart and starts from
 * no colour at all.
 * HOW: The byte gives the colour with its strength ($54) and the speed ($4B).
 * WAITS: no.
 * Entry: the event's byte. Exit: nothing.
 */
void FieldColourFadeSet(u16 order)
{
    FieldTintStart(order);
    wr8(tint_strength, 0);
}

/*
 * @routine C0:1053 FieldColourFadeFrame
 * WHAT IT DOES: Moves the colour fade on by a frame and sets the fixed colour and the
 * layers' mathematics for the picture.
 * HOW: The strength is at $4D, eight times what the picture chip takes. With bit 7 of the
 * speed at $4B set it rises to the strength asked for (going past it only drops the odd
 * part, which holds it there as the speeds divide eight). Otherwise it falls, and at 0 the settings kept when
 * the fade began come back. The values go into the first eight entries of the tables that are
 * sent line by line, not to the registers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldColourFadeFrame(void)
{
    enum { RISING = 0x80, STRENGTH = 0x1F, COLOURS = 0xE0, NO_COLOUR = 0xE0 };
    u8 speed = rd8(tint_step);
    u8 level, colour;

    if (speed & RISING) {
        u8 most;

        level = rd8(tint_strength);
        wr8(tint_strength, (u8)((speed & 0x7F) + level));
        most = (u8)((rd8(tint_colour) & STRENGTH) << 3);
        if (most < rd8(tint_strength)) {
            wr8(tint_strength, rd8(tint_strength) & 0xF8);
        }
    } else {
        level = rd8(tint_strength);
        if (level != 0) {
            speed = rd8(tint_step);
            wr8(tint_strength, (u8)(level - speed));
        } else {
            wr8(colour_math_layers, rd8(colour_math_layers_kept));
            wr8(sub_screen_layers, rd8(sub_screen_layers_kept));
            wr8(tint_step, 0);
        }
    }

    level = rd8(tint_strength) >> 3;
    wr8(vblank_scratch_1, level);
    colour = NO_COLOUR;
    if (level != 0) {
        u8 parts = rd8(tint_colour) & COLOURS;

        if (parts != 0) {
            colour = parts | rd8(vblank_scratch_1);
        }
    }
    fill_eight(fixed_colour_none, 2, colour);
    fill_eight(colour_math_set_map + 1, 2, rd8(colour_math_layers));
    fill_eight(colour_math_set_map, 2, rd8(colour_math_control));
    fill_eight(layers_set_map + 1, 2, rd8(sub_screen_layers));
}
