/* Keeping the 16 characters' maps, squares and palettes in the saved game. */
#include "ff6.h"

enum {
    OBJECT_BYTES = 0x29,
    CHARACTERS = 16,
    PALETTE_BITS = 0x0E
};

/*
 * @routine C0:6E88 ObjectSavePlaces
 * WHAT IT DOES: Notes on which map and square each of the 16 characters is.
 * HOW: The map goes to $1F81, a word each; the square across and down, the place
 * in pixels divided by 16, to $1FD3, two bytes each.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 ObjectSavePlaces(void)
{
    u16 object = rd16(zero_word);
    u16 entry = object;
    do {
        wr16(saved_maps + entry, rd16(object_map + object));
        wr8(saved_squares + entry, (u8)(rd16(object_x + object) >> 4));
        wr8(saved_squares + 1 + entry, (u8)(rd16(object_y + object) >> 4));
        object = (u16)(object + OBJECT_BYTES);
        entry = (u16)(entry + 2);
    } while (entry != 2 * CHARACTERS);
    return 0;
}

/*
 * @routine C0:6EBF ObjectRestoreMaps
 * WHAT IT DOES: Gives each of the 16 characters the map noted for it.
 * HOW: Copies the words at $1F81 into the objects.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 ObjectRestoreMaps(void)
{
    u16 object = rd16(zero_word);
    u16 entry = object;
    do {
        wr16(object_map + object, rd16(saved_maps + entry));
        object = (u16)(object + OBJECT_BYTES);
        entry = (u16)(entry + 2);
    } while (entry != 2 * CHARACTERS);
    return 0;
}

/*
 * @routine C0:6EDA ObjectRestorePlaces
 * WHAT IT DOES: Puts each of the 16 characters on the square noted for it, drawn
 * with the usual priority.
 * HOW: The squares at $1FD3 times 16 are the places in pixels, with the parts of
 * a pixel cleared. Bit 5 of both attribute bytes is set; bit 4 stays.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 ObjectRestorePlaces(void)
{
    u16 object = rd16(zero_word);
    u16 entry = object;
    do {
        wr8(object_x_part + object, 0);
        wr8(object_y_part + object, 0);
        set8(object_upper_attributes + object, 0x20);
        set8(object_lower_attributes + object, 0x20);
        wr16(object_x + object, (u16)((rd16(saved_squares + entry) & 0xFF) << 4));
        wr16(object_y + object, (u16)((rd16(saved_squares + 1 + entry) & 0xFF) << 4));
        object = (u16)(object + OBJECT_BYTES);
        entry = (u16)(entry + 2);
    } while (entry != 2 * CHARACTERS);
    return 0;
}

/*
 * @routine C0:6F21 ObjectSavePalettes
 * WHAT IT DOES: Notes the palette of each of the 16 characters.
 * HOW: The palette bits of the first attribute byte go to $1F70, a byte each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectSavePalettes(void)
{
    u16 object = rd16(zero_word);
    u16 character = object;
    do {
        wr8(saved_palettes + character, rd8(object_upper_attributes + object) & PALETTE_BITS);
        object = (u16)(object + OBJECT_BYTES);
        character++;
    } while (character != CHARACTERS);
}

/* Puts a noted palette into one attribute byte and leaves its other bits. */
static void set_palette(u32 attributes, u16 character)
{
    u8 value = rd8(attributes) & (u8)~PALETTE_BITS;
    value |= rd8(saved_palettes + character);
    wr8(attributes, value);
}

/*
 * @routine C0:6F3D ObjectRestorePalettes
 * WHAT IT DOES: Gives each of the 16 characters the palette noted for it.
 * HOW: Puts the bits at $1F70 into both attribute bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectRestorePalettes(void)
{
    u16 object = rd16(zero_word);
    u16 character = object;
    do {
        set_palette(object_upper_attributes + object, character);
        set_palette(object_lower_attributes + object, character);
        object = (u16)(object + OBJECT_BYTES);
        character++;
    } while (character != CHARACTERS);
}
