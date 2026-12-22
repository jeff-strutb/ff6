/* animation_layers.c: the layers attacks are drawn on: emptied, and set before an attack and after it. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

enum { PICTURE_COLUMNS = 32, ROWS_A_FRAME = 16 };

static const LineBlend NO_BLEND = { .black = REGION_NEVER, .off = REGION_NEVER };

/* Both animation layers back to scroll 0. */
static void reset_scroll(void)
{
    animation_scroll_x = 0;
    animation_scroll_y = 0;
    layer_3_lines[0] = (LineScroll){ 0, 0 };
}

/* So many times sixteen of a layer's picture rows become empty, sixteen a frame. */
static Flow empty_rows(TileMap *map, u8 times)
{
    enum { EMPTY, WAIT };
    struct { u8 done; } *k;
    FlowStep *step = FLOW_ENTER(k);

    for (;;) {
        switch (step->at) {
        case EMPTY:
            if (k->done == times) {
                return flow_done();
            }
            battle_map_empty(map, 0, (u8)(PICTURE_ROWS + k->done * ROWS_A_FRAME), PICTURE_COLUMNS, ROWS_A_FRAME);
            step->at = WAIT;
            // fall through
        case WAIT:
            if (BattleGfxFrameStep() == FLOW_WAITS) {
                return FLOW_WAITS;
            }
            k->done++;
            step->at = EMPTY;
        }
    }
}

/*
 * @routine C1:AC32 BattleGfxClearAnimationMaps
 * WHAT IT DOES: Empties the frames' maps and the picture's rows of both animation layers.
 */
Flow BattleGfxClearAnimationMaps(void)
{
    enum { START, LAYER_1_GOES, LAYER_3_MAPS, LAYER_3_GOES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxClearLayer1Maps();
        step->at = LAYER_1_GOES;
        // fall through
    case LAYER_1_GOES:
        if (empty_rows(&battle_map_1, 2) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_3_MAPS;
        // fall through
    case LAYER_3_MAPS:
        BattleGfxClearLayer3Maps();
        step->at = LAYER_3_GOES;
        // fall through
    case LAYER_3_GOES:
        if (empty_rows(&battle_map_3, 2) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}

/*
 * @routine C1:B0F6 BattleGfxSendLayer3Map
 * @routine C1:B07B BattleGfxClearLayer3MapFar
 * WHAT IT DOES: Empties layer 3 where the battle's picture shows it.
 */
Flow BattleGfxSendLayer3Map(void)
{
    return empty_rows(&battle_map_3, 1);
}

/*
 * @routine C1:B10A BattleGfxSendEmptyMap
 * @routine C1:B106 BattleGfxSendEmptyMapFar
 * WHAT IT DOES: Empties layer 1's picture rows.
 */
Flow BattleGfxSendEmptyMap(void)
{
    return empty_rows(&battle_map_1, 2);
}

/* Attacks whose victims come apart and vanish when they are over. */
static bool effect_dissolves(void)
{
    u8 effect = animation.screen_effect;

    return !animation.enemies_on_layers && (effect == 0x0B || effect == 0x45 || effect == 0x6B);
}

/*
 * @routine C1:B082 BattleGfxEndAttackScreen
 * WHAT IT DOES: Puts the screen in order after an attack: every enemy drawn again, the animation layers empty, the
 * usual layers, nothing blended. After three attacks the struck enemies then come apart and vanish.
 */
Flow BattleGfxEndAttackScreen(void)
{
    enum { START, FIGURES_BACK, LAYER_1_EMPTIES, LAYER_3_EMPTIES, LAYERS_BACK, LOOK_BACK, SETTLE, DISSOLVE, END };
    enum { USUAL_LAYERS = SHOW_1 | SHOW_2 | SHOW_3 | SHOW_SPRITES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        enemies_drawn = 0xFF;
        BattleGfxFiguresOver();
        draw_marked_enemies = true;
        step->at = FIGURES_BACK;
        // fall through
    case FIGURES_BACK:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_1_EMPTIES;
        // fall through
    case LAYER_1_EMPTIES:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_3_EMPTIES;
        // fall through
    case LAYER_3_EMPTIES:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYERS_BACK;
        // fall through
    case LAYERS_BACK:
        animation_scroll_x = 0;
        animation_scroll_y = 0;
        battle_main_layers = USUAL_LAYERS;
        battle_look.big_tiles_1 = false;
        battle_look.big_tiles_3 = false;
        battle_look.layer_3_front = true;
        step->at = LOOK_BACK;
        // fall through
    case LOOK_BACK:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SETTLE;
        // fall through
    case SETTLE:
        reset_scroll();
        BattleGfxFillColourArithmetic(&NO_BLEND, 0);
        windowed_layers = 0;
        effect_window_shape = WINDOW_CIRCLE;
        BattleGfxShutWindows();
        enemies_drawn = 0xFF;
        if (!effect_dissolves()) {
            step->at = END;
            break;
        }
        step->at = DISSOLVE;
        // fall through
    case DISSOLVE:
        if (BattleGfxDissolveEnemies() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = END;
    }
    battle_main_layers = USUAL_LAYERS;
    return flow_done();
}

/* For an attack with enemies as part of a layer: layer 1 empty and in small tiles, then those enemies drawn on it. */
static Flow layers_with_enemies(void)
{
    enum { START, EMPTY_1, SHOWN, EMPTY_1_AGAIN, EMPTY_3, SCROLLED, DRAW, SENT };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxFiguresOver();
        draw_marked_enemies = true;
        battle_look.big_tiles_1 = false;
        battle_look.big_tiles_3 = true;
        enemies_drawn = 0xFF;
        step->at = EMPTY_1;
        // fall through
    case EMPTY_1:
        if (BattleGfxSendEmptyMap() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SHOWN;
        // fall through
    case SHOWN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        layer_1_shows_ground = false;
        step->at = EMPTY_1_AGAIN;
        // fall through
    case EMPTY_1_AGAIN:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EMPTY_3;
        // fall through
    case EMPTY_3:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        reset_scroll();
        step->at = SCROLLED;
        // fall through
    case SCROLLED:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = DRAW;
        // fall through
    case DRAW:
        BattleGfxDrawFlaggedOnLayer();
        step->at = SENT;
        // fall through
    case SENT:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    draw_marked_enemies = false;
    effect_records_enemy = 1;
    effect_records_member = 1;
    return flow_done();
}

/* For all others: both layers empty and in large tiles, with the colours of layer 1's animation. */
static Flow layers_for_animation(void)
{
    enum { START, EMPTY_1, EMPTY_3 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        BattleGfxLoadLayer1AnimationColours(layer_1_animation_colours);
        step->at = EMPTY_1;
        // fall through
    case EMPTY_1:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EMPTY_3;
        // fall through
    case EMPTY_3:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    reset_scroll();
    battle_look.big_tiles_1 = true;
    battle_look.big_tiles_3 = true;
    BattleGfxTargetUnder();
    return flow_done();
}

/*
 * @routine C1:B139 BattleGfxStartScreenEffect
 * WHAT IT DOES: Makes the layers ready for an attack and starts its screen effect.
 */
Flow BattleGfxStartScreenEffect(void)
{
    enum { LAYERS_READY, EFFECT };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LAYERS_READY:
        if ((animation.enemies_on_layers ? layers_with_enemies() : layers_for_animation()) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = EFFECT;
        // fall through
    case EFFECT:
        if (BattleGfxRunScreenEffect(animation.screen_effect) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    return flow_done();
}
