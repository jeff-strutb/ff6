/* Battle animations: palettes changed by the script. */
#include "ff6.h"

/*
 * @routine C1:CB31 BattleGfxAnimRestoreThreePalettes
 * WHAT IT DOES: Script command: puts three sprite palettes back as they should be.
 * HOW: Copies 96 bytes from the clean colours at $7DA0 to those on show at $7FA0.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxAnimRestoreThreePalettes(void)
{
    u8 value = 0;

    for (u16 i = 0; i != 0x60; i++) {
        value = rd8(battle_colours_kept + 416 + i);
        wr8(member_palettes + 32 + i, value);
    }
    return value;
}

/*
 * @routine C1:CBCE BattleGfxAnimTakeLayerAPalette
 * WHAT IT DOES: Script command: gives the animation the palette at $7E60.
 * HOW: Far call to the routine in the next bank, which copies it to $7FC0.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimTakeLayerAPalette(void)
{
    return BattleGfxAnimationTakesLayerPalette();
}

/*
 * @routine C1:CBD3 BattleGfxAnimLoadPictureColoursB
 * WHAT IT DOES: Script command: loads the second palette of the picture chosen by $6169
 * into the last sprite palette.
 * HOW: Far call; 32 bytes from D2:7840 on go to $7FE0 and its clean copy.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimLoadPictureColoursB(void)
{
    return BattleGfxLoadPictureSpriteColours();
}

/*
 * @routine C1:CBDD BattleGfxAnimRandomPaletteOften
 * WHAT IT DOES: Script command: gives the animation one of eight palettes at random, each
 * eighth frame.
 * HOW: Far call to the routine in the next bank.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimRandomPaletteOften(u16 acc)
{
    return BattleGfxRandomAnimationColours(acc);
}

/*
 * @routine C1:CF7C BattleGfxAnimRandomPalette
 * WHAT IT DOES: Script command: gives the animation's sprites one of eight palettes at
 * random.
 * HOW: The palettes' numbers are at C1:CF74.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: A as the palette loader leaves it.
 */
u16 BattleGfxAnimRandomPalette(u16 acc)
{
    u8 pick = BattleGfxRandom(acc) & 7;
    u8 palette = rd8(random_anim_palettes + W(HI(acc), pick));

    return BattleGfxLoadSpriteAnimationColours(W(HI(acc), palette));
}

/*
 * @routine C1:D28A BattleGfxAnimCopyThreePalettes
 * WHAT IT DOES: Script command: shows the first three sprite palettes in the place of the
 * sixth to eighth.
 * HOW: Copies 96 bytes from $7F00 to $7FA0.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxAnimCopyThreePalettes(void)
{
    u8 value = 0;

    for (u16 i = 0; i != 0x60; i++) {
        value = rd8(enemy_palettes + i);
        wr8(member_palettes + 32 + i, value);
    }
    return value;
}

/*
 * @routine C1:D38B BattleGfxAnimLoadHalfPalette
 * WHAT IT DOES: Script command: loads eight colours into the first half of the fifth
 * sprite palette.
 * HOW: The parameter is a number in the list of animation palettes at D2:6000, 16 bytes
 * each. Only the colours on show at $7F80 are written, not their clean copy.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: 0.
 */
u16 BattleGfxAnimLoadHalfPalette(u16 acc, u16 arg)
{
    u16 palette = W(HI(acc), rd8(rd24(anim_script_at) + arg));
    u16 from = (u16)(palette << 4);

    for (u16 i = 0; i != 0x10; i += 2) {
        wr16(member_palettes + i, rd16(animation_colours + from));
        from += 2;
    }
    BattleGfxAnimSkipOne();
    return 0;
}

/*
 * @routine C1:D439 BattleGfxAnimLoadLayerAPalette
 * WHAT IT DOES: Script command: loads the first animation layer's palette.
 * HOW: The parameter is its number in the list at D2:6000; the loader writes $7E60 on
 * and the clean copy.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
 * it.
 */
u16 BattleGfxAnimLoadLayerAPalette(u16 acc, u16 arg)
{
    u16 left = BattleGfxLoadLayer1AnimationColours(W(HI(acc), rd8(rd24(anim_script_at) + arg)));

    BattleGfxAnimSkipOne();
    return left;
}

/*
 * @routine C1:D441 BattleGfxAnimLoadLayerBPalette
 * WHAT IT DOES: Script command: loads the second animation layer's palette.
 * HOW: The parameter is its number in the list at D2:6000; the loader writes $7E20 on
 * and the clean copy.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
 * it.
 */
u16 BattleGfxAnimLoadLayerBPalette(u16 acc, u16 arg)
{
    u16 left = BattleGfxLoadLayer3AnimationColours(W(HI(acc), rd8(rd24(anim_script_at) + arg)));

    BattleGfxAnimSkipOne();
    return left;
}

/*
 * @routine C1:D449 BattleGfxAnimLoadSpritePalette
 * WHAT IT DOES: Script command: loads the palette of the animation's sprites.
 * HOW: The parameter is its number in the list at D2:6000; the loader writes $7F60 on
 * and the clean copy.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: A as the loader leaves
 * it.
 */
u16 BattleGfxAnimLoadSpritePalette(u16 acc, u16 arg)
{
    u16 left = BattleGfxLoadSpriteAnimationColours(W(HI(acc), rd8(rd24(anim_script_at) + arg)));

    BattleGfxAnimSkipOne();
    return left;
}

/*
 * @routine C1:D674 BattleGfxAnimLoadPictureColours
 * WHAT IT DOES: Script command: loads the first palette of the picture chosen by $6169.
 * HOW: $6169 is an offset into the palettes at D2:7820; 32 bytes go to the colours on
 * show at $7E60 and their clean copy at $7C60.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxAnimLoadPictureColours(void)
{
    u16 from = rd16(picture_colours);
    u8 value = 0;

    for (u16 i = 0; i != 0x20; i++) {
        value = rd8(enemy_palette_colours + from);
        wr8(layer_palettes + i, value);
        wr8(layer_palettes_copy + i, value);
        from++;
    }
    return value;
}
