/* One step of the palette effects an event can put on the field's colors. */
#include "ff6.h"

/*
 * A color is 0BBBBBGG GGGRRRRR. Each effect takes a color apart into red (low
 * byte), blue (high byte) and green (across both), changes each on its own
 * scale and puts them together again: red and blue are left at $1E and $1F,
 * where the 16-bit green is laid over them.
 *
 * $DF and $E0 are the first color to change and the end of the range, as byte
 * offsets. $1A, $1B and $20 are the red, blue and green the effect goes by.
 */
enum { RED = 0x1F, BLUE = 0x7C, GREEN = 0x03E0 };
enum { ONE_BLUE = 0x04, ONE_GREEN = 0x0020 };

/* Lays the green over the red and blue already at $1E and stores the color. */
static void put_color(u32 color, u16 green)
{
    wr16(color, green | rd16(field_scratch_3));
}

/* Every component below its limit goes up by one. */
static void step_up_to_limit(u32 shown)
{
    u8 i = rd8(color_range_first);

    do {
        u8 red = rd8(shown + i) & RED;
        if (red < rd8(field_scratch_1)) {
            red++;
        }
        wr8(field_scratch_3, red);

        u8 blue = rd8(shown + 1 + i) & BLUE;
        if (blue < rd8(field_scratch_1 + 1)) {
            blue = (u8)(blue + ONE_BLUE);
        }
        wr8(field_scratch_3 + 1, blue);

        u16 green = rd16(shown + i) & GREEN;
        if (green < rd16(field_scratch_4)) {
            green = (u16)(green + ONE_GREEN);
        }
        put_color(shown + i, green);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/* Every component above its limit goes down by one. */
static void step_down_to_limit(u32 shown)
{
    u8 i = rd8(color_range_first);

    do {
        u8 red = rd8(shown + i) & RED;
        if (red > rd8(field_scratch_1)) {
            red--;
        }
        wr8(field_scratch_3, red);

        u8 blue = rd8(shown + 1 + i) & BLUE;
        if (blue > rd8(field_scratch_1 + 1)) {
            blue = (u8)(blue - ONE_BLUE);
        }
        wr8(field_scratch_3 + 1, blue);

        u16 green = rd16(shown + i) & GREEN;
        if (green > rd16(field_scratch_4)) {
            green = (u16)(green - ONE_GREEN);
        }
        put_color(shown + i, green);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/*
 * Every component that differs from the loaded palette's goes down by one. The
 * subtraction borrows the compare's carry: from below the goal, blue and green
 * lose one unit of their lowest bit more.
 */
static void step_down_to_loaded(u32 shown, u32 loaded)
{
    u8 i = rd8(color_range_first);

    do {
        wr8(field_scratch_1, rd8(loaded + i) & RED);
        u8 red = rd8(shown + i) & RED;
        if (red != rd8(field_scratch_1)) {
            red--;
        }
        wr8(field_scratch_3, red);

        wr8(field_scratch_1 + 1, rd8(loaded + 1 + i) & BLUE);
        u8 blue = rd8(shown + 1 + i) & BLUE;
        u8 blue_goal = rd8(field_scratch_1 + 1);
        if (blue != blue_goal) {
            blue = (u8)(blue - ONE_BLUE - (blue < blue_goal));
        }
        wr8(field_scratch_3 + 1, blue);

        wr16(field_scratch_4, rd16(loaded + i) & GREEN);
        u16 green = rd16(shown + i) & GREEN;
        u16 green_goal = rd16(field_scratch_4);
        if (green != green_goal) {
            green = (u16)(green - ONE_GREEN - (green < green_goal));
        }
        put_color(shown + i, green);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/*
 * Every component that differs from the loaded palette's goes up by one. The
 * addition takes the compare's carry: from above the goal, blue and green gain
 * one unit of their lowest bit more.
 */
static void step_up_to_loaded(u32 shown, u32 loaded)
{
    u8 i = rd8(color_range_first);

    do {
        wr8(field_scratch_1, rd8(loaded + i) & RED);
        u8 red = rd8(shown + i) & RED;
        if (red != rd8(field_scratch_1)) {
            red++;
        }
        wr8(field_scratch_3, red);

        wr8(field_scratch_1 + 1, rd8(loaded + 1 + i) & BLUE);
        u8 blue = rd8(shown + 1 + i) & BLUE;
        u8 blue_goal = rd8(field_scratch_1 + 1);
        if (blue != blue_goal) {
            blue = (u8)(blue + ONE_BLUE + (blue > blue_goal));
        }
        wr8(field_scratch_3 + 1, blue);

        wr16(field_scratch_4, rd16(loaded + i) & GREEN);
        u16 green = rd16(shown + i) & GREEN;
        u16 green_goal = rd16(field_scratch_4);
        if (green != green_goal) {
            green = (u16)(green + ONE_GREEN + (green > green_goal));
        }
        put_color(shown + i, green);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/* Adds full red, blue and green to every color, each held at its most: white. */
static void turn_white(u32 shown)
{
    wr8(field_scratch_1, RED);
    wr8(field_scratch_1 + 1, BLUE);
    wr16(field_scratch_4, GREEN);

    u8 i = rd8(color_range_first);
    do {
        u8 red = rd8(shown + i) & RED;
        red = (u8)(red + rd8(field_scratch_1));
        wr8(field_scratch_3, red < RED ? red : RED);

        u8 blue = rd8(shown + 1 + i) & BLUE;
        blue = (u8)(blue + rd8(field_scratch_1 + 1));
        wr8(field_scratch_3 + 1, blue < BLUE ? blue : BLUE);

        u16 green = rd16(shown + i) & GREEN;
        green = (u16)(green + rd16(field_scratch_4));
        put_color(shown + i, green < GREEN ? green : GREEN);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/* Adds four units to the amounts, then takes them from every color, not below zero. */
static void subtract_amounts(u32 shown)
{
    wr8(field_scratch_1, (u8)(rd8(field_scratch_1) + 4));
    wr8(field_scratch_1 + 1, (u8)(rd8(field_scratch_1 + 1) + 4 * ONE_BLUE));
    wr16(field_scratch_4, (u16)(rd16(field_scratch_4) + 4 * ONE_GREEN));

    u8 i = rd8(color_range_first);
    do {
        u8 red = rd8(shown + i) & RED;
        red = (u8)(red - rd8(field_scratch_1));
        wr8(field_scratch_3, red & 0x80 ? 0 : red);

        u8 blue = rd8(shown + 1 + i) & BLUE;
        blue = (u8)(blue - rd8(field_scratch_1 + 1));
        wr8(field_scratch_3 + 1, blue & 0x80 ? 0 : blue);

        u16 green = rd16(shown + i) & GREEN;
        green = (u16)(green - rd16(field_scratch_4));
        put_color(shown + i, green & 0x8000 ? 0 : green);
        i = (u8)(i + 2);
    } while (i != rd8(color_range_end));
}

/* Puts the 128 loaded colors back on show, eight to a pass. */
static void restore_loaded(u32 shown, u32 loaded)
{
    u8 row = rd8(zero_word);

    do {
        for (u8 at = 0; at < 16; at += 2) {
            wr16(shown + at + row, rd16(loaded + at + row));
        }
        row = (u8)(row + 16);
    } while (row != 0);
}

/*
 * @routine C0:1147 FieldBgColorsStepUpToLimit
 * WHAT IT DOES: Brightens a range of the background colors by one step, up to
 * a given color.
 * HOW: Red, blue and green each go up by one unit while they are below the
 * limits at $1A, $1B and $20.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the limits. Exit: zero.
 */
u16 FieldBgColorsStepUpToLimit(void)
{
    step_up_to_limit(background_colours);
    return 0;
}

/*
 * @routine C0:118B FieldBgColorsStepDownToLoaded
 * WHAT IT DOES: Brings a range of the background colors one step down towards
 * the palette the map was loaded with.
 * HOW: Each component that is not yet the loaded one goes down by one unit. It
 * only ever goes down, so it is right only after an effect that brightened. A
 * component below its goal loses one bit more in blue and green, since the
 * subtraction keeps the compare's borrow.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero.
 */
u16 FieldBgColorsStepDownToLoaded(void)
{
    step_down_to_loaded(background_colours, background_colours_kept);
    return 0;
}

/*
 * @routine C0:11E5 FieldBgColorsStepDownToLimit
 * WHAT IT DOES: Darkens a range of the background colors by one step, down to
 * a given color.
 * HOW: Red, blue and green each go down by one unit while they are above the
 * limits at $1A, $1B and $20.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the limits. Exit: zero.
 */
u16 FieldBgColorsStepDownToLimit(void)
{
    step_down_to_limit(background_colours);
    return 0;
}

/*
 * @routine C0:122F FieldBgColorsStepUpToLoaded
 * WHAT IT DOES: Brings a range of the background colors one step up towards
 * the palette the map was loaded with.
 * HOW: Each component that is not yet the loaded one goes up by one unit. It
 * only ever goes up, so it is right only after an effect that darkened. A
 * component above its goal gains one bit more in blue and green, since the
 * addition keeps the compare's carry.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero.
 */
u16 FieldBgColorsStepUpToLoaded(void)
{
    step_up_to_loaded(background_colours, background_colours_kept);
    return 0;
}

/*
 * @routine C0:1289 FieldBgColorsWhite
 * WHAT IT DOES: Turns a range of the background colors white.
 * HOW: Adds full red, blue and green and holds each at its most.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero; the amounts are left at $1A,
 * $1B and $20.
 */
u16 FieldBgColorsWhite(void)
{
    turn_white(background_colours);
    return 0;
}

/*
 * @routine C0:12E5 FieldBgColorsSubtract
 * WHAT IT DOES: Darkens a range of the background colors by a given amount at once.
 * HOW: Adds four units to the amounts at $1A, $1B and $20, then takes them from
 * each component; what falls below zero is zero.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the amounts. Exit: zero.
 */
u16 FieldBgColorsSubtract(void)
{
    subtract_amounts(background_colours);
    return 0;
}

/*
 * @routine C0:1344 FieldBgColorsRestore
 * WHAT IT DOES: Puts back all the background colors as the map was loaded with them.
 * HOW: Copies the 128 colors of the loaded palette over the shown one, whatever
 * the range at $DF and $E0 is.
 * WAITS: no.
 * Entry: nothing. Exit: zero.
 */
u16 FieldBgColorsRestore(void)
{
    restore_loaded(background_colours, background_colours_kept);
    return 0;
}

/*
 * @routine C0:138F FieldSpriteColorsStepUpToLimit
 * WHAT IT DOES: Brightens a range of the sprite colors by one step, up to a
 * given color.
 * HOW: As FieldBgColorsStepUpToLimit, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the limits. Exit: zero.
 */
u16 FieldSpriteColorsStepUpToLimit(void)
{
    step_up_to_limit(object_colours);
    return 0;
}

/*
 * @routine C0:13D3 FieldSpriteColorsStepDownToLoaded
 * WHAT IT DOES: Brings a range of the sprite colors one step down towards the
 * palette that was loaded.
 * HOW: As FieldBgColorsStepDownToLoaded, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero.
 */
u16 FieldSpriteColorsStepDownToLoaded(void)
{
    step_down_to_loaded(object_colours, object_colours_kept);
    return 0;
}

/*
 * @routine C0:142D FieldSpriteColorsStepDownToLimit
 * WHAT IT DOES: Darkens a range of the sprite colors by one step, down to a
 * given color.
 * HOW: As FieldBgColorsStepDownToLimit, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the limits. Exit: zero.
 */
u16 FieldSpriteColorsStepDownToLimit(void)
{
    step_down_to_limit(object_colours);
    return 0;
}

/*
 * @routine C0:1477 FieldSpriteColorsStepUpToLoaded
 * WHAT IT DOES: Brings a range of the sprite colors one step up towards the
 * palette that was loaded.
 * HOW: As FieldBgColorsStepUpToLoaded, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero.
 */
u16 FieldSpriteColorsStepUpToLoaded(void)
{
    step_up_to_loaded(object_colours, object_colours_kept);
    return 0;
}

/*
 * @routine C0:14D1 FieldSpriteColorsWhite
 * WHAT IT DOES: Turns a range of the sprite colors white.
 * HOW: As FieldBgColorsWhite, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0. Exit: zero; the amounts are left at $1A,
 * $1B and $20.
 */
u16 FieldSpriteColorsWhite(void)
{
    turn_white(object_colours);
    return 0;
}

/*
 * @routine C0:152D FieldSpriteColorsSubtract
 * WHAT IT DOES: Darkens a range of the sprite colors by a given amount at once.
 * HOW: As FieldBgColorsSubtract, on the sprite half of the palette.
 * WAITS: no.
 * Entry: the range at $DF and $E0, the amounts. Exit: zero.
 */
u16 FieldSpriteColorsSubtract(void)
{
    subtract_amounts(object_colours);
    return 0;
}

/*
 * @routine C0:158C FieldSpriteColorsRestore
 * WHAT IT DOES: Puts back all the sprite colors as they were loaded.
 * HOW: Copies the 128 colors of the loaded palette over the shown one.
 * WAITS: no.
 * Entry: nothing. Exit: zero.
 */
u16 FieldSpriteColorsRestore(void)
{
    restore_loaded(object_colours, object_colours_kept);
    return 0;
}
