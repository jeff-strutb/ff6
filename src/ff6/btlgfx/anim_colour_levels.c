/* Battle animations: making groups of colours lighter or darker. */
#include "ff6.h"

/*
 * The colours stand twice in work RAM: clean at $7C00, and as shown at $7E00. Each group
 * of palettes has three bytes, how much is added to or taken from its red, green and
 * blue. A command changes these and works the shown colours out of the clean ones again.
 *
 * "Set" commands have a parameter with bits 7, 6 and 5 for red, green and blue and the
 * new amount, 0 to 31, below; parts not named go to 0. "Step" commands have the same three
 * bits, bit 4 for less instead of more, and a step of 0 to 15; parts not named stay.
 *
 * The slot at work is at $7AF6, the pointer into its script at $5B. The commands take
 * nothing and hand back A and, in X, the slot.
 */

/* The three bytes of each group. */
enum {
    LEVELS_LAYER_3 = VER(0x88BF, 0x888F),
    LEVELS_BACKGROUND = VER(0x88C2, 0x8892),
    LEVELS_LAYER_1 = VER(0x88C5, 0x8895),
    LEVELS_SPRITES = VER(0x88C8, 0x8898),
    LEVELS_ENEMIES = VER(0x88CB, 0x889B),
    LEVELS_PARTY = VER(0x88CE, 0x889E)
};

/* Where each group's colours begin, in bytes. */
enum {
    COLOURS_LAYER_3 = 0x0020,
    COLOURS_LAYER_1 = 0x0060,
    COLOURS_LAYER_1_MORE = 0x0080,
    COLOURS_BACKGROUND = 0x00A0,
    COLOURS_ENEMIES = 0x0100,
    COLOURS_SPRITES = 0x0160,
    COLOURS_PARTY = 0x0180,
    COLOURS_END = 0x0200,
    PALETTE_BYTES = 0x20
};

/* What a colour is made of: five bits each. */
enum {
    RED = 0x001F,
    GREEN = 0x03E0,
    BLUE = 0x7C00,
    COLOUR_BITS = 0x7FFF
};

static u8 script_byte(void)
{
    return rd8(rd24(anim_script_at));
}

/* Shows `count` colours from `first` on, lighter by the amounts at $14, $16 and $18. */
static u16 lighten(u16 first, u8 count)
{
    wr16(display_scratch_1, first);
    wr8(display_scratch_2, count);
    return BattleGfxAnimLightenColours();
}

/* The same, darker. */
static u16 darken(u16 first, u8 count)
{
    wr16(display_scratch_1, first);
    wr8(display_scratch_2, count);
    return BattleGfxAnimDarkenColours();
}

/* Names the colours for the two routines above, the count first: so it stands for the
   enemies and the party. */
static void choose_colours(u8 count, u16 first)
{
    wr8(display_scratch_2, count);
    wr16(display_scratch_1, first);
}

static struct r_a16_x16 with_slot(u16 acc)
{
    return (struct r_a16_x16){ acc, rd16(animation_slot) };
}

/* One byte of a group's three, through the pointer at $1A. */
static void set_level(u16 part, u8 level)
{
    wr8(AT(0x7E, rd16(display_scratch_6)) + part, level);
}

/*
 * @routine C1:EB84 BattleGfxAnimSetColourLevels
 * WHAT IT DOES: Sets how much is to be added to or taken from the red, green and blue of
 * a group of palettes.
 * HOW: The parameter's low five bits are the amount, bits 7, 6 and 5 say which parts get
 * it; the others go to 0. The amounts are left at $14, $16 and $18 for the routine that
 * works out the colours.
 * WAITS: no.
 * Entry: levels: address of the group's three bytes. Exit: nothing.
 */
