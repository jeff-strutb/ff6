/* The background layers attacks are drawn on: clearing them, sending their maps, and the
   screen's settings before and after an attack. */
#include "ff6.h"

enum {
    IN_WORK_RAM = 0x7E,
    LAYER_3_MAP = 0x5400,   /* places in video memory */
    LAYER_1_MAP = 0x0C00,
    BIG_TILES_1 = 0x10,     /* bits of the background mode: 16 dot tiles on layer 1, */
    LAYER_3_FRONT = 0x08,   /* layer 3 in front, */
    BIG_TILES_3 = 0x40      /* and 16 dot tiles on layer 3 */
};

/* Both animation layers back to scroll 0. */
static void reset_scroll(void)
{
    wr16(animation_a_scroll_x, 0);
    wr16(animation_a_scroll_y, 0);
    wr16(scroll_table_c, 0);
    wr16(scroll_table_c + 2, 0);
}

/*
 * @routine C1:AC32 BattleGfxClearAnimationMaps
 * WHAT IT DOES: Clears the maps of the two animation layers, in work RAM and on the screen.
 * HOW: Two routines fill the maps in bank $7F with empty tiles; the first $800 bytes of
 * each are sent to video memory at $0C00 and $5400.
 * WAITS: for the frames the transfers take.
 * Entry: nothing. Exit: A as the last transfer leaves it.
 */
u16 BattleGfxClearAnimationMaps(void)
{
    u16 a;

    a = BattleGfxClearLayer1Maps();
    wr16(display_scratch_1, 0x0800);
    (void)BattleGfxSendInPieces(W(HI(a), 0x7F), PTR(0x7FC400), LAYER_1_MAP);
    a = BattleGfxClearLayer3Maps();
    wr16(display_scratch_1, 0x0800);
    return BattleGfxSendInPieces(W(HI(a), 0x7F), PTR(0x7FE400), LAYER_3_MAP);
}

/*
 * @routine C1:AFFD BattleGfxSetColourMathFar
 * WHAT IT DOES: Gives all lines of the battle picture new colour arithmetic, low on the
 * screen so that the change does not show; for bank C2.
 * HOW: Waits for line 160, then fills the table that is sent line by line.
 * WAITS: for the picture to reach line 160.
 * Entry: A the layers of the sub screen, $10 the two bytes of the colour arithmetic.
 * Exit: A's low byte as it came.
 */
u16 BattleGfxSetColourMathFar(u8 sub_screen)
{
    BattleGfxWaitLowLine();
    return BattleGfxFillColourArithmetic(sub_screen);
}

/*
 * @routine C1:B004 BattleGfxWaitLowLine
 * WHAT IT DOES: Waits until the picture is drawn down to line 160.
 * HOW: Resets the counter's byte order, latches the counters and reads the line's low
 * byte, until that is 160 or more.
 * WAITS: for line 160.
 * Entry: nothing. Exit: nothing; A is kept.
 */
void BattleGfxWaitLowLine(void)
{
    do {
        (void)rd8(STAT78);
        (void)rd8(SLHV);
    } while (rd8(OPVCT) < 0xA0);
}

/*
 * @routine C1:B07B BattleGfxClearLayer3MapFar
 * WHAT IT DOES: Clears the map of layer 3 on the screen, for bank C2.
 * HOW: Fills the map in work RAM with empty tile $1EE and sends it.
 * WAITS: for the frames the transfer takes.
 * Entry: nothing. Exit: A as the transfer leaves it.
 */
u16 BattleGfxClearLayer3MapFar(void)
{
    u16 a = BattleGfxClearLayerMap1EE();

    return BattleGfxSendLayer3Map(a);
}

/*
 * @routine C1:B082 BattleGfxEndAttackScreen
 * WHAT IT DOES: Puts the screen in order after an attack: enemies drawn again, the
 * animation layers cleared, normal layers, no colour arithmetic. After three attacks (screen
 * effects $0B, $45 and $6B) the struck enemies then come apart and vanish.
 * HOW: Shows every enemy ($60AB), sends the enemies' map and an empty map for layer 3, sets
 * the scrolls to 0, the tiles back to 8 dots with layer 3 in front, and the windows for all
 * layers; then clears up after the screen effect.
 * WAITS: for the frames its transfers and the vanishing take.
 * Entry: nothing. Exit: A's low byte is $17.
 */
u16 BattleGfxEndAttackScreen(void)
{
    enum { ALL_LAYERS = 0x17 };
    u16 a;
    u8 mode, effect;

    wr8(enemies_drawn_mask, 0xFF);
    a = BattleGfxFiguresOver();
    wr8(draw_figures_way, 0);
    (void)BattleGfxFrameStep(a);
    (void)BattleGfxClearEnemyLayer();
    a = BattleGfxClearLayerMap1EE();
    a = BattleGfxSendLayer3Map(a);
    wr16(animation_a_scroll_x, 0);
    wr16(animation_a_scroll_y, 0);
    wr8(battle_main_layers, ALL_LAYERS);
    mode = rd8(battle_mode_top);
    mode &= (u8)~(BIG_TILES_1 | BIG_TILES_3);
    mode |= LAYER_3_FRONT;
    wr8(battle_mode_top, mode);
    (void)BattleGfxFrameStep(mode);
    wr16(display_scratch_1, 0);
    reset_scroll();
    (void)BattleGfxFillColourArithmetic(0);
    wr8(W12SEL, 0x33);
    wr8(W34SEL, 0x33);
    wr8(effect_window_shape, 0);
    a = BattleGfxShutWindowsFar();
    wr8(enemies_drawn_mask, 0xFF);
    effect = rd8(animation_screen_effect);
    if (effect == 0x6B || effect == 0x45 || effect == 0x0B) {
        a = BattleGfxDissolveEnemies();
    }
    wr8(battle_main_layers, ALL_LAYERS);
    return W(HI(a), ALL_LAYERS);
}

