/* One step of the changes an event can make to the field's colours. */
#include <string.h>

#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

/*
 * A colour is one number: red in the lowest five bits, then green, then blue. A range of colours goes round at the
 * 128 of its half, and the whole range is done at least once: from 0 up to 0 is all of them.
 */
enum { COLOUR_COUNT = 128, MOST = 31, WHITE = 0x7FFF };

/* The two halves: the backgrounds' colours and the objects'. */
enum { BACKGROUNDS = 0, SPRITES_HALF = FIRST_OBJECT_COLOUR };

static ColourParts parts_of(u16 colour)
{
    return (ColourParts){ .red = colour & MOST, .green = (colour >> 5) & MOST, .blue = (colour >> 10) & MOST };
}

static u16 colour_of(ColourParts parts)
{
    return (u16)(parts.red | parts.green << 5 | parts.blue << 10);
}

static u8 next_place(u8 place)
{
    return (place + 1) % COLOUR_COUNT;
}

/* Every part below its limit goes up by one. */
static void step_up_to_limit(unsigned half, u8 first, u8 end, ColourParts limit)
{
    u16 *shown = &field_colours[half];
    u8 i = first;

    do {
        ColourParts parts = parts_of(shown[i]);

        parts.red += parts.red < limit.red;
        parts.green += parts.green < limit.green;
        parts.blue += parts.blue < limit.blue;
        shown[i] = colour_of(parts);
        i = next_place(i);
    } while (i != end);
}

/* Every part above its limit goes down by one. */
static void step_down_to_limit(unsigned half, u8 first, u8 end, ColourParts limit)
{
    u16 *shown = &field_colours[half];
    u8 i = first;

    do {
        ColourParts parts = parts_of(shown[i]);

        parts.red -= parts.red > limit.red;
        parts.green -= parts.green > limit.green;
        parts.blue -= parts.blue > limit.blue;
        shown[i] = colour_of(parts);
        i = next_place(i);
    } while (i != end);
}

/* Every part goes one step towards the kept colour's. */
static u8 part_towards(u8 part, u8 goal)
{
    return part < goal ? part + 1 : part > goal ? part - 1 : part;
}

static void step_to_kept(unsigned half, u8 first, u8 end)
{
    u16 *shown = &field_colours[half];
    const u16 *kept = &field_colours_kept[half];
    u8 i = first;

    do {
        ColourParts parts = parts_of(shown[i]);
        ColourParts goal = parts_of(kept[i]);

        parts.red = part_towards(parts.red, goal.red);
        parts.green = part_towards(parts.green, goal.green);
        parts.blue = part_towards(parts.blue, goal.blue);
        shown[i] = colour_of(parts);
        i = next_place(i);
    } while (i != end);
}

static void turn_white(unsigned half, u8 first, u8 end)
{
    u8 i = first;

    do {
        field_colours[half + i] = WHITE;
        i = next_place(i);
    } while (i != end);
}

/* Takes an amount and four more from a part, not below zero. */
static u8 part_less(u8 part, u8 amount)
{
    int left = part - (amount + 4);

    return left > 0 ? (u8)left : 0;
}

static void subtract_amounts(unsigned half, u8 first, u8 end, ColourParts amounts)
{
    u16 *shown = &field_colours[half];
    u8 i = first;

    do {
        ColourParts parts = parts_of(shown[i]);

        parts.red = part_less(parts.red, amounts.red);
        parts.green = part_less(parts.green, amounts.green);
        parts.blue = part_less(parts.blue, amounts.blue);
        shown[i] = colour_of(parts);
        i = next_place(i);
    } while (i != end);
}

static void restore_kept(unsigned half)
{
    memcpy(&field_colours[half], &field_colours_kept[half], COLOUR_COUNT * sizeof field_colours[0]);
}

/*
 * @routine C0:1147 FieldBgColorsStepUpToLimit
 * WHAT IT DOES: Brightens a range of the backgrounds' colours by one step, up to a given colour.
 */
void FieldBgColorsStepUpToLimit(u8 first, u8 end, ColourParts limit)
{
    step_up_to_limit(BACKGROUNDS, first, end, limit);
}

/*
 * @routine C0:118B FieldBgColorsStepDownToLoaded
 * WHAT IT DOES: Brings a range of the backgrounds' colours one step back to the kept ones, after an effect that
 * brightened them. Parts of a colour that are too dark come back too.
 */
