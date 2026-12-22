/* Battle animations: palettes loaded, turned and picked at random for the script. */
#include "ff6.h"

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/*
 * @routine C2:BBB4 BattleGfxAnimationTakesLayerPalette
 * WHAT IT DOES: Gives the animation the 16 colours of what is drawn on a layer, and has
 * loose effects drawn behind everybody.
 * HOW: Has the picture prepared and sent again by C1:2468, then copies 32 bytes from
 * $7E60 to $7FC0 and adds one to $62B0.
 * WAITS: for the frame interrupt, while the picture is sent.
 * Entry: nothing. Exit: the last byte copied. The slot at $7AF6 is handed back in X, where
 * nobody looks for it.
 */
u16 BattleGfxAnimationTakesLayerPalette(void)
{
    enum { PALETTE_BYTES = 32 };
    u8 colour = 0;
    u16 i;

    (void)rd16(animation_slot);
    BattleGfxShowPicture18F();
    for (i = 0; i != PALETTE_BYTES; i++) {
        colour = rd8(layer_palettes + i);
        wr8(member_palettes + 64 + i, colour);
    }
    inc8(loose_effect_behind);
    return colour;
}

/*
 * @routine C2:BBCF BattleGfxLoadPictureSpriteColours
 * WHAT IT DOES: Loads the colours of the enemy picture drawn last into the last sprite
 * palette, and into its clean copy.
 * HOW: $6169 is their offset at D2:7840; 32 bytes go to $7FE0 and $7DE0.
 * WAITS: no.
 * Entry: nothing. Exit: the last byte copied.
 */
u16 BattleGfxLoadPictureSpriteColours(void)
{
    enum { PALETTE_BYTES = 32 };
    u16 from = rd16(picture_colours);
    u8 colour = 0;
    u16 i;

    for (i = 0; i != PALETTE_BYTES; i++) {
        colour = rd8(enemy_palette_colours + 32 + (u16)(from + i));
        wr8(member_palettes + 96 + i, colour);
        wr8(last_sprite_palette_clean + i, colour);
    }
    return colour;
}

/*
 * @routine C2:BBE6 BattleGfxLookRandom
 * WHAT IT DOES: The next random byte for the look of the battle, which has nothing to do
 * with the chance that decides the battle itself.
 * HOW: $72 counts through the table of 256 mixed bytes.
 * WAITS: no.
 * Entry: the high byte of A, always 0, goes into the index. Exit: the byte.
 */
u8 BattleGfxLookRandom(u16 a)
{
    u16 at = W(HI(a), rd8(battle_effect_random_index));

    inc8(battle_effect_random_index);
    return rd8(random_table + at);
}

/*
 * @routine C2:BC08 BattleGfxRandomAnimationColours
 * WHAT IT DOES: Once in eight frames gives the animation one of eight palettes at random.
 * HOW: Three bits of a random byte pick a palette number from C2:BBF2. Its eight colours
 * at D2:6000 go into both halves of the palette at $7F60. In the other frames nothing.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: 0, or the frame's place in the eight when
 * nothing was done.
 */
u16 BattleGfxRandomAnimationColours(u16 a)
{
    enum { HALF_PALETTE_BYTES = 16 };
    u8 frame = rd8(battle_clock) & 7;
    u8 pick;
    u16 from;
    u16 i;

    if (frame != 0) {
        return W(HI(a), frame);
    }
    pick = BattleGfxLookRandom(W(HI(a), 0)) & 7;
    from = (u16)(W(HI(a), rd8(random_palette_numbers + W(HI(a), pick))) << 4);
    for (i = 0; i != HALF_PALETTE_BYTES; i += 2) {
        u16 colour = rd16(animation_colours + (u16)(from + i));

        wr16(animation_palette_half_a + i, colour);
        wr16(animation_palette_half_b + i, colour);
    }
    return 0;
}

/*
 * @routine C2:C115 BattleGfxScriptTurnedEnemyColours
 * WHAT IT DOES: Script command: puts one of a row of palettes into the first enemy palette.
 * HOW: The parameter picks 32 bytes at C2:D499. The palettes there are one another's
 * colours moved on by a place, so that showing them in turn makes the colours run.
 * WAITS: no.
 * Entry: the high byte of A, always 0. Exit: the last byte copied.
 */
u16 BattleGfxScriptTurnedEnemyColours(u16 a)
{
    enum { PALETTE_BYTES = 32 };
    u16 from = W(HI(a), (u8)(script_byte(1) << 5));
    u8 colour = 0;
    u16 i;

    for (i = 0; i != PALETTE_BYTES; i++) {
        colour = rd8(running_enemy_palettes + (u16)(from + i));
        wr8(enemy_palettes + i, colour);
    }
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 1));
    return colour;
}