/*
 * @routine C1:B0F6 BattleGfxSendLayer3Map
 * WHAT IT DOES: Sends the battle map built at $A97F to layer 3.
 * HOW: $400 bytes to $5400 in video memory.
 * WAITS: for the frames the transfer takes.
 * Entry: A's high byte is handed on. Exit: A as the transfer leaves it.
 */
u16 BattleGfxSendLayer3Map(u16 a)
{
    wr16(display_scratch_1, 0x0400);
    return BattleGfxSendInPieces(W(HI(a), IN_WORK_RAM), PTR(enemy_layer_map), LAYER_3_MAP);
}

/*
 * @routine C1:B106 BattleGfxSendEmptyMapFar
 * WHAT IT DOES: Sends an empty map to a place in video memory, for bank C2.
 * HOW: Calls the routine that does it.
 * WAITS: for the frames the transfer takes.
 * Entry: Y the place. Exit: as C1:B10A.
 */
u16 BattleGfxSendEmptyMapFar(u16 vram)
{
    return BattleGfxSendEmptyMap(vram);
}

/*
 * @routine C1:B10A BattleGfxSendEmptyMap
 * WHAT IT DOES: Sends an empty map to a place in video memory.
 * HOW: Clears the map at $AE3F and sends its $800 bytes.
 * WAITS: for the frames the transfer takes.
 * Entry: Y the place. Exit: A as the transfer leaves it.
 */
u16 BattleGfxSendEmptyMap(u16 vram)
{
    u16 a = BattleGfxClearSpareMap();

    wr16(display_scratch_1, 0x0800);
    return BattleGfxSendInPieces(W(HI(a), IN_WORK_RAM), PTR(tile_work_buffer), vram);
}

/*
 * @routine C1:B11B BattleGfxClearSpareMap
 * WHAT IT DOES: Fills the map at $AE3F with empty tiles.
 * HOW: 1024 entries of $02EE, the four quarters side by side.
 * WAITS: no.
 * Entry: nothing. Exit: A is 0.
 */
u16 BattleGfxClearSpareMap(void)
{
    enum { EMPTY = 0x02EE, QUARTER = 0x200 };
    u16 at;

    for (at = 0; at < QUARTER; at += 2) {
        wr16(tile_work_buffer + at, EMPTY);
        wr16(tile_work_buffer + 512 + at, EMPTY);
        wr16(tile_work_buffer + 1024 + at, EMPTY);
        wr16(tile_work_buffer + 1536 + at, EMPTY);
    }
    return 0;
}

/*
 * @routine C1:B139 BattleGfxStartScreenEffect
 * WHAT IT DOES: Makes the background layers ready for an attack and starts its screen
 * effect.
 * HOW: The effect's number is at $627D. With bit 7 set layer 1 is emptied, layer 3 gets
 * large tiles and layer 1 small ones, the map with all enemies goes to both layers, and
 * then layer 1 gets a second drawing of those the effect picks. Otherwise the battle
 * background's colours are loaded as the attack wants them, the enemies' map and an empty
 * layer 3 are sent, and both layers get large tiles. The scrolls go to 0. The effect's own
 * routine is called at the end.
 * WAITS: for the frames the transfers and the effect take.
 * Entry: A's high byte is handed on. Exit: nothing.
 */
void BattleGfxStartScreenEffect(u16 a)
{
    u8 effect = rd8(animation_screen_effect);
    u8 mode;

    if (effect & 0x80) {
        (void)BattleGfxFiguresOver();
        wr8(draw_figures_way, 0);
        mode = rd8(battle_mode_top);
        mode &= (u8)~BIG_TILES_1;
        mode |= BIG_TILES_3;
        wr8(battle_mode_top, mode);
        wr8(enemies_drawn_mask, 0xFF);
        a = BattleGfxSendEmptyMap(LAYER_1_MAP);
        (void)BattleGfxFrameStep(a);
        wr8(battle_layer1_map_reg, 0x0C);
        a = BattleGfxClearEnemyLayer();
        (void)BattleGfxSendLayer3Map(a);
        reset_scroll();
        (void)BattleGfxFrameStep(0);
        a = BattleGfxDrawFlaggedOnLayer();
        a = BattleGfxSendEnemyLayer(a);
        wr8(draw_figures_way, 1);
        wr8(effect_records_enemy, 1);
        wr8(effect_records_member, 1);
    } else {
        (void)BattleGfxLoadLayer1AnimationColours(W(HI(a), rd8(layer1_animation_palette)));
        (void)BattleGfxClearEnemyLayer();
        a = BattleGfxClearLayerMap1EE();
        (void)BattleGfxSendLayer3Map(a);
        reset_scroll();
        mode = rd8(battle_mode_top);
        mode |= BIG_TILES_1 | BIG_TILES_3;
        wr8(battle_mode_top, mode);
        a = BattleGfxTargetUnder(mode);
    }
    BattleGfxRunScreenEffect(W(HI(a), effect));
}
