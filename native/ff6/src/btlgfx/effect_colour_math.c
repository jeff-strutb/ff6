/* effect_colour_math.c: what the attacks' screen effects set for the whole screen: which layers are added to which, and
   the effect's window line by line. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"

/* What is done to all rows of the picture: the colours of the second screen's layers go to those of `changed`. */
static void blend(u8 changed, u8 added, bool half, bool subtract)
{
    LineBlend how = {
        .layers = changed, .subtract = subtract, .half = half, .with_sub = true, .black = REGION_NEVER,
        .off = REGION_NEVER
    };

    BattleGfxFillColourArithmetic(&how, added);
}

/*
 * @routine C2:F96E BattleGfxBlend3With1
 * @routine C2:F992 BattleGfxBlend1With2
 * @routine C2:F99E BattleGfxBlend1With3Sprites
 * @routine C2:F9AA BattleGfxBlend3With2Sprites
 * @routine C2:F9C2 BattleGfxBlend2With3
 * @routine C2:F9CE BattleGfxBlend13With2Sprites
 * @routine C2:F9E6 BattleGfxBlend3WithSprites
 * @routine C2:F9F2 BattleGfxBlend2WithSprites
 * @routine C2:FA0A BattleGfxBlend3With1Sprites
 * @routine C2:FA16 BattleGfxBlend1With3
 * @routine C2:FA22 BattleGfxBlend1With2Sprites
 * @routine C2:FA2E BattleGfxBlend1WithSprites
 * @routine C2:FA3A BattleGfxBlend3With12Sprites
 * @routine C2:FA46 BattleGfxBlend12WithSprites
 * WHAT IT DOES: Adds some layers to others in the battle's picture.
 */
void effect_blend(u8 changed, u8 added)
{
    blend(changed, added, false, false);
}

/*
 * @routine C2:F97A BattleGfxBlendHalf13With2Sprites
 * @routine C2:F9B6 BattleGfxBlendHalf1With3Sprites
 * @routine C2:F9DA BattleGfxBlendHalf1With2Sprites
 * @routine C2:F9FE BattleGfxBlendHalf1WithSprites
 * WHAT IT DOES: Mixes some layers half and half with others.
 */
void effect_blend_half(u8 changed, u8 added)
{
    blend(changed, added, true, false);
}

/* Takes some layers away from others: it gets darker where they are. */
void effect_darken(u8 changed, u8 by)
{
    blend(changed, by, false, true);
}

/*
 * @routine C2:F178 BattleGfxOpenWindowLines
 * WHAT IT DOES: Opens the effect's window over almost the whole width of the first lines.
 */
void BattleGfxOpenWindowLines(u8 lines)
{
    for (unsigned line = 0; line < lines; line++) {
        window_lines_clean[line].effect = EDGES_OPEN;
    }
    window_restore_asked = true;
}

/*
 * @routine C2:FA56 BattleGfxShutWindows
 * @routine C2:FA52 BattleGfxShutWindowsFar
 * WHAT IT DOES: Shuts the effect's window on every line of the battle's picture.
 */
void BattleGfxShutWindows(void)
{
    for (unsigned line = 0; line < BATTLE_PICTURE_LINES; line++) {
        window_lines_clean[line].effect = EDGES_SHUT;
    }
    window_restore_asked = true;
}

/* The window shut to begin with, the layers seen only through it, and the shape it will have. */
void layers_in_window(u8 layers, WindowShape shape)
{
    BattleGfxShutWindows();
    windowed_layers |= layers;
    effect_window_shape = shape;
}
