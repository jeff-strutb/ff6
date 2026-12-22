/* Making colours lighter or darker by a number of steps, and the fade made with it. */
#include "ff6.h"

enum {
    RED = 0x001F,
    GREEN = 0x03E0,
    BLUE = 0x7C00
};

/*
 * Adds an amount to one part of the colour at $32, at most to the full 31. `colour` is the
 * colour as it stands; `over` the bits that show the sum has left the part, `rest` the
 * bits that stay.
 */
static void raise_part(u16 colour, u16 part, u32 amount, u16 over, u16 rest)
{
    u16 sum = (u16)((colour & part) + rd16(amount));

    wr16(battle_nmi_scratch_5, sum);
    if ((sum & over) == 0) {
        colour = rd16(battle_nmi_scratch_4) & rest;
        colour |= rd16(battle_nmi_scratch_5);
    } else {
        colour = rd16(battle_nmi_scratch_4) | part;
    }
    wr16(battle_nmi_scratch_4, colour);
}

/* The same downward, at least to 0. */
static void lower_part(u16 colour, u16 part, u32 amount, u16 over, u16 rest)
{
    u16 difference = (u16)((colour & part) - rd16(amount));

    wr16(battle_nmi_scratch_5, difference);
    if ((difference & over) == 0) {
        colour = rd16(battle_nmi_scratch_4) & rest;
        colour |= rd16(battle_nmi_scratch_5);
    } else {
        colour = rd16(battle_nmi_scratch_4) & rest;
    }
    wr16(battle_nmi_scratch_4, colour);
}

/*
 * @routine C1:417B BattleGfxLightenColour
 * WHAT IT DOES: Makes a colour lighter by the amounts at $2C.
 * HOW: Red, green and blue in turn; a part that would go past 31 stays there. Bit 15 of
 * the colour is lost unless all three go past.
 * WAITS: no.
 * Entry: the colour; the amounts for each part, in place, at $2C, $2E and $30.
 * Exit: the new colour, also at $32.
 */
u16 BattleGfxLightenColour(u16 a)
{
    wr16(battle_nmi_scratch_4, a);
    raise_part(a, RED, battle_nmi_scratch_1, 0x7FE0, GREEN | BLUE);
    raise_part(rd16(battle_nmi_scratch_4), GREEN, battle_nmi_scratch_2, 0x7C1F, RED | BLUE);
    raise_part(rd16(battle_nmi_scratch_4), BLUE, battle_nmi_scratch_3, 0x83FF, RED | GREEN);
    return rd16(battle_nmi_scratch_4);
}

/*
 * @routine C1:41E1 BattleGfxSpreadAmount
 * WHAT IT DOES: Makes the three amounts for red, green and blue out of one.
 * HOW: The same five bits at each part's place in a colour.
 * WAITS: no.
 * Entry: $2C the amount, 0 to 31. Exit: $2C, $2E and $30.
 */
void BattleGfxSpreadAmount(void)
{
    u16 amount = (u16)(rd16(battle_nmi_scratch_1) << 5) & GREEN;

    wr16(battle_nmi_scratch_2, amount);
    wr16(battle_nmi_scratch_3, (u16)(amount << 5) & BLUE);
    wr16(battle_nmi_scratch_1, rd16(battle_nmi_scratch_1) & RED);
}

/*
 * @routine C1:41FF BattleGfxDarkenColour
 * WHAT IT DOES: Makes a colour darker by the amounts at $2C.
 * HOW: Red, green and blue in turn; a part that would go below 0 becomes 0. Bit 15 of
 * the colour is lost.
 * WAITS: no.
 * Entry: the colour; the amounts for each part, in place, at $2C, $2E and $30.
 * Exit: the new colour, also at $32.
 */
