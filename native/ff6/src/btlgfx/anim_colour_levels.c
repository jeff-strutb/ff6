/* Battle animations: making groups of colours lighter or darker. */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"

/*
 * Each group of palettes has three amounts: how much is added to or taken from
 * its red, green and blue. A command changes these and works the shown colours
 * out of the kept ones again.
 *
 * "Set" commands have a parameter with bits 7, 6 and 5 for red, green and blue
 * and the new amount, 0 to 31, below; parts not named go to 0. "Step" commands
 * have the same three bits, bit 4 for less instead of more, and a step of 0 to
 * 15; parts not named stay.
 */
ColourAmounts colour_amounts[AMOUNT_GROUPS];

/* Where each group's colours are among the 256. */
typedef struct ColourRange { u8 first, count; } ColourRange;
static const ColourRange group_colours[AMOUNT_GROUPS] = {
    [AMOUNTS_LAYER_3] = { 16, 4 },
    [AMOUNTS_BACKGROUND] = { 80, 48 },
    [AMOUNTS_LAYER_1] = { 48, 24 },
    [AMOUNTS_SPRITES] = { 176, 16 },
    [AMOUNTS_ENEMIES] = { 128, 48 },
    [AMOUNTS_PARTY] = { 192, 64 }
};

/* Diabolos's ball of darkness goes with layer 3, in 16 colours that layer 1 leaves alone then. */
enum { BALL_COLOURS = 16 };

static u8 colours_in(AmountGroup group)
{
    return group == AMOUNTS_LAYER_1 && diabolos_plays() ? BALL_COLOURS : group_colours[group].count;
}

/* A colour's parts, 0 to 31. Amounts count within the same bounds. */
enum { COLOUR_MOST = 31 };
static int colour_red(u16 colour) { return colour & COLOUR_MOST; }
static int colour_green(u16 colour) { return colour >> 5 & COLOUR_MOST; }
static int colour_blue(u16 colour) { return colour >> 10 & COLOUR_MOST; }
static u16 colour_of(int red, int green, int blue) { return (u16)(red | green << 5 | blue << 10); }

/*
 * @routine C1:EB84 BattleGfxAnimSetColourLevels
 * WHAT IT DOES: Sets how much is to be added to or taken from the red, green and blue of a group of palettes.
 */
static void BattleGfxAnimSetColourLevels(ColourAmounts *amounts)
{
    enum { WITH_RED = 0x80, WITH_GREEN = 0x40, WITH_BLUE = 0x20 };
    u8 parts = anim_script[0];
    u8 amount = parts & 0x1F;

    amounts->red = (parts & WITH_RED) != 0 ? amount : 0;
    amounts->green = (parts & WITH_GREEN) != 0 ? amount : 0;
    amounts->blue = (parts & WITH_BLUE) != 0 ? amount : 0;
}

/*
 * @routine C1:EBDD BattleGfxAnimLightenBackground
 * @routine C1:EC1B BattleGfxAnimLightenLayer1
 * @routine C1:EC71 BattleGfxAnimLightenLayer3
 * @routine C1:ECAF BattleGfxAnimLightenSprites
 * @routine C1:ECED BattleGfxAnimLightenEnemies
 * @routine C1:ED2B BattleGfxAnimLightenParty
 * WHAT IT DOES: Shows a group's colours lighter by its amounts.
 */
static void show_lighter(AmountGroup group)
{
    BattleGfxAnimLightenColours(group_colours[group].first, colours_in(group), colour_amounts[group]);
    if (group == AMOUNTS_LAYER_3 && diabolos_plays()) {
        BattleGfxAnimLightenColours(COLOURS_BALL, BALL_COLOURS, colour_amounts[group]);
    }
}

/*
 * @routine C1:EBF3 BattleGfxAnimDarkenBackground
 * WHAT IT DOES: Shows the battle background darker by the amounts given.
 */
void BattleGfxAnimDarkenBackground(ColourAmounts less)
{
    BattleGfxAnimDarkenColours(group_colours[AMOUNTS_BACKGROUND].first, group_colours[AMOUNTS_BACKGROUND].count, less);
}

/*
 * @routine C1:ED65 BattleGfxAnimDarkenParty
 * WHAT IT DOES: Shows the party darker by its amounts.
 * HOW: Only the first 12 colours of each of its four palettes; making it lighter changes all 16.
 */
static void BattleGfxAnimDarkenParty(void)
{
    enum { PARTY_PALETTES = 4, PALETTE_COLOURS = 16, DARKENED = 12 };

    for (int palette = 0; palette < PARTY_PALETTES; palette++) {
        BattleGfxAnimDarkenColours((u16)(group_colours[AMOUNTS_PARTY].first + palette * PALETTE_COLOURS), DARKENED,
                                   colour_amounts[AMOUNTS_PARTY]);
    }
}

/*
 * @routine C1:EC3D BattleGfxAnimDarkenLayer1
 * @routine C1:EC87 BattleGfxAnimDarkenLayer3
 * @routine C1:ECC5 BattleGfxAnimDarkenSprites
 * @routine C1:ED03 BattleGfxAnimDarkenEnemies
 * WHAT IT DOES: Shows a group's colours darker by its amounts.
 */
