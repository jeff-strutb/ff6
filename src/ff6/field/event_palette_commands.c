/*
 * Event commands that change colours. The palettes as they should be are at
 * $7200 (backgrounds) and $7300 (sprites), those on show at $7400 and $7500.
 */
#include "ff6.h"

/* Go on with the script after a command of `length` bytes. */
static u16 next_command(u16 a, u8 length)
{
    return EventNextCommand(W(HI(a), length));
}

/* Move the script on, but leave it until the next pass. */
static u16 end_pass(u16 a, u8 length)
{
    EventPassCommand(length);
    return W(HI(a), rd8(event_pointer + 2));
}

static u16 change_background_colours(u8 kind)
{
    switch (kind) {
    case 1:
        return FieldBgColorsStepUpToLimit();
    case 2:
        return FieldBgColorsWhite();
    case 3:
        return FieldBgColorsStepDownToLoaded();
    case 4:
        return FieldBgColorsStepDownToLimit();
    case 5:
        return FieldBgColorsSubtract();
    case 6:
        return FieldBgColorsStepUpToLoaded();
    default:
        return FieldBgColorsRestore();
    }
}

static u16 change_sprite_colours(u8 kind)
{
    switch (kind) {
    case 1:
        return FieldSpriteColorsStepUpToLimit();
    case 2:
        return FieldSpriteColorsWhite();
    case 3:
        return FieldSpriteColorsStepDownToLoaded();
    case 4:
        return FieldSpriteColorsStepDownToLimit();
    case 5:
        return FieldSpriteColorsSubtract();
    case 6:
        return FieldSpriteColorsStepUpToLoaded();
    default:
        return FieldSpriteColorsRestore();
    }
}

/* The range the command names: first colour and last, as byte offsets, the end not included. */
static void take_colour_range(void)
{
    wr8(color_range_first, (u8)(rd8(event_parameters + 1) << 1));
    wr8(color_range_end, (u8)((rd8(event_parameters + 2) + 1) << 1));
}

/*
 * @routine C0:A5FD EventTintBackgrounds
 * WHAT IT DOES: Event command $50: changes the background colours by one step.
 * HOW: Works on colours 4 to 119, so the first four and the last eight are left
 * alone. The top three bits of the parameter choose among seven changes.
 * WAITS: no.
 * Entry: the parameter byte after the command. Exit: the script is left until the next pass.
 */
u16 EventTintBackgrounds(u16 a_in)
{
    u16 a;

    wr8(color_range_first, 4 * 2);
    wr8(color_range_end, 120 * 2);
    a = change_background_colours(EventTintAmounts(a_in));
    return end_pass(a, 2);
}

/*
 * @routine C0:A640 EventTintBackgroundRange
 * WHAT IT DOES: Event command $51: changes some of the background colours by one step.
 * HOW: As command $50, for the colours from the first to the last named.
 * WAITS: no.
 * Entry: parameter, first and last colour after the command. Exit: the script is left until
 * the next pass.
 */
u16 EventTintBackgroundRange(u16 a_in)
{
    u16 a;

    take_colour_range();
    a = change_background_colours(EventTintAmounts(a_in));
    return end_pass(a, 4);
}

/*
 * @routine C0:A686 EventTintSprites
 * WHAT IT DOES: Event command $52: changes all the sprite colours by one step.
 * HOW: First and end offset are both zero, which goes round the whole 256 bytes.
 * WAITS: no.
 * Entry: the parameter byte after the command. Exit: the script is left until the next pass.
 */
u16 EventTintSprites(u16 a_in)
{
    u16 a;

    wr8(color_range_first, 0);
    wr8(color_range_end, 0);
    a = change_sprite_colours(EventTintAmounts(a_in));
    return end_pass(a, 2);
}

/*
 * @routine C0:A6C5 EventTintSpriteRange
 * WHAT IT DOES: Event command $53: changes some of the sprite colours by one step.
 * HOW: As command $52, for the colours from the first to the last named.
 * WAITS: no.
 * Entry: parameter, first and last colour after the command. Exit: the script is left until
 * the next pass.
 */
u16 EventTintSpriteRange(u16 a_in)
{
    u16 a;

    take_colour_range();
    a = change_sprite_colours(EventTintAmounts(a_in));
    return end_pass(a, 4);
}

/*
 * @routine C0:A70B EventTintAmounts
 * WHAT IT DOES: Reads a tint command's parameter: which change, on red, green and blue, how strong.
 * HOW: Bits 0 and 1 choose the strength from three small tables; bit 4 lets red have it
 * (to $1A), bit 3 green (to $20) and bit 2 blue (to $1B), the others getting zero. With
 * bit 7 set all three are turned over within their bits.
 * WAITS: no.
 * Entry: the parameter in $EB. Exit: its top three bits, 0 to 7.
 */
