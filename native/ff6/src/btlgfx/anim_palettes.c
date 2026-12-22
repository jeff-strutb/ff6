/* Battle animations: palettes changed by the script. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"

enum { PALETTE_COLOURS = 16, THREE_PALETTES = 3 * PALETTE_COLOURS };
enum {
    SPRITE_PALETTE_5 = COLOURS_SPRITES + 5 * PALETTE_COLOURS,
    SPRITE_PALETTE_6 = COLOURS_SPRITES + 6 * PALETTE_COLOURS,
    SPRITE_PALETTE_7 = COLOURS_SPRITES + 7 * PALETTE_COLOURS
};

u16 picture_colours;

static void copy_colours(u16 *to, const u16 *from, unsigned count)
{
    for (unsigned i = 0; i < count; i++) {
        to[i] = from[i];
    }
}

/*
 * @routine C1:CB31 BattleGfxAnimRestoreThreePalettes
 * WHAT IT DOES: Script command: puts the sprite palettes 5 to 7 back as they should be.
 */
void BattleGfxAnimRestoreThreePalettes(void)
{
    copy_colours(&battle_colours[SPRITE_PALETTE_5], &battle_colours_kept[SPRITE_PALETTE_5], THREE_PALETTES);
}

/*
 * @routine C1:CBCE BattleGfxAnimTakeLayerAPalette
 * @routine C2:BBB4 BattleGfxAnimationTakesLayerPalette
 * WHAT IT DOES: Script command: gives sprite palette 6 the 16 colours of what is drawn on layer 1, and has loose
 * effects drawn behind everybody.
 */
Flow BattleGfxAnimTakeLayerAPalette(void)
{
    enum { SENDING };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case SENDING:
        if (BattleGfxShowPicture18F() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        copy_colours(&battle_colours[SPRITE_PALETTE_6], &battle_colours[COLOURS_LAYER], PALETTE_COLOURS);
        loose_effect_behind = true;
    }
    return flow_done();
}

/* The colours of an enemy's picture, two sets of eight, into a palette and its kept copy. */
static void load_picture_colours(u16 palette, u16 set)
{
    copy_colours(&battle_colours[palette], enemy_palette_colours[set], COLOURS_A_SET);
    copy_colours(&battle_colours[palette + COLOURS_A_SET], enemy_palette_colours[set + 1], COLOURS_A_SET);
    copy_colours(&battle_colours_kept[palette], &battle_colours[palette], PALETTE_COLOURS);
}

/*
 * @routine C1:D674 BattleGfxAnimLoadPictureColours
 * WHAT IT DOES: Script command: loads the first palette of the enemy's picture drawn last for layer 1.
 */
void BattleGfxAnimLoadPictureColours(void)
{
    load_picture_colours(COLOURS_LAYER, picture_colours);
}

/*
 * @routine C1:CBD3 BattleGfxAnimLoadPictureColoursB
 * @routine C2:BBCF BattleGfxLoadPictureSpriteColours
 * WHAT IT DOES: Script command: loads the second palette of the enemy's picture drawn last into the last sprite
 * palette.
 */
void BattleGfxAnimLoadPictureColoursB(void)
{
    enum { FIRST_PALETTE_SETS = 2 };

    load_picture_colours(SPRITE_PALETTE_7, (u16)(picture_colours + FIRST_PALETTE_SETS));
}

/*
 * @routine C1:CF7C BattleGfxAnimRandomPalette
 * WHAT IT DOES: Script command: gives the animation's sprites one of eight palettes at random.
 */
void BattleGfxAnimRandomPalette(void)
{
    BattleGfxLoadSpriteAnimationColours(random_anim_palettes[BattleGfxRandom() % RANDOM_PALETTES]);
}

/*
 * @routine C1:CBDD BattleGfxAnimRandomPaletteOften
 * @routine C2:BC08 BattleGfxRandomAnimationColours
 * WHAT IT DOES: Script command: once in eight frames gives the animation's sprites one of eight palettes at random,
 * the same colours in both halves.
 */
void BattleGfxAnimRandomPaletteOften(void)
{
    enum { FRAMES_EACH = 8 };
    const u16 *colours;

    if (battle_frames % FRAMES_EACH != 0) {
        return;
    }
    colours = animation_colours[random_palette_numbers[BattleGfxRandom() % RANDOM_PALETTES]];
    copy_colours(&battle_colours[COLOURS_ANIMATION], colours, COLOURS_A_SET);
    copy_colours(&battle_colours[COLOURS_ANIMATION + COLOURS_A_SET], colours, COLOURS_A_SET);
}

/*
 * @routine C1:D28A BattleGfxAnimCopyThreePalettes
 * WHAT IT DOES: Script command: shows the enemies' three palettes in the place of sprite palettes 5 to 7.
 */
void BattleGfxAnimCopyThreePalettes(void)
{
    copy_colours(&battle_colours[SPRITE_PALETTE_5], &battle_colours[COLOURS_ENEMIES], THREE_PALETTES);
}

/*
 * @routine C1:D38B BattleGfxAnimLoadHalfPalette
 * WHAT IT DOES: Script command: shows eight colours in the first half of the first member's palette. What is kept of it
 * stays.
 */
void BattleGfxAnimLoadHalfPalette(void)
{
    copy_colours(&battle_colours[COLOURS_MEMBERS], animation_colours[anim_script[1]], COLOURS_A_SET);
    anim_script++;
}

/*
 * @routine C1:D439 BattleGfxAnimLoadLayerAPalette
 * WHAT IT DOES: Script command: loads the colours of the animation on layer 1.
 */
void BattleGfxAnimLoadLayerAPalette(void)
{
    BattleGfxLoadLayer1AnimationColours(anim_script[1]);
    anim_script++;
}

/*
 * @routine C1:D441 BattleGfxAnimLoadLayerBPalette
 * WHAT IT DOES: Script command: loads the colours of the animation on layer 3.
 */
void BattleGfxAnimLoadLayerBPalette(void)
{
    BattleGfxLoadLayer3AnimationColours(anim_script[1]);
    anim_script++;
}

/*
 * @routine C1:D449 BattleGfxAnimLoadSpritePalette
 * WHAT IT DOES: Script command: loads the colours of the animation's sprites.
 */
void BattleGfxAnimLoadSpritePalette(void)
{
    BattleGfxLoadSpriteAnimationColours(anim_script[1]);
    anim_script++;
}