static void show_darker(AmountGroup group)
{
    if (group == AMOUNTS_PARTY) {
        BattleGfxAnimDarkenParty();
    } else {
        BattleGfxAnimDarkenColours(group_colours[group].first, colours_in(group), colour_amounts[group]);
    }
    if (group == AMOUNTS_LAYER_3 && diabolos_plays()) {
        BattleGfxAnimDarkenColours(COLOURS_BALL, BALL_COLOURS, colour_amounts[group]);
    }
}

/*
 * @routine C1:EBC5 BattleGfxAnimStepBackgroundLighter
 * WHAT IT DOES: Script command: steps the amounts of the battle background and shows it lighter by them.
 */
void BattleGfxAnimStepBackgroundLighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_BACKGROUND]);
    show_lighter(AMOUNTS_BACKGROUND);
}

/*
 * @routine C1:EBCE BattleGfxAnimStepBackgroundDarker
 * WHAT IT DOES: Script command: steps the amounts of the battle background and shows it darker by them.
 */
void BattleGfxAnimStepBackgroundDarker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_BACKGROUND]);
    show_darker(AMOUNTS_BACKGROUND);
}

/*
 * @routine C1:EBD7 BattleGfxAnimSetBackgroundLighter
 * WHAT IT DOES: Script command: sets the amounts of the battle background and shows it lighter by them.
 */
void BattleGfxAnimSetBackgroundLighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_BACKGROUND]);
    show_lighter(AMOUNTS_BACKGROUND);
}

/*
 * @routine C1:EBED BattleGfxAnimSetBackgroundDarker
 * WHAT IT DOES: Script command: sets the amounts of the battle background and shows it darker by them.
 */
void BattleGfxAnimSetBackgroundDarker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_BACKGROUND]);
    show_darker(AMOUNTS_BACKGROUND);
}

/*
 * @routine C1:EC03 BattleGfxAnimStepLayer1Lighter
 * WHAT IT DOES: Script command: steps the amounts of the animation on layer 1 and shows it lighter by them.
 */
void BattleGfxAnimStepLayer1Lighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_LAYER_1]);
    show_lighter(AMOUNTS_LAYER_1);
}

/*
 * @routine C1:EC0C BattleGfxAnimStepLayer1Darker
 * WHAT IT DOES: Script command: steps the amounts of the animation on layer 1 and shows it darker by them.
 */
void BattleGfxAnimStepLayer1Darker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_LAYER_1]);
    show_darker(AMOUNTS_LAYER_1);
}

/*
 * @routine C1:EC15 BattleGfxAnimSetLayer1Lighter
 * WHAT IT DOES: Script command: sets the amounts of the animation on layer 1 and shows it lighter by them.
 */
void BattleGfxAnimSetLayer1Lighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_LAYER_1]);
    show_lighter(AMOUNTS_LAYER_1);
}

/*
 * @routine C1:EC37 BattleGfxAnimSetLayer1Darker
 * WHAT IT DOES: Script command: sets the amounts of the animation on layer 1 and shows it darker by them.
 */
void BattleGfxAnimSetLayer1Darker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_LAYER_1]);
    show_darker(AMOUNTS_LAYER_1);
}

/*
 * @routine C1:EC62 BattleGfxAnimStepLayer3Lighter
 * WHAT IT DOES: Script command: steps the amounts of the animation on layer 3 and shows it lighter by them.
 */
void BattleGfxAnimStepLayer3Lighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_LAYER_3]);
    show_lighter(AMOUNTS_LAYER_3);
}

/*
 * @routine C1:EC59 BattleGfxAnimStepLayer3Darker
 * WHAT IT DOES: Script command: steps the amounts of the animation on layer 3 and shows it darker by them.
 */
void BattleGfxAnimStepLayer3Darker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_LAYER_3]);
    show_darker(AMOUNTS_LAYER_3);
}

/*
 * @routine C1:EC6B BattleGfxAnimSetLayer3Lighter
 * WHAT IT DOES: Script command: sets the amounts of the animation on layer 3 and shows it lighter by them.
 */
void BattleGfxAnimSetLayer3Lighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_LAYER_3]);
    show_lighter(AMOUNTS_LAYER_3);
}

/*
 * @routine C1:EC81 BattleGfxAnimSetLayer3Darker
 * WHAT IT DOES: Script command: sets the amounts of the animation on layer 3 and shows it darker by them.
 */
void BattleGfxAnimSetLayer3Darker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_LAYER_3]);
    show_darker(AMOUNTS_LAYER_3);
}

/*
 * @routine C1:EC97 BattleGfxAnimStepSpritesLighter
 * WHAT IT DOES: Script command: steps the amounts of the animation's sprites and shows them lighter by them.
 */
void BattleGfxAnimStepSpritesLighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_SPRITES]);
    show_lighter(AMOUNTS_SPRITES);
}