u8 EventTintAmounts(u16 a_in)
{
    enum { RED = 0x1F, GREEN = 0x03E0, BLUE_HIGH = 0x7C };
    u16 strength;

    wr8(field_scratch_1, 0);
    wr8(field_scratch_1 + 1, 0);
    wr8(field_scratch_4, 0);
    wr8(field_scratch_4 + 1, 0);
    strength = W(HI(a_in), (rd8(event_parameters) & 3) << 1);
    if (rd8(event_parameters) & 0x10) {
        wr8(field_scratch_1, rd8(tint_red_table + strength));
    }
    if (rd8(event_parameters) & 0x08) {
        wr16(field_scratch_4, rd16(tint_green_table + strength));
    }
    if (rd8(event_parameters) & 0x04) {
        wr8(field_scratch_1 + 1, rd8(tint_blue_table + strength));
    }
    if (rd8(event_parameters) & 0x80) {
        u8 red = rd8(field_scratch_1);
        u8 blue;
        u16 green;

        red ^= rd8(all_ones_word);
        wr8(field_scratch_1, red & RED);
        blue = rd8(field_scratch_1 + 1);
        blue ^= rd8(all_ones_word);
        wr8(field_scratch_1 + 1, blue & BLUE_HIGH);
        green = rd16(field_scratch_4);
        green ^= rd16(all_ones_word);
        wr16(field_scratch_4, green & GREEN);
    }
    return rd8(event_parameters) >> 5;
}

/*
 * @routine C0:A9FA EventLoadPalette
 * WHAT IT DOES: Event command $60: puts another sixteen colours in one of the palettes.
 * HOW: Copies 32 bytes from E6:8000 to both the kept palettes at $7200 and those on
 * show at $7400. Palettes 8 to 15 are the sprites'.
 * WAITS: no.
 * Entry: the palette to fill and the set in ROM, after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventLoadPalette(void)
{
    enum { COLOURS = 16 };
    u16 to = (u16)((rd16(event_parameters) & 0xFF) << 5);
    u16 from = (u16)((rd16(event_parameters + 1) & 0xFF) << 5);

    wr16(field_scratch_3, COLOURS);
    do {
        u16 colour = rd16(object_colour_sets + from);

        wr16(background_colours_kept + to, colour);
        wr16(background_colours + to, colour);
        from += 2;
        to += 2;
    } while (dec16(field_scratch_3) != 0);
    return next_command(0, 3);
}

/*
 * @routine C0:AA3D EventColoursToOneShade
 * WHAT IT DOES: Event command $61: turns a range of colours into shades of one colour, such as grey.
 * HOW: The mean of a colour's red, green and blue, by the hardware divider, is put in all three;
 * a mask from an eight entry table then keeps the parts asked for. Reads the kept
 * palettes at $7200 and writes those on show at $7400.
 * WAITS: no.
 * Entry: the shade, the first and the last colour after the command. Exit: what the
 * script's next commands leave.
 */
u16 EventColoursToOneShade(u16 a_in)
{
    u16 shade = W(HI(a_in), rd8(event_parameters) << 1);
    u8 past_last;
    u8 left_low;
    u16 left;
    u16 colour;

    wr16(field_scratch_4, rd16(shade_mask_table + shade));
    past_last = (u8)(rd8(event_parameters + 2) + 1);
    left_low = (u8)(past_last - rd8(event_parameters + 1));
    left = left_low;
    colour = (u16)(rd8(event_parameters + 1) << 1);
    /* A range of 256 colours would start `left` at zero and go round 65536 times. */
    do {
        u8 red = rd8(background_colours_kept + colour) & 0x1F;
        u8 blue = (rd8(background_colours_kept + 1 + colour) >> 2) & 0x1F;
        u16 sum;
        u16 mean;
        u16 grey;

        wr8(field_scratch_3, red);
        wr8(field_scratch_3, (u8)(blue + rd8(field_scratch_3)));
        wr8(field_scratch_3 + 1, 0);
        sum = (rd16(background_colours_kept + colour) >> 5) & 0x1F;
        sum = (u16)(sum + rd16(field_scratch_3));
        wr16(WRDIVL, sum);
        wr8(WRDIVB, 3);
        colour += 2;

        mean = (u8)(rd8(RDDIVL) << 2);
        grey = W(mean, rd8(RDDIVL));
        wr16(field_scratch_3, grey);
        mean = rd16(RDDIVL);
        grey = (u16)(W(LO(mean), HI(mean)) >> 3);
        grey |= rd16(field_scratch_3);
        grey &= rd16(field_scratch_4);
        wr16(object_colours_kept + 254 + colour, grey);
        left--;
    } while (left != 0);
    return next_command(0, 4);
}
