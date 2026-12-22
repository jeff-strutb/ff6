/* The palettes of battle animations. */
#include "ff6.h"

/* Greys the colours from one byte offset in the palettes up to another, but only while
   the battle is shown in grey. */
static u16 grey_if_asked(u16 kept, u16 from, u16 to)
{
    u8 grey = rd8(pause_forbidden);

    if (grey == 0) {
        return kept & 0xFF00;
    }
    wr16(display_scratch_5, from);
    wr16(display_scratch_6, to);
    return BattleGfxColoursToOneTint();
}

/* Copies words of an animation palette to several places at once. A palette number is
   8 colours. */
static void load_colours(u16 number, u8 bytes, const u32 *places, u8 count)
{
    u16 from = number << 4;

    for (u8 i = 0; i != bytes; i += 2) {
        u16 colour = rd16(animation_colours + (u16)(from + i));
        for (u8 k = 0; k != count; k++) {
            wr16(places[k] + i, colour);
        }
    }
}

/*
 * @routine C1:9BD4 BattleGfxLoadSpriteAnimationColours
 * WHAT IT DOES: Loads the 8 colours of an animation's sprites.
 * HOW: Into both halves of sprite palette 3, in the working palettes and in the ones
 * that are kept to go back to. Greyed when the battle is shown in grey.
 * WAITS: no.
 * Entry: palette number, 8 colours each from D2:6000. Exit: 0.
 */
u16 BattleGfxLoadSpriteAnimationColours(u16 number)
{
    static const u32 PLACES[] = { animation_palette_half_a, battle_colours_kept + 352, animation_palette_half_b, (battle_colours_kept + 368) };

    load_colours(number, 0x10, PLACES, 4);
    return grey_if_asked(0, 0x0160, 0x0180);
}

/*
 * @routine C1:9C0D BattleGfxLoadUpperSpriteColours
 * WHAT IT DOES: Loads the upper 8 colours of sprite palette 3 from the short list at C2:B07D.
 * HOW: 16 bytes, into the working palettes only.
 * WAITS: no.
 * Entry: number in the list, in the low byte; the high byte is 0. Exit: the last byte copied.
 */
u16 BattleGfxLoadUpperSpriteColours(u16 number)
{
    u16 from = W(HI(number), LO(number) << 4);
    u8 part = 0;

    for (u8 i = 0; i != 0x10; i++) {
        part = rd8(short_colour_list + (u16)(from + i));
        wr8(animation_palette_half_b + i, part);
    }
    return part;
}

/*
 * @routine C1:9C23 BattleGfxLoadLayer1AnimationColours
 * WHAT IT DOES: Loads the 8 colours of an animation drawn on background layer 1.
 * HOW: Into both halves of background palettes 3 and 4, in the working palettes and in
 * the kept ones, so that all four halves show the same colours. Only palette 3 is greyed.
 * WAITS: no.
 * Entry: palette number, 8 colours each from D2:6000. Exit: 0.
 */
u16 BattleGfxLoadLayer1AnimationColours(u16 number)
{
    static const u32 PLACES[] = {
        layer_palettes, layer_palettes + 16,
#if JP
        (jp_layer_palettes + 32),
#else
        (layer_palettes + VER(32, 80)),
#endif
        (layer_palettes + 48), layer_palettes_copy, layer_palettes_copy + 16, layer_palettes_copy + 32, (layer_palettes_copy + 48)
    };

    load_colours(number, 0x10, PLACES, 8);
    return grey_if_asked(0, 0x0060, 0x0080);
}

/*
 * @routine C1:9C68 BattleGfxLoadLayer3AnimationColours
 * WHAT IT DOES: Loads the 4 colours of an animation drawn on background layer 3.
 * HOW: Into the four colour palette 4, in the working palettes and in the kept ones; the
 * same palette serves the message line. Then goes on into the greying.
 * WAITS: no.
 * Entry: palette number, 8 colours each from D2:6000, of which 4 are taken. Exit: 0.
 */
u16 BattleGfxLoadLayer3AnimationColours(u16 number)
{
    static const u32 PLACES[] = { battle_colours + 32, (battle_colours_kept + 32) };

    load_colours(number, 8, PLACES, 2);
    return BattleGfxGreyLayer3Colours(0);
}

/*
 * @routine C1:9C87 BattleGfxGreyLayer3Colours
 * WHAT IT DOES: Greys the four colours of layer 3's palette 4 when the battle is shown in grey.
 * HOW: $628A tells; the greying takes byte offsets $20 to $28 of the palettes.
 * WAITS: no.
 * Entry: only the high byte of `kept` counts. Exit: that high byte with 0 below, or 0
 * after greying.
 */
u16 BattleGfxGreyLayer3Colours(u16 kept)
{
    return grey_if_asked(kept, 0x0020, 0x0028);
}