u16 BattleGfxDarkenColour(u16 a)
{
    wr16(battle_nmi_scratch_4, a);
    lower_part(a, RED, battle_nmi_scratch_1, 0x7FE0, GREEN | BLUE);
    lower_part(rd16(battle_nmi_scratch_4), GREEN, battle_nmi_scratch_2, 0x7C1F, RED | BLUE);
    lower_part(rd16(battle_nmi_scratch_4), BLUE, battle_nmi_scratch_3, 0x83FF, RED | GREEN);
    return rd16(battle_nmi_scratch_4);
}

enum {
    FADE_NOT_BEGUN = 0x80, /* bit 7 of $7B83 */
    FADE_STEP = 4,
    FADE_DARKEST = 0x1C
};

/*
 * @routine C1:4265 BattleGfxFadeInColours
 * WHAT IT DOES: One frame of bringing the colours at $7E28 and $7E50 up from black. When
 * they are all there the next command of the display's queue gets its turn.
 * HOW: $7B83 is how much is taken off: $1C on the first frame, 4 less each time. Bit 7
 * set means that the fade has yet to begin, and the last step leaves it at $FC, so set.
 * WAITS: no.
 * Entry: nothing. Exit: the last value and the carry of its compare; after the last
 * frame what taking the command off the queue hands back.
 */
struct r_a16_c BattleGfxFadeInColours(void)
{
    enum { FADE_DONE = 0x100 - FADE_STEP };
    u16 a;
    u8 taken_off;

    if ((rd8(colour_fade_taken) & FADE_NOT_BEGUN) != 0) {
        wr8(colour_fade_taken, FADE_DARKEST);
    }
    a = BattleGfxShowFadedColours();
    taken_off = (u8)(rd8(colour_fade_taken) - FADE_STEP);
    wr8(colour_fade_taken, taken_off);
    if (taken_off == FADE_DONE) {
        return BattleGfxStepNext();
    }
    return (struct r_a16_c){ W(HI(a), taken_off), taken_off > FADE_DONE };
}

/*
 * @routine C1:4283 BattleGfxShowFadedColours
 * WHAT IT DOES: Works out the 12 colours at $7E28 and the eight at $7E50 for one step of
 * the fade.
 * HOW: From the tables at C1:4163 and C1:414B, whose colours are kept turned over, each
 * made darker by $7B83.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxShowFadedColours(void)
{
    u16 colour;

    wr16(battle_nmi_scratch_1, rd16(colour_fade_taken));
    BattleGfxSpreadAmount();
    for (u16 i = 0; i != 0x18; i += 2) {
        colour = rd16(fade_text_colours + i) ^ 0xFFFF;
        wr16(text_block_colours + i, BattleGfxDarkenColour(colour));
    }
    wr16(battle_nmi_scratch_1, rd16(colour_fade_taken));
    BattleGfxSpreadAmount();
    for (u16 i = 0; i != 0x10; i += 2) {
        colour = rd16(fade_greys + i) ^ 0xFFFF;
        wr16(grey_block_colours + i, BattleGfxDarkenColour(colour));
    }
    return 0;
}

/*
 * @routine C1:42C5 BattleGfxFadeOutColours
 * WHAT IT DOES: One frame of taking the colours at $7E28 and $7E50 down to black. When
 * that is done the next command of the display's queue gets its turn.
 * HOW: $7B83 is how much is taken off: 0 on the first frame, 4 more each time up to $1C.
 * WAITS: no.
 * Entry: nothing. Exit: the last value and the carry of its compare; after the last
 * frame what taking the command off the queue hands back.
 */
struct r_a16_c BattleGfxFadeOutColours(void)
{
    enum { FADE_DONE = FADE_DARKEST + FADE_STEP };
    u16 a;
    u8 taken_off;

    if ((rd8(colour_fade_taken) & FADE_NOT_BEGUN) != 0) {
        wr8(colour_fade_taken, 0);
    }
    a = BattleGfxShowFadedColours();
    taken_off = (u8)(rd8(colour_fade_taken) + FADE_STEP);
    wr8(colour_fade_taken, taken_off);
    if (taken_off == FADE_DONE) {
        return BattleGfxStepNext();
    }
    return (struct r_a16_c){ W(HI(a), taken_off), taken_off > FADE_DONE };
}
