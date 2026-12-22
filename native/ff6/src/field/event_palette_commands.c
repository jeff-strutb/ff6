/*
 * event_palette_commands.c: event commands that change colours. They make the
 * colours to be shown out of the colours as they should be, which stay beside them.
 */
#include "data/field_events_tables.h"
#include "data/world_ground_tables.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "field/field_map.h"

u16 field_colours_kept[256];

enum { PART_MOST = 31, HALF_COLOURS = 128 };    /* of a colour's red, green or blue; the backgrounds' or the sprites' */

/* The change a tint command asks for, in the top three bits of its first operand; every other number restores. */
typedef enum TintChange {
    TINT_RESTORES, TINT_UP_TO_LIMIT, TINT_WHITE, TINT_DOWN_TO_LOADED, TINT_DOWN_TO_LIMIT, TINT_SUBTRACTS,
    TINT_UP_TO_LOADED
} TintChange;

static TintChange tint_change(u8 order)
{
    return (TintChange)(order >> 5);
}

/*
 * @routine C0:A70B EventTintAmounts
 * WHAT IT DOES: Reads a tint command's first operand: how strong it is on red, green and blue.
 * HOW: Two bits choose the strength, three which of the parts have it, the others getting none. A further bit turns all
 * three over, so that what was none becomes the most.
 */
static ColourParts EventTintAmounts(u8 order)
{
    enum { STRENGTH = 0x03, BLUE = 0x04, GREEN = 0x08, RED = 0x10, TURNED_OVER = 0x80 };
    const TintStrength *strength = &tint_strengths[order & STRENGTH];
    ColourParts parts = {
        .red = (order & RED) ? strength->red : 0,
        .green = (order & GREEN) ? strength->green : 0,
        .blue = (order & BLUE) ? strength->blue : 0
    };

    if (order & TURNED_OVER) {
        parts.red = (u8)(PART_MOST - parts.red);
        parts.green = (u8)(PART_MOST - parts.green);
        parts.blue = (u8)(PART_MOST - parts.blue);
    }
    return parts;
}

static void tint_backgrounds(u8 order, u8 first, u8 end)
{
    ColourParts parts = EventTintAmounts(order);

    switch (tint_change(order)) {
    case TINT_UP_TO_LIMIT:
        FieldBgColorsStepUpToLimit(first, end, parts);
        break;
    case TINT_WHITE:
        FieldBgColorsWhite(first, end);
        break;
    case TINT_DOWN_TO_LOADED:
        FieldBgColorsStepDownToLoaded(first, end);
        break;
    case TINT_DOWN_TO_LIMIT:
        FieldBgColorsStepDownToLimit(first, end, parts);
        break;
    case TINT_SUBTRACTS:
        FieldBgColorsSubtract(first, end, parts);
        break;
    case TINT_UP_TO_LOADED:
        FieldBgColorsStepUpToLoaded(first, end);
        break;
    case TINT_RESTORES:
    default:
        FieldBgColorsRestore();
        break;
    }
}

static void tint_sprites(u8 order, u8 first, u8 end)
{
    ColourParts parts = EventTintAmounts(order);

    switch (tint_change(order)) {
    case TINT_UP_TO_LIMIT:
        FieldSpriteColorsStepUpToLimit(first, end, parts);
        break;
    case TINT_WHITE:
        FieldSpriteColorsWhite(first, end);
        break;
    case TINT_DOWN_TO_LOADED:
        FieldSpriteColorsStepDownToLoaded(first, end);
        break;
    case TINT_DOWN_TO_LIMIT:
        FieldSpriteColorsStepDownToLimit(first, end, parts);
        break;
    case TINT_SUBTRACTS:
        FieldSpriteColorsSubtract(first, end, parts);
        break;
    case TINT_UP_TO_LOADED:
        FieldSpriteColorsStepUpToLoaded(first, end);
        break;
    case TINT_RESTORES:
    default:
        FieldSpriteColorsRestore();
        break;
    }
}

/* The script gives the first colour and the last. For the sprites it may count them from the backgrounds' first or from
   their own. */
static u8 range_first(const u8 *operand)
{
    return operand[1] % HALF_COLOURS;
}

static u8 range_end(const u8 *operand)
{
    return (operand[2] + 1) % HALF_COLOURS;
}

/*
 * @routine C0:A5FD EventTintBackgrounds
 * WHAT IT DOES: Event command 0x50: changes the background colours by one step, all but the first four, which are the
 * text's, and the last eight, which are the window's.
 */
EventTurn EventTintBackgrounds(const u8 *operand)
{
    tint_backgrounds(operand[0], 4, 120);
    return EventPassCommand(2);
}

/*
 * @routine C0:A640 EventTintBackgroundRange
 * WHAT IT DOES: Event command 0x51: changes some of the background colours by one step.
 */
EventTurn EventTintBackgroundRange(const u8 *operand)
{
    tint_backgrounds(operand[0], range_first(operand), range_end(operand));
    return EventPassCommand(4);
}

/*
 * @routine C0:A686 EventTintSprites
 * WHAT IT DOES: Event command 0x52: changes all the sprite colours by one step.
 */
EventTurn EventTintSprites(const u8 *operand)
{
    tint_sprites(operand[0], 0, 0);
    return EventPassCommand(2);
}

/*
 * @routine C0:A6C5 EventTintSpriteRange
 * WHAT IT DOES: Event command 0x53: changes some of the sprite colours by one step.
 */
EventTurn EventTintSpriteRange(const u8 *operand)
{
    tint_sprites(operand[0], range_first(operand), range_end(operand));
    return EventPassCommand(4);
}

/*
 * @routine C0:A9FA EventLoadPalette
 * WHAT IT DOES: Event command 0x60: puts another sixteen colours in one of the palettes, to keep and to show. Palettes
 * 8 to 15 are the sprites'.
 */
EventTurn EventLoadPalette(const u8 *operand)
{
    unsigned first = operand[0] * SET_COLOURS;

    for (unsigned n = 0; n < SET_COLOURS; n++) {
        u16 colour = object_colour_sets[operand[1]][n];

        field_colours_kept[first + n] = colour;
        field_colours[first + n] = colour;
    }
    return EventNextCommand(3);
}

/*
 * @routine C0:AA3D EventColoursToOneShade
 * WHAT IT DOES: Event command 0x61: turns a range of colours into shades of one colour, such as grey.
 * HOW: The mean of a colour's red, green and blue is put in all three; a mask then keeps the parts asked for.
 */
EventTurn EventColoursToOneShade(const u8 *operand)
{
    u16 mask = shade_masks[operand[0]];

    for (unsigned n = operand[1]; n <= operand[2]; n++) {
        u16 colour = field_colours_kept[n];
        unsigned mean = ((colour & PART_MOST) + (colour >> 5 & PART_MOST) + (colour >> 10 & PART_MOST)) / 3u;

        field_colours[n] = (u16)((mean | mean << 5 | mean << 10) & mask);
    }
    return EventNextCommand(4);
}
