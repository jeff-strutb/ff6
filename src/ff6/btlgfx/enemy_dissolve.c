/* Enemies that come apart line by line and fade away. */
#include "ff6.h"

/*
 * @routine C1:AF57 BattleGfxDissolveEnemies
 * WHAT IT DOES: Makes the struck enemies vanish one after the other: each comes apart, the
 * even lines to one side and the odd ones to the other, while its colours go dark.
 * HOW: Goes through the six bits of the result entry's byte 5. An enemy who is struck is
 * drawn alone on the layer, all the others are kept by $60AB, and sound $BE is played at his
 * place. For 32 frames the lines are moved by 16 times the sine of an angle that grows to a
 * quarter turn, and the colours lose one step a frame. Then the enemy is struck from those
 * shown ($201E) and the map is sent anew. The layer goes by scroll table 6 meanwhile, and
 * by table 3 again afterwards.
 * WAITS: 32 frames and some more for each struck enemy.
 * Entry: nothing. Exit: A's low byte is 3.
 */
u16 BattleGfxDissolveEnemies(void)
{
    enum { ENEMIES = 6, OWN_SCROLL = 6, USUAL_SCROLL = 3, SOUND = 0xBE };
    enum { AMPLITUDE = 0x10, QUARTER_TURN = 0x40 };
    u16 a;
    u8 enemy, struck, angle, shown;

    a = BattleGfxEffectPummelFar();
    wr8(scroll_table_choice, OWN_SCROLL);
    struck = rd8(AT(0x7E, rd16(display_action_pointer)) + 5);
    wr8(targets_struck + 1, struck);
    wr8(targets_struck, 0);
    wr8(draw_figures_way, 0);
    a = BattleGfxFrameStep(W(HI(a), struck));
    do {
        a = BattleGfxFrameStep(a);
        enemy = rd8(targets_struck);
        struck = rd8(targets_struck + 1);
        struck &= rd8(number_bits + W(HI(a), enemy));
        if (struck != 0) {
            a = BattleGfxDrawEnemiesOnLayer(struck);
            a = BattleGfxSetActorPose(a);
            a = BattleGfxSendEnemyLayer(a);
            a = BattleGfxFrameStep(a);
            wr8(enemies_drawn_mask, struck ^ 0xFF);
            wr8(swing_angle_across, 0);
            wr8(display_scratch_1, 0x80);
            BattleGfxAskSound(SOUND);
            a = W(HI(a), 0x18);
            do {
                a = BattleGfxFrameStep(a);
                (void)rd8(swing_angle_across);
                wr16(display_scratch_11, AMPLITUDE);
                angle = rd8(swing_angle_across);
                (void)BattleGfxSineTimes(W(HI(a), angle));
                BattleGfxSpreadLines();
                a = BattleGfxDarkenLayerColours();
                angle = rd8(swing_angle_across) + 2;
                wr8(swing_angle_across, angle);
                a = W(HI(a), angle);
            } while (angle != QUARTER_TURN);
            wr16(display_scratch_13, 0);
            BattleGfxSpreadLines();
            shown = rd8(enemies_in_battle);
            shown &= rd8(enemies_shown);
            shown &= rd8(enemies_drawn_mask);
            wr8(enemies_in_battle, shown);
            a = BattleGfxClearEnemyLayer();
        }
        inc8(targets_struck);
        enemy = rd8(targets_struck);
        a = W(HI(a), enemy);
    } while (enemy != ENEMIES);
    (void)BattleGfxFrameStep(a);
    (void)BattleGfxClearEnemyLayer();
    wr16(display_scratch_1, 0);
    wr16(animation_a_scroll_x, 0);
    wr16(animation_a_scroll_y, 0);
    a = BattleGfxFillColourArithmetic(0);
    wr8(scroll_table_choice, USUAL_SCROLL);
    return W(HI(a), USUAL_SCROLL);
}

/*
 * @routine C1:B02A BattleGfxDarkenLayerColours
 * WHAT IT DOES: Takes one step of red, green and blue from sixteen colours of the
 * animation layer.
 * HOW: Prepares the step for the three parts of a colour, then does each colour at $7E60;
 * a part that would go below 0 is left as it is.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 BattleGfxDarkenLayerColours(void)
{
    enum { STEP = 0x00E1 };
    u16 at;

    wr16(display_scratch_3, STEP);
    wr16(display_scratch_4, STEP);
    wr16(display_scratch_5, STEP);
    BattleGfxSpreadColourLevels();
    for (at = 0; at < 16 * 2; at += 2) {
        wr16(layer_palettes + at, BattleGfxSubtractColour(rd16(layer_palettes + at)));
    }
    return 0;
}

/*
 * @routine C1:B04F BattleGfxWaitLowLineOnce
 * WHAT IT DOES: Waits until the picture is drawn down to line 160.
 * HOW: Latches the counters and reads the line until it is 160 or more. The byte order is
 * not reset, so every second read gives the counter's high byte.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWaitLowLineOnce(void)
{
    do {
        (void)rd8(SLHV);
    } while (rd8(OPVCT) < 0xA0);
}

/*
 * @routine C1:B05C BattleGfxSpreadLines
 * WHAT IT DOES: Moves the even lines of a layer to one side and the odd ones to the other.
 * HOW: Waits until the lines concerned are drawn, then writes the shift and its opposite
 * into the sixteen pairs at $63B0 and $63F0. The opposite is one less than it should be.
 * WAITS: for line 160.
 * Entry: $28 the shift. Exit: nothing.
 */
void BattleGfxSpreadLines(void)
{
    u16 at, shift;

    BattleGfxWaitLowLineOnce();
    for (at = 0; at < 0x40; at += 4) {
        shift = rd16(display_scratch_13);
        wr16(layer1_line_shifts + at, shift);
        wr16(layer1_line_shifts + 64 + at, shift ^ 0xFFFF);
    }
}