void BattleGfxAnimSetColourLevels(u16 levels)
{
    enum { WITH_RED = 0x80, WITH_GREEN = 0x40, WITH_BLUE = 0x20 };

    wr16(display_scratch_6, levels);
    set_level(0, 0);
    set_level(1, 0);
    set_level(2, 0);
    wr8(display_scratch_3, 0);
    wr8(display_scratch_4, 0);
    wr8(display_scratch_5, 0);
    wr8(display_scratch_1, script_byte() & 0x1F);
    if ((script_byte() & WITH_RED) != 0) {
        u8 level = rd8(display_scratch_1);

        wr8(display_scratch_3, level);
        set_level(0, level);
    }
    if ((script_byte() & WITH_GREEN) != 0) {
        u8 level = rd8(display_scratch_1);

        wr8(display_scratch_4, level);
        set_level(1, level);
    }
    if ((script_byte() & WITH_BLUE) != 0) {
        u8 level = rd8(display_scratch_1);

        wr8(display_scratch_5, level);
        set_level(2, level);
    }
}

/*
 * @routine C1:EBC5 BattleGfxAnimStepBackgroundLighter
 * WHAT IT DOES: Script command: steps the background's colour levels and shows it lighter
 * by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepBackgroundLighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_BACKGROUND);
    return BattleGfxAnimLightenBackground();
}

/*
 * @routine C1:EBCE BattleGfxAnimStepBackgroundDarker
 * WHAT IT DOES: Script command: steps the background's colour levels and shows it darker
 * by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepBackgroundDarker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_BACKGROUND);
    return BattleGfxAnimDarkenBackground();
}

/*
 * @routine C1:EBD7 BattleGfxAnimSetBackgroundLighter
 * WHAT IT DOES: Script command: sets the background's colour levels and shows it lighter
 * by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetBackgroundLighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_BACKGROUND);
    return BattleGfxAnimLightenBackground();
}

/*
 * @routine C1:EBDD BattleGfxAnimLightenBackground
 * WHAT IT DOES: Shows the battle background lighter by the amounts at $14, $16 and $18.
 * HOW: 48 colours: background palettes 5, 6 and 7.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenBackground(void)
{
    return with_slot(lighten(COLOURS_BACKGROUND, 0x30));
}

/*
 * @routine C1:EBED BattleGfxAnimSetBackgroundDarker
 * WHAT IT DOES: Script command: sets the background's colour levels and shows it darker
 * by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetBackgroundDarker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_BACKGROUND);
    return BattleGfxAnimDarkenBackground();
}

/*
 * @routine C1:EBF3 BattleGfxAnimDarkenBackground
 * WHAT IT DOES: Shows the battle background darker by the amounts at $14, $16 and $18.
 * HOW: 48 colours: background palettes 5, 6 and 7.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenBackground(void)
{
    return with_slot(darken(COLOURS_BACKGROUND, 0x30));
}

/*
 * @routine C1:EC03 BattleGfxAnimStepLayer1Lighter
 * WHAT IT DOES: Script command: steps the colour levels of the animation on layer 1 and
 * shows it lighter by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepLayer1Lighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_LAYER_1);
    return BattleGfxAnimLightenLayer1();
}

/*
 * @routine C1:EC0C BattleGfxAnimStepLayer1Darker
 * WHAT IT DOES: Script command: steps the colour levels of the animation on layer 1 and
 * shows it darker by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepLayer1Darker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_LAYER_1);
    return BattleGfxAnimDarkenLayer1();
}

/*
 * @routine C1:EC15 BattleGfxAnimSetLayer1Lighter
 * WHAT IT DOES: Script command: sets the colour levels of the animation on layer 1 and
 * shows it lighter by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetLayer1Lighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_LAYER_1);
    return BattleGfxAnimLightenLayer1();
}

/*
 * @routine C1:EC1B BattleGfxAnimLightenLayer1
 * WHAT IT DOES: Shows the colours of the animation on layer 1 lighter by the amounts at
 * $14, $16 and $18.
 * HOW: The 16 colours of background palette 3 and the first 8 of palette 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenLayer1(void)
{
    (void)lighten(COLOURS_LAYER_1, 0x10);
    return with_slot(lighten(COLOURS_LAYER_1_MORE, 0x08));
}

/*
 * @routine C1:EC37 BattleGfxAnimSetLayer1Darker
 * WHAT IT DOES: Script command: sets the colour levels of the animation on layer 1 and
 * shows it darker by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetLayer1Darker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_LAYER_1);
    return BattleGfxAnimDarkenLayer1();
}

/*
 * @routine C1:EC3D BattleGfxAnimDarkenLayer1
 * WHAT IT DOES: Shows the colours of the animation on layer 1 darker by the amounts at
 * $14, $16 and $18.
 * HOW: The 16 colours of background palette 3 and the first 8 of palette 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenLayer1(void)
{
    (void)darken(COLOURS_LAYER_1, 0x10);
    return with_slot(darken(COLOURS_LAYER_1_MORE, 0x08));
}

/*
 * @routine C1:EC59 BattleGfxAnimStepLayer3Darker
 * WHAT IT DOES: Script command: steps the colour levels of the animation on layer 3 and
 * shows it darker by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepLayer3Darker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_LAYER_3);
    return BattleGfxAnimDarkenLayer3();
}

/*
 * @routine C1:EC62 BattleGfxAnimStepLayer3Lighter
 * WHAT IT DOES: Script command: steps the colour levels of the animation on layer 3 and
 * shows it lighter by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepLayer3Lighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_LAYER_3);
    return BattleGfxAnimLightenLayer3();
}

/*
 * @routine C1:EC6B BattleGfxAnimSetLayer3Lighter
 * WHAT IT DOES: Script command: sets the colour levels of the animation on layer 3 and
 * shows it lighter by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetLayer3Lighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_LAYER_3);
    return BattleGfxAnimLightenLayer3();
}

/*
 * @routine C1:EC71 BattleGfxAnimLightenLayer3
 * WHAT IT DOES: Shows the colours of the animation on layer 3 lighter by the amounts at
 * $14, $16 and $18.
 * HOW: The four colours of the layer's palette 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenLayer3(void)
{
    return with_slot(lighten(COLOURS_LAYER_3, 0x04));
}

/*
 * @routine C1:EC81 BattleGfxAnimSetLayer3Darker
 * WHAT IT DOES: Script command: sets the colour levels of the animation on layer 3 and
 * shows it darker by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetLayer3Darker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_LAYER_3);
    return BattleGfxAnimDarkenLayer3();
}

/*
 * @routine C1:EC87 BattleGfxAnimDarkenLayer3
 * WHAT IT DOES: Shows the colours of the animation on layer 3 darker by the amounts at
 * $14, $16 and $18.
 * HOW: The four colours of the layer's palette 4.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenLayer3(void)
{
    return with_slot(darken(COLOURS_LAYER_3, 0x04));
}

/*
 * @routine C1:EC97 BattleGfxAnimStepSpritesLighter
 * WHAT IT DOES: Script command: steps the colour levels of the animation's sprites and
 * shows them lighter by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepSpritesLighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_SPRITES);
    return BattleGfxAnimLightenSprites();
}

/*
 * @routine C1:ECA0 BattleGfxAnimStepSpritesDarker
 * WHAT IT DOES: Script command: steps the colour levels of the animation's sprites and
 * shows them darker by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepSpritesDarker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_SPRITES);
    return BattleGfxAnimDarkenSprites();
}

/*
 * @routine C1:ECA9 BattleGfxAnimSetSpritesLighter
 * WHAT IT DOES: Script command: sets the colour levels of the animation's sprites and
 * shows them lighter by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetSpritesLighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_SPRITES);
    return BattleGfxAnimLightenSprites();
}

/*
 * @routine C1:ECAF BattleGfxAnimLightenSprites
 * WHAT IT DOES: Shows the animation's sprites lighter by the amounts at $14, $16 and $18.
 * HOW: The 16 colours of sprite palette 3.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenSprites(void)
{
    return with_slot(lighten(COLOURS_SPRITES, 0x10));
}

/*
 * @routine C1:ECBF BattleGfxAnimSetSpritesDarker
 * WHAT IT DOES: Script command: sets the colour levels of the animation's sprites and
 * shows them darker by them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetSpritesDarker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_SPRITES);
    return BattleGfxAnimDarkenSprites();
}

/*
 * @routine C1:ECC5 BattleGfxAnimDarkenSprites
 * WHAT IT DOES: Shows the animation's sprites darker by the amounts at $14, $16 and $18.
 * HOW: The 16 colours of sprite palette 3.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenSprites(void)
{
    return with_slot(darken(COLOURS_SPRITES, 0x10));
}

/*
 * @routine C1:ECD5 BattleGfxAnimStepEnemiesDarker
 * WHAT IT DOES: Script command: steps the enemies' colour levels and shows them darker by
 * them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepEnemiesDarker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_ENEMIES);
    return BattleGfxAnimDarkenEnemies();
}

/*
 * @routine C1:ECDE BattleGfxAnimStepEnemiesLighter
 * WHAT IT DOES: Script command: steps the enemies' colour levels and shows them lighter
 * by them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepEnemiesLighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_ENEMIES);
    return BattleGfxAnimLightenEnemies();
}

/*
 * @routine C1:ECE7 BattleGfxAnimSetEnemiesLighter
 * WHAT IT DOES: Script command: sets the enemies' colour levels and shows them lighter by
 * them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetEnemiesLighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_ENEMIES);
    return BattleGfxAnimLightenEnemies();
}

/*
 * @routine C1:ECED BattleGfxAnimLightenEnemies
 * WHAT IT DOES: Shows the enemies lighter by the amounts at $14, $16 and $18.
 * HOW: 48 colours: sprite palettes 0, 1 and 2.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenEnemies(void)
{
    choose_colours(0x30, COLOURS_ENEMIES);
    return with_slot(BattleGfxAnimLightenColours());
}

/*
 * @routine C1:ECFD BattleGfxAnimSetEnemiesDarker
 * WHAT IT DOES: Script command: sets the enemies' colour levels and shows them darker by
 * them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetEnemiesDarker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_ENEMIES);
    return BattleGfxAnimDarkenEnemies();
}

/*
 * @routine C1:ED03 BattleGfxAnimDarkenEnemies
 * WHAT IT DOES: Shows the enemies darker by the amounts at $14, $16 and $18.
 * HOW: 48 colours: sprite palettes 0, 1 and 2.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenEnemies(void)
{
    choose_colours(0x30, COLOURS_ENEMIES);
    return with_slot(BattleGfxAnimDarkenColours());
}

/*
 * @routine C1:ED13 BattleGfxAnimStepPartyLighter
 * WHAT IT DOES: Script command: steps the party's colour levels and shows it lighter by
 * them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepPartyLighter(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_PARTY);
    return BattleGfxAnimLightenParty();
}

/*
 * @routine C1:ED1C BattleGfxAnimStepPartyDarker
 * WHAT IT DOES: Script command: steps the party's colour levels and shows it darker by
 * them.
 * HOW: Steps the three bytes, then goes on as the setting command does.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimStepPartyDarker(void)
{
    BattleGfxAnimStepColourAmounts(LEVELS_PARTY);
    return BattleGfxAnimDarkenParty();
}

/*
 * @routine C1:ED25 BattleGfxAnimSetPartyLighter
 * WHAT IT DOES: Script command: sets the party's colour levels and shows it lighter by
 * them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetPartyLighter(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_PARTY);
    return BattleGfxAnimLightenParty();
}

/*
 * @routine C1:ED2B BattleGfxAnimLightenParty
 * WHAT IT DOES: Shows the party lighter by the amounts at $14, $16 and $18.
 * HOW: All 16 colours of each of sprite palettes 4 to 7. The darkening routine leaves the
 * last four of each alone, this one does not.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimLightenParty(void)
{
    u16 acc = 0;

    for (u16 first = COLOURS_PARTY; first != COLOURS_END; first += PALETTE_BYTES) {
        choose_colours(0x10, first);
        acc = BattleGfxAnimLightenColours();
    }
    return with_slot(acc);
}

/*
 * @routine C1:ED5F BattleGfxAnimSetPartyDarker
 * WHAT IT DOES: Script command: sets the party's colour levels and shows it darker by
 * them.
 * HOW: Sets the three bytes and runs on.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimSetPartyDarker(void)
{
    BattleGfxAnimSetColourLevels(LEVELS_PARTY);
    return BattleGfxAnimDarkenParty();
}

/*
 * @routine C1:ED65 BattleGfxAnimDarkenParty
 * WHAT IT DOES: Shows the party darker by the amounts at $14, $16 and $18.
 * HOW: The first 12 colours of each of sprite palettes 4 to 7.
 * WAITS: no.
 * Entry: nothing. Exit: 0 and the slot.
 */
