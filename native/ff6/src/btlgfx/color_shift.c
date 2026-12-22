/* color_shift.c: making colours lighter or darker by a number of steps, and the fade made with it. */
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_menus.h"
#include "data/btlgfx_effects_tables.h"

/* Red, green and blue are five bits each, red lowest. */
enum { PARTS = 3, PART_BITS = 5, PART_MOST = 31 };

s8 colour_fade_taken;

/*
 * @routine C1:417B BattleGfxLightenColour
 * @routine C1:41E1 BattleGfxSpreadAmount
 * WHAT IT DOES: Makes a colour lighter: each part by the amount, at most to the full 31.
 */
u16 BattleGfxLightenColour(u16 colour, u8 amount)
{
    u16 lighter = 0;

    for (unsigned shift = 0; shift < PARTS * PART_BITS; shift += PART_BITS) {
        unsigned part = (colour >> shift & PART_MOST) + amount;

        lighter |= (u16)((part > PART_MOST ? PART_MOST : part) << shift);
    }
    return lighter;
}

/*
 * @routine C1:41FF BattleGfxDarkenColour
 * WHAT IT DOES: Makes a colour darker: each part by the amount, at least to 0.
 */
u16 BattleGfxDarkenColour(u16 colour, u8 amount)
{
    u16 darker = 0;

    for (unsigned shift = 0; shift < PARTS * PART_BITS; shift += PART_BITS) {
        unsigned part = colour >> shift & PART_MOST;

        darker |= (u16)((part > amount ? part - amount : 0) << shift);
    }
    return darker;
}

enum { FADE_STEP = 4, FADE_DARKEST = 0x1C };

/*
 * @routine C1:4283 BattleGfxShowFadedColours
 * WHAT IT DOES: Works out the twelve text colours and the eight greys for one step of the fade.
 */
static void show_faded_colours(void)
{
    u8 taken = (u8)colour_fade_taken;

    for (unsigned i = 0; i < FADE_TEXT_COLOURS; i++) {
        battle_colours[COLOURS_TEXT_BLOCK + i] =
            BattleGfxDarkenColour(fade_text_colours[i] ^ COLOUR_TURNED_OVER, taken);
    }
    for (unsigned i = 0; i < FADE_GREYS; i++) {
        battle_colours[COLOURS_GREY_BLOCK + i] = BattleGfxDarkenColour(fade_greys[i] ^ COLOUR_TURNED_OVER, taken);
    }
}

/*
 * @routine C1:4265 BattleGfxFadeInColours
 * WHAT IT DOES: One frame of bringing those colours up from black. When they are all there the menu's next step gets
 * its turn, and another fade begins anew.
 */
void BattleGfxFadeInColours(void)
{
    if (colour_fade_taken < 0) {
        colour_fade_taken = FADE_DARKEST;
    }
    show_faded_colours();
    if (colour_fade_taken == 0) {
        colour_fade_taken = FADE_NOT_BEGUN;
        BattleGfxStepNext();
    } else {
        colour_fade_taken -= FADE_STEP;
    }
}

/*
 * @routine C1:42C5 BattleGfxFadeOutColours
 * WHAT IT DOES: One frame of taking those colours down to black. When that is done the menu's next step gets its
 * turn, and another fade begins anew.
 */
void BattleGfxFadeOutColours(void)
{
    if (colour_fade_taken < 0) {
        colour_fade_taken = 0;
    }
    show_faded_colours();
    colour_fade_taken += FADE_STEP;
    if (colour_fade_taken == FADE_DARKEST + FADE_STEP) {
        colour_fade_taken = FADE_NOT_BEGUN;
        BattleGfxStepNext();
    }
}