/*
 * @routine C1:ECA0 BattleGfxAnimStepSpritesDarker
 * WHAT IT DOES: Script command: steps the amounts of the animation's sprites and shows them darker by them.
 */
void BattleGfxAnimStepSpritesDarker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_SPRITES]);
    show_darker(AMOUNTS_SPRITES);
}

/*
 * @routine C1:ECA9 BattleGfxAnimSetSpritesLighter
 * WHAT IT DOES: Script command: sets the amounts of the animation's sprites and shows them lighter by them.
 */
void BattleGfxAnimSetSpritesLighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_SPRITES]);
    show_lighter(AMOUNTS_SPRITES);
}

/*
 * @routine C1:ECBF BattleGfxAnimSetSpritesDarker
 * WHAT IT DOES: Script command: sets the amounts of the animation's sprites and shows them darker by them.
 */
void BattleGfxAnimSetSpritesDarker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_SPRITES]);
    show_darker(AMOUNTS_SPRITES);
}

/*
 * @routine C1:ECDE BattleGfxAnimStepEnemiesLighter
 * WHAT IT DOES: Script command: steps the amounts of the enemies and shows them lighter by them.
 */
void BattleGfxAnimStepEnemiesLighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_ENEMIES]);
    show_lighter(AMOUNTS_ENEMIES);
}

/*
 * @routine C1:ECD5 BattleGfxAnimStepEnemiesDarker
 * WHAT IT DOES: Script command: steps the amounts of the enemies and shows them darker by them.
 */
void BattleGfxAnimStepEnemiesDarker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_ENEMIES]);
    show_darker(AMOUNTS_ENEMIES);
}

/*
 * @routine C1:ECE7 BattleGfxAnimSetEnemiesLighter
 * WHAT IT DOES: Script command: sets the amounts of the enemies and shows them lighter by them.
 */
void BattleGfxAnimSetEnemiesLighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_ENEMIES]);
    show_lighter(AMOUNTS_ENEMIES);
}

/*
 * @routine C1:ECFD BattleGfxAnimSetEnemiesDarker
 * WHAT IT DOES: Script command: sets the amounts of the enemies and shows them darker by them.
 */
void BattleGfxAnimSetEnemiesDarker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_ENEMIES]);
    show_darker(AMOUNTS_ENEMIES);
}

/*
 * @routine C1:ED13 BattleGfxAnimStepPartyLighter
 * WHAT IT DOES: Script command: steps the amounts of the party and shows it lighter by them.
 */
void BattleGfxAnimStepPartyLighter(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_PARTY]);
    show_lighter(AMOUNTS_PARTY);
}

/*
 * @routine C1:ED1C BattleGfxAnimStepPartyDarker
 * WHAT IT DOES: Script command: steps the amounts of the party and shows it darker by them.
 */
void BattleGfxAnimStepPartyDarker(void)
{
    BattleGfxAnimStepColourAmounts(&colour_amounts[AMOUNTS_PARTY]);
    show_darker(AMOUNTS_PARTY);
}

/*
 * @routine C1:ED25 BattleGfxAnimSetPartyLighter
 * WHAT IT DOES: Script command: sets the amounts of the party and shows it lighter by them.
 */
void BattleGfxAnimSetPartyLighter(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_PARTY]);
    show_lighter(AMOUNTS_PARTY);
}

/*
 * @routine C1:ED5F BattleGfxAnimSetPartyDarker
 * WHAT IT DOES: Script command: sets the amounts of the party and shows it darker by them.
 */
void BattleGfxAnimSetPartyDarker(void)
{
    BattleGfxAnimSetColourLevels(&colour_amounts[AMOUNTS_PARTY]);
    show_darker(AMOUNTS_PARTY);
}

/*
 * @routine C1:FCAC BattleGfxSubtractColour
 * @routine C1:FC81 BattleGfxSpreadColourLevels
 * WHAT IT DOES: Takes amounts of red, green and blue from a colour; no part goes below 0.
 */
u16 BattleGfxSubtractColour(u16 colour, ColourAmounts less)
{
    int red = colour_red(colour) - (less.red & COLOUR_MOST);
    int green = colour_green(colour) - (less.green & COLOUR_MOST);
    int blue = colour_blue(colour) - (less.blue & COLOUR_MOST);

    return colour_of(red < 0 ? 0 : red, green < 0 ? 0 : green, blue < 0 ? 0 : blue);
}

/*
 * @routine C1:FD13 BattleGfxAddColour
 * WHAT IT DOES: Adds amounts of red, green and blue to a colour; no part goes above 31.
 */
u16 BattleGfxAddColour(u16 colour, ColourAmounts more)
{
    int red = colour_red(colour) + (more.red & COLOUR_MOST);
    int green = colour_green(colour) + (more.green & COLOUR_MOST);
    int blue = colour_blue(colour) + (more.blue & COLOUR_MOST);

    return colour_of(red > COLOUR_MOST ? COLOUR_MOST : red, green > COLOUR_MOST ? COLOUR_MOST : green,
                     blue > COLOUR_MOST ? COLOUR_MOST : blue);
}
