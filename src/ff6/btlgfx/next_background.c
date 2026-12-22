/* The change to the next background in the battle that goes up through several. */
#include "ff6.h"

enum {
    BACKGROUND_LAST = 0x36,
    BLACK_STEP = 32
};

/* The party's palettes, taken `step` shades down from the kept colours. */
static u16 darken_party(u8 step)
{
    enum { PARTY_COLOURS_AT = 0x0180, PARTY_COLOURS = 0x40 };
    u8 shade = step | 0xE0;

    wr8(display_scratch_3, shade);
    wr8(display_scratch_4, shade);
    wr8(display_scratch_5, shade);
    wr16(display_scratch_1, PARTY_COLOURS_AT);
    wr8(display_scratch_2, PARTY_COLOURS);
    return BattleGfxAnimDarkenColours();
}

/*
 * @routine C1:91D9 BattleGfxPartyToBlack
 * WHAT IT DOES: Lets the party's figures go dark until they are black.
 * HOW: Keeps the colours and takes 0 to 31 shades from the party's four palettes, a step
 * every four frames. Then the colour arithmetic is switched off on all lines.
 * WAITS: 128 frames.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPartyToBlack(void)
{
    u16 a = 0;
    u8 step = 0;

    inc8(party_figures_off);
    (void)BattleGfxKeepColours();
    do {
        BattleGfxWaitFourFrames(W(HI(a), step));
        a = darken_party(step);
        step++;
    } while (step != BLACK_STEP);
    wr8(party_figures_off, 0);
    wr16(display_scratch_1, 0);
    (void)BattleGfxFillColourArithmetic(0);
}

/*
 * @routine C1:9209 BattleGfxPartyFromBlack
 * WHAT IT DOES: Brings the party's figures back from black.
 * HOW: Keeps the colours, blackens the party's palettes, lets all four be shown at
 * $61AC, and takes 31 to 1 shades from the kept colours, a step every four frames. Then
 * the figures come before the background again.
 * WAITS: 129 frames.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPartyFromBlack(void)
{
    enum { BEFORE_ALL = 0x30, WHOLE_PARTY = 0x0F };
    u16 a;
    u8 step = BLACK_STEP - 1;

    inc8(party_figures_off);
    (void)BattleGfxKeepColours();
    for (u16 i = 0; i != 0x80; i++) {
        wr8(member_palettes + i, 0);
    }
    a = BattleGfxFrameStep(0);
    wr8(members_targetable_a, WHOLE_PARTY);
    do {
        BattleGfxWaitFourFrames(W(HI(a), step));
        a = darken_party(step);
        step--;
    } while (step != 0);
    BattleGfxSetPartyPriority(BEFORE_ALL);
    BattleGfxWaitFourFrames(W(HI(a), BEFORE_ALL));
    wr8(party_figures_off, 0);
    wr16(display_scratch_1, 0);
    (void)BattleGfxFillColourArithmetic(0);
}

/*
 * @routine C1:9253 BattleGfxWaitFourFrames
 * WHAT IT DOES: Lets four frames pass.
 * HOW: A call with the number.
 * WAITS: 4 frames.
 * Entry: a's high byte goes on. Exit: nothing.
 */
void BattleGfxWaitFourFrames(u16 a)
{
    (void)BattleGfxWaitFrames(W(HI(a), 4));
}

/*
 * @routine C1:925B BattleGfxSetPartyPriority
 * WHAT IT DOES: Sets the priority that the four party figures are drawn with.
 * HOW: Writes it into each member's record of 32 bytes.
 * WAITS: no.
 * Entry: a is the priority as the sprite's attributes have it. Exit: nothing.
 */
void BattleGfxSetPartyPriority(u8 a)
{
    wr8(member_priority, a);
    wr8(member_1_priority, a);
    wr8(member_2_priority, a);
    wr8(member_3_priority, a);
}

/*
 * @routine C1:9268 BattleGfxAddLayer2ToFigures
 * WHAT IT DOES: Sets the colour arithmetic of every line to add the subscreen to layer 2.
 * HOW: Both registers get 2 on all lines, and layer 5, the figures, is the subscreen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAddLayer2ToFigures(void)
{
    wr16(display_scratch_1, 0x0202);
    (void)BattleGfxFillColourArithmetic(0x10);
}

/*
 * @routine C1:9272 BattleGfxNextBackground
 * WHAT IT DOES: Leaves the background of this battle for the next one, by scrolling: the
 * picture goes by, the new one is loaded, and the party comes back out of the dark.
 * HOW: The number of the background goes up by one. The screen moves 152 lines, one every
 * eight frames; if the last background, $36, is the next, a sound command goes out on the
 * way, 32 lines in. With the new background loaded and the scroll back at 0, the battle's
 * other pictures are loaded again and the party is brought back from black. The flags that
 * held the battle are cleared.
 * WAITS: 1216 frames for the scroll, and those of loading and of the party's return; twice
 * for the beam to be below line 160.
 * Entry: a's high byte goes on. Exit: nothing.
 */
void BattleGfxNextBackground(u16 a)
{
    enum {
        SCROLL_AT_SOUND = 0xFFE0,
        SCROLL_END = 0xFF68,
        ALL_LAYERS = 0x17
    };
    u16 scroll;
    u8 background;

    wr8(command_records_filled, 0);
    inc8(battle_background_shown);
    wr8(battle_layer2_map_reg, 0x62);
    wr8(members_in_battle, 0);
    wr8(enemies_in_battle, 0);
    background = rd8(battle_background_shown);
    a = BattleGfxLoadNextBackground(W(HI(a), background));
    (void)BattleGfxFrameStep(a);
    a = 0;
    wr16(shake_down, 0);
    inc8(sound_command_89_asked);
    do {
        a = BattleGfxWaitFrames(W(HI(a), 8));
        if (rd8(battle_background_shown) == BACKGROUND_LAST && rd16(shake_down) == SCROLL_AT_SOUND) {
            inc8(sound_command_busy);
            wr8(sound_command, 0x10);
            wr8(sound_operand_1, 0x52);
            wr8(sound_operand_2, 0xFF);
            SoundDoorRequest();
            wr8(sound_command_busy, 0);
        }
        scroll = (u16)(rd16(shake_down) - 1);
        wr16(shake_down, scroll);
    } while (scroll != SCROLL_END);

    wr8(shake_across, 0);
    wr8(background_keep_map_2, background);
    a = BattleGfxChangeBackgroundPart(W(HI(a), background));
    (void)BattleGfxFrameStep(a);
    BattleGfxWaitLowLine();
    wr16(shake_down, 0);
    (void)BattleGfxFrameStep(0);
    BattleGfxLoadOtherBackground(background);
    BattleGfxWaitLowLine();
    wr8(battle_layer2_map_reg, 0x61);
    BattleGfxSetUpNextFormation();
    BattleGfxAddLayer2ToFigures();
    BattleGfxSetPartyPriority(0);
    BattleGfxPartyFromBlack();
    wr8(menu_main_layers, ALL_LAYERS);
    wr8(battle_main_layers, ALL_LAYERS);
    wr8(pause_held_off, 0);
    wr8(running_forbidden, 0);
    wr8(screen_shake, 0);
    wr8(battle_held, 0);
    if (rd8(battle_background_shown) == BACKGROUND_LAST) {
        wr8(enemies_not_vanished, rd8(monsters_not_drawn) ^ 0xFF);
        wr8(battle_begins_empty, 0);
    }
}
