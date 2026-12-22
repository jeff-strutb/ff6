/* background_colours.c: the background's three palettes, and what some backgrounds do by themselves in every frame: a
   few colours go round, or the picture moves. */
#include <string.h>
#include "btlgfx/btlgfx_enemies.h"

u16 background_colours_now[BACKGROUND_COLOURS];

/*
 * @routine C2:AF21 BattleGfxLoadBackgroundColours
 * WHAT IT DOES: Script command: gives the background one of two sets of three palettes.
 */
void BattleGfxLoadBackgroundColours(u8 which)
{
    enum { ONE_IN = 8 };

    if (which > 1 && BattleGfxRandom() % ONE_IN != 0) {
        return;
    }
    memcpy(&battle_colours[COLOURS_GROUND], animation_background_colours[which == 0 ? 0 : 1],
           BACKGROUND_COLOURS * sizeof(u16));
}

/* Lets `count` colours go round by `steps`. */
static void turn_colours(u8 first, u8 count, u8 steps)
{
    u16 before[8];

    memcpy(before, &background_colours_now[first], count * sizeof(u16));
    for (u8 n = 0; n < count; n++) {
        background_colours_now[first + n] = before[(n + steps) % count];
    }
}

/*
 * @routine C2:B14E BattleGfxBackground54Sways
 * WHAT IT DOES: Background 54: while an enemy crumbles, he and the dust on layer 1 tremble sideways.
 */
static void sway_crumbling(void)
{
    enum { PICTURE_LEFT = 16 };
    u8 aside = crumble_tremble[battle_frames % 8];

    if (enemy_crumbling) {
        animation_scroll_x = (s16)(aside - PICTURE_LEFT);
        enemy_figures[0].left_x = (s16)(aside + PICTURE_LEFT);
    }
}

/*
 * @routine C2:B258 BattleGfxBackgroundFrame
 * @routine C2:B170 BattleGfxBackground46Colours
 * @routine C2:B1AD BattleGfxBackground7Scrolls
 * @routine C2:B1B8 BattleGfxBackgroundRunsPast
 * @routine C2:B1C3 BattleGfxBackground44Rattles
 * @routine C2:B1E1 BattleGfxBackground31Scrolls
 * @routine C2:B218 BattleGfxBackground13Colours
 * WHAT IT DOES: Puts out the background's colours for the frame, and does what the background has of its own.
 */
void BattleGfxBackgroundFrame(void)
{
    enum { UPWARD = 6, PAST = 4, PAST_FAST = 8, RATTLE = 4 };

    memcpy(background_colours_now, &battle_colours[COLOURS_GROUND], sizeof background_colours_now);
    switch (battle_background_shown) {
    case 7:
        shake_down += UPWARD;
        break;
    case 13:                            /* four and four, the other way round */
        turn_colours(1, 4, (u8)(3 - battle_frames / 8 % 4));
        turn_colours(5, 4, (u8)(3 - battle_frames / 8 % 4));
        break;
    case 15:
    case 33:
        shake_across -= PAST;
        break;
    case 31:
        shake_down += UPWARD;
        turn_colours(1, 8, battle_frames / 4 % 8);
        break;
    case 44:
        shake_across -= PAST_FAST;
        shake_down = (s16)-(BattleGfxRandom() % RATTLE);
        break;
    case 46:
        turn_colours(1, 8, battle_frames / 8 % 8);
        turn_colours(33, 8, battle_frames / 8 % 8);
        break;
    case 54:
        sway_crumbling();
        break;
    default:
        break;
    }
}

/*
 * @routine C2:B442 BattleGfxColoursToOneTint
 * WHAT IT DOES: Takes the colour out of a stretch of the battle's palettes and leaves shades of yellow, as bright as
 * the colours were.
 */
void BattleGfxColoursToOneTint(u16 first, u16 count)
{
    for (u16 n = first; n < first + count; n++) {
        u16 colour = battle_colours[n];
        u16 shade = (u16)(((colour & 0x1F) + (colour >> 5 & 0x1F) + (colour >> 10 & 0x1F)) / 3);

        battle_colours[n] = (u16)(shade << 5 | shade);
    }
}