void FieldBgColorsStepDownToLoaded(u8 first, u8 end)
{
    step_to_kept(BACKGROUNDS, first, end);
}

/*
 * @routine C0:11E5 FieldBgColorsStepDownToLimit
 * WHAT IT DOES: Darkens a range of the backgrounds' colours by one step, down to a given colour.
 */
void FieldBgColorsStepDownToLimit(u8 first, u8 end, ColourParts limit)
{
    step_down_to_limit(BACKGROUNDS, first, end, limit);
}

/*
 * @routine C0:122F FieldBgColorsStepUpToLoaded
 * WHAT IT DOES: Brings a range of the backgrounds' colours one step back to the kept ones, after an effect that
 * darkened them. Parts of a colour that are too bright come back too.
 */
void FieldBgColorsStepUpToLoaded(u8 first, u8 end)
{
    step_to_kept(BACKGROUNDS, first, end);
}

/*
 * @routine C0:1289 FieldBgColorsWhite
 * WHAT IT DOES: Turns a range of the backgrounds' colours white.
 */
void FieldBgColorsWhite(u8 first, u8 end)
{
    turn_white(BACKGROUNDS, first, end);
}

/*
 * @routine C0:12E5 FieldBgColorsSubtract
 * WHAT IT DOES: Darkens a range of the backgrounds' colours at once, by the given amounts and four more of each.
 */
void FieldBgColorsSubtract(u8 first, u8 end, ColourParts amounts)
{
    subtract_amounts(BACKGROUNDS, first, end, amounts);
}

/*
 * @routine C0:1344 FieldBgColorsRestore
 * WHAT IT DOES: Puts back all the backgrounds' colours as they are kept.
 */
void FieldBgColorsRestore(void)
{
    restore_kept(BACKGROUNDS);
}

/*
 * @routine C0:138F FieldSpriteColorsStepUpToLimit
 * WHAT IT DOES: Brightens a range of the sprites' colours by one step, up to a given colour.
 */
void FieldSpriteColorsStepUpToLimit(u8 first, u8 end, ColourParts limit)
{
    step_up_to_limit(SPRITES_HALF, first, end, limit);
}

/*
 * @routine C0:13D3 FieldSpriteColorsStepDownToLoaded
 * WHAT IT DOES: Brings a range of the sprites' colours one step back to the kept ones, after an effect that brightened
 * them. Parts of a colour that are too dark come back too.
 */
void FieldSpriteColorsStepDownToLoaded(u8 first, u8 end)
{
    step_to_kept(SPRITES_HALF, first, end);
}

/*
 * @routine C0:142D FieldSpriteColorsStepDownToLimit
 * WHAT IT DOES: Darkens a range of the sprites' colours by one step, down to a given colour.
 */
void FieldSpriteColorsStepDownToLimit(u8 first, u8 end, ColourParts limit)
{
    step_down_to_limit(SPRITES_HALF, first, end, limit);
}

/*
 * @routine C0:1477 FieldSpriteColorsStepUpToLoaded
 * WHAT IT DOES: Brings a range of the sprites' colours one step back to the kept ones, after an effect that darkened
 * them. Parts of a colour that are too bright come back too.
 */
void FieldSpriteColorsStepUpToLoaded(u8 first, u8 end)
{
    step_to_kept(SPRITES_HALF, first, end);
}

/*
 * @routine C0:14D1 FieldSpriteColorsWhite
 * WHAT IT DOES: Turns a range of the sprites' colours white.
 */
void FieldSpriteColorsWhite(u8 first, u8 end)
{
    turn_white(SPRITES_HALF, first, end);
}

/*
 * @routine C0:152D FieldSpriteColorsSubtract
 * WHAT IT DOES: Darkens a range of the sprites' colours at once, by the given amounts and four more of each.
 */
void FieldSpriteColorsSubtract(u8 first, u8 end, ColourParts amounts)
{
    subtract_amounts(SPRITES_HALF, first, end, amounts);
}

/*
 * @routine C0:158C FieldSpriteColorsRestore
 * WHAT IT DOES: Puts back all the sprites' colours as they are kept.
 */
void FieldSpriteColorsRestore(void)
{
    restore_kept(SPRITES_HALF);
}