struct r_a16_x16 BattleGfxAnimDarkenParty(void)
{
    u16 acc = 0;

    for (u16 first = COLOURS_PARTY; first != COLOURS_END; first += PALETTE_BYTES) {
        choose_colours(0x0C, first);
        acc = BattleGfxAnimDarkenColours();
    }
    return with_slot(acc);
}

/*
 * @routine C1:FC81 BattleGfxSpreadColourLevels
 * WHAT IT DOES: Turns three amounts, for red, green and blue, into words that can be
 * added to a colour's parts.
 * HOW: Takes the low five bits of the words at $14, $16 and $18 and puts them where the
 * part stands in a colour, at $22, $24 and $26.
 * WAITS: no.
 * Entry: the amounts in work RAM. Exit: nothing.
 */
void BattleGfxSpreadColourLevels(void)
{
    wr16(display_scratch_10, 0);
    wr16(display_scratch_11, 0);
    wr16(display_scratch_12, 0);
    wr16(display_scratch_10, rd16(display_scratch_3) & 0x1F);
    wr16(display_scratch_11, (u16)((rd16(display_scratch_4) & 0x1F) << 5));
    wr16(display_scratch_12, (u16)((rd16(display_scratch_5) & 0x1F) << 10));
}

/* The bits by which a sum shows that a part has left its five. Bit 15 counts for blue alone. */
static u16 outside(u16 part)
{
    return part == BLUE ? 0x83FF : part ^ COLOUR_BITS;
}

