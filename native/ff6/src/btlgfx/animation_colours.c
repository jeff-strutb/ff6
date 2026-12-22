/* animation_colours.c: the colours of the battle's animations. */
#include <string.h>

#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_enemies.h"
#include "data/btlgfx_anim_screen_tables.h"

enum { SET = 8 };

/* While the battle is shown in one tint, colours that are loaded get it too, and so does the copy they are brought back
   from. */
static void grey_if_asked(u16 first, u16 count)
{
    if (battle_one_tint) {
        BattleGfxColoursToOneTint(first, count);
        memcpy(&battle_colours_kept[first], &battle_colours[first], count * sizeof *battle_colours);
    }
}

/* The first colours of a set of animation_colours, into a palette or half of one. */
static void load(u16 *colours, u16 first, u8 number, u8 count)
{
    for (u8 n = 0; n < count; n++) {
        colours[first + n] = animation_colours[number][n];
    }
}

/*
 * @routine C1:9BD4 BattleGfxLoadSpriteAnimationColours
 * WHAT IT DOES: Loads the 8 colours of an animation's sprites into both halves of their palette, and into the copy.
 */
void BattleGfxLoadSpriteAnimationColours(u8 number)
{
    for (u8 half = 0; half < 2; half++) {
        load(battle_colours, (u16)(COLOURS_ANIMATION + half * SET), number, SET);
        load(battle_colours_kept, (u16)(COLOURS_ANIMATION + half * SET), number, SET);
    }
    grey_if_asked(COLOURS_ANIMATION, 2 * SET);
}

/*
 * @routine C1:9C0D BattleGfxLoadUpperSpriteColours
 * WHAT IT DOES: Loads the upper 8 colours of the sprites' palette from the short list, and into the copy.
 */
void BattleGfxLoadUpperSpriteColours(u8 number)
{
    for (u8 n = 0; n < SET; n++) {
        battle_colours[COLOURS_ANIMATION + SET + n] = short_colours[number][n];
        battle_colours_kept[COLOURS_ANIMATION + SET + n] = short_colours[number][n];
    }
    grey_if_asked(COLOURS_ANIMATION + SET, SET);
}

/*
 * @routine C1:9C23 BattleGfxLoadLayer1AnimationColours
 * WHAT IT DOES: Loads the 8 colours of an animation on layer 1 into all four halves of palettes 3 and 4, and into the
 * copy.
 */
void BattleGfxLoadLayer1AnimationColours(u8 number)
{
    enum { HALVES = 4 };

    for (u8 half = 0; half < HALVES; half++) {
        u16 first = (u16)(COLOURS_LAYER + half * SET);

        load(battle_colours, first, number, SET);
        load(battle_colours_kept, first, number, SET);
    }
    grey_if_asked(COLOURS_LAYER, HALVES * SET);
}

enum { LAYER_3_COLOURS = 16, LAYER_3_COUNT = 4 };       /* of 4 colours, the fifth palette */

/*
 * @routine C1:9C68 BattleGfxLoadLayer3AnimationColours
 * WHAT IT DOES: Loads the 4 colours of an animation on layer 3, and into the copy. The message line has the same
 * palette.
 */
void BattleGfxLoadLayer3AnimationColours(u8 number)
{
    load(battle_colours, LAYER_3_COLOURS, number, LAYER_3_COUNT);
    load(battle_colours_kept, LAYER_3_COLOURS, number, LAYER_3_COUNT);
    BattleGfxGreyLayer3Colours();
}

/*
 * @routine C1:9C87 BattleGfxGreyLayer3Colours
 * WHAT IT DOES: Greys those four colours while the battle is shown in one tint.
 */
void BattleGfxGreyLayer3Colours(void)
{
    grey_if_asked(LAYER_3_COLOURS, LAYER_3_COUNT);
}
