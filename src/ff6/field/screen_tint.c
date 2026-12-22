/* The colored light laid over the field: its fade and the map's own setting. */
#include "ff6.h"

/*
 * @routine C0:1123 FieldTintStart
 * WHAT IT DOES: Starts tinting the screen with a color, from an event command.
 * HOW: The command byte holds the color's blue, green and red bits at the top,
 * the speed in bits 3 and 4 and the strength in bits 0 to 2. The color bits and
 * the strength as 4 * strength + 3 go to $54; the speed picks one of four fade
 * steps, all with the top bit that makes the tint grow, for $4B. The vertical
 * blank does the rest.
 * WAITS: no.
 * Entry: the command byte in the low half; the high half is part of the table
 * index and is zero. Exit: nothing.
 */
void FieldTintStart(u16 a)
{
    u8 command = LO(a);

    wr8(field_scratch_1, command & 0xE0);
    u8 strength = (u8)(((command & 0x07) << 2) + 3);
    strength |= rd8(field_scratch_1);
    wr8(tint_colour, strength);

    u16 speed = W(HI(a), (command & 0x18) >> 3);
    wr8(tint_step, rd8(tint_steps + speed));
}

/*
 * @routine C0:1638 FieldTintLoadMapSetting
 * WHAT IT DOES: Sets the color math and the main and sub screens the map asks for.
 * HOW: The map's setting number picks three bytes: which layers take part in
 * the color math ($4F), the main screen's layers ($51, layer 1 always on) and the
 * sub screen's ($53, and the register at once). $4E and $52 are the ones in use
 * now; while a tint is fading ($4B) they are left alone, and the fade's end
 * brings the new ones in.
 * WAITS: no.
 * Entry: the high half of a is part of the table index and is zero. Exit: nothing.
 */
void FieldTintLoadMapSetting(u16 a)
{
    u8 number = rd8(map_color_math_no);
    u8 index = (u8)(number << 1);
    index = (u8)(index + rd8(map_color_math_no));
    u16 at = W(HI(a), index);

    wr8(colour_math_layers_kept, rd8(color_math_settings + at));
    wr8(colour_math_control, 0x22);
    if (rd8(tint_step) == 0) {
        wr8(colour_math_layers, rd8(colour_math_layers_kept));
    }
    wr8(main_screen_layers, rd8(color_math_settings + 1 + at) | 0x01);

    u8 sub_screen = rd8(color_math_settings + 2 + at);
    wr8(sub_screen_layers_kept, sub_screen);
    wr8(TS, sub_screen);
    if (rd8(tint_step) == 0) {
        wr8(sub_screen_layers, rd8(sub_screen_layers_kept));
    }
}