/* Takes the word at `level` from one part of the colour at $2A, down to 0 at most. */
static void lower_part(u16 part, u32 level)
{
    u16 changed = rd16(display_scratch_14) & part;
    u16 others = part ^ COLOUR_BITS;

    changed -= rd16(level);
    wr16(display_scratch_13, changed);
    if ((changed & outside(part)) == 0) {
        others &= rd16(display_scratch_14);
        wr16(display_scratch_14, others | rd16(display_scratch_13));
    } else {
        wr16(display_scratch_14, rd16(display_scratch_14) & others);
    }
}

/* Adds the word at `level` to one part of the colour at $2A, up to its full value at most. */
static void raise_part(u16 part, u32 level)
{
    u16 changed = rd16(display_scratch_14) & part;
    u16 others = part ^ COLOUR_BITS;

    changed += rd16(level);
    wr16(display_scratch_13, changed);
    if ((changed & outside(part)) == 0) {
        others &= rd16(display_scratch_14);
        wr16(display_scratch_14, others | rd16(display_scratch_13));
    } else {
        wr16(display_scratch_14, rd16(display_scratch_14) | part);
    }
}

/*
 * @routine C1:FCAC BattleGfxSubtractColour
 * WHAT IT DOES: Takes amounts of red, green and blue from a colour.
 * HOW: Part by part; a part that would go below 0, seen by bits outside its own five,
 * becomes 0.
 * WAITS: no.
 * Entry: the colour; the amounts at $22, $24 and $26, each at its part's place. Exit: the
 * new colour.
 */
u16 BattleGfxSubtractColour(u16 colour)
{
    wr16(display_scratch_14, colour & COLOUR_BITS);
    lower_part(RED, display_scratch_10);
    lower_part(GREEN, display_scratch_11);
    lower_part(BLUE, display_scratch_12);
    return rd16(display_scratch_14);
}

/*
 * @routine C1:FD13 BattleGfxAddColour
 * WHAT IT DOES: Adds amounts of red, green and blue to a colour.
 * HOW: Part by part; a part that would go above 31, seen by bits outside its own five,
 * becomes 31.
 * WAITS: no.
 * Entry: the colour; the amounts at $22, $24 and $26, each at its part's place. Exit: the
 * new colour.
 */
u16 BattleGfxAddColour(u16 colour)
{
    wr16(display_scratch_14, colour & COLOUR_BITS);
    raise_part(RED, display_scratch_10);
    raise_part(GREEN, display_scratch_11);
    raise_part(BLUE, display_scratch_12);
    return rd16(display_scratch_14);
}
