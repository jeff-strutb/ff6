/* effect_figures.c: screen effects that single out a figure: they put who is struck, or who acts, on a layer of his own
   so that the effect can change it, or let figures stand before or behind the animation. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

/*
 * @routine C2:FAA5 BattleGfxEnemyBit
 * WHAT IT DOES: A set with the one enemy; an empty one for a member.
 */
static u8 enemy_alone(u8 figure)
{
    return figure_is_enemy(figure) ? (u8)(1u << enemy_of(figure)) : 0;
}

/* Copies the member's 16 colours to the palette of what is drawn on layer 1. */
static void member_colours_to_layer(u8 member)
{
    enum { PALETTE_COLOURS = 16 };

    for (unsigned i = 0; i < PALETTE_COLOURS; i++) {
        battle_colours[COLOURS_LAYER + i] = battle_colours[COLOURS_MEMBERS + member_colours_of(member) * PALETTE_COLOURS + i];
    }
}

/* Puts a figure before all layers. */
static void figure_in_front(u8 figure)
{
    if (figure_is_enemy(figure)) {
        enemy_figures[enemy_of(figure)].priority = PRIORITY_OVER;
    } else {
        member_figures[figure].priority = PRIORITY_OVER;
    }
}

/*
 * @routine C2:F36F BattleGfxTargetInFront
 * WHAT IT DOES: Puts the figure that is struck before all layers.
 */
static void target_in_front(void)
{
    figure_in_front(BattleGfxPickTarget());
}

/*
 * @routine C2:F2F1 BattleGfxActorInFront
 * WHAT IT DOES: Puts the member who acts before all layers. Nothing is done for an enemy.
 */
static void member_who_acts_in_front(void)
{
    u8 actor = BattleGfxWhoActs();

    if (!figure_is_enemy(actor)) {
        figure_in_front(actor);
    }
}

/* Everybody over the layers, all enemies drawn, and a frame for it to show; then layer 3's map is emptied.
   `target_under` puts the target and those nearer than it under the layers after that frame. */
static Flow ready_layers(bool target_under)
{
    enum { FIGURES, FRAME, LAYER };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case FIGURES:
        draw_marked_enemies = true;
        BattleGfxFiguresOver();
        step->at = FRAME;
        /* fall through */
    case FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (target_under) {
            BattleGfxTargetUnder();
        }
        step->at = LAYER;
        /* fall through */
    case LAYER:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/* Empties layer 1 and readies it for a member's figure: big tiles, layer 3 not in front, and his colours. The layer is
   off the screen meanwhile. */
static Flow ready_layer_1_for_member(u8 member)
{
    enum { LOOK, EMPTIES };
    struct { u8 shown_before; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case LOOK:
        k->shown_before = battle_main_layers;
        battle_main_layers &= (u8)~SHOW_1;
        battle_look.layer_3_front = false;
        battle_look.big_tiles_1 = true;
        battle_look.big_tiles_3 = true;
        step->at = EMPTIES;
        /* fall through */
    case EMPTIES:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_main_layers = k->shown_before;
        member_colours_to_layer(member);
        break;
    }
    return flow_done();
}

/* Draws an enemy alone on layer 1, besides his sprites. For a member the layer is only emptied. */
static Flow draw_enemy_on_layer(u8 figure)
{
    enum { DRAWS, SENDS, FRAME };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case DRAWS:
        BattleGfxDrawEnemiesOnLayer(enemy_alone(figure));
        step->at = SENDS;
        /* fall through */
    case SENDS:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FRAME;
        /* fall through */
    case FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/* Draws an enemy alone on layer 1 and takes him out of the others' drawing. He and those nearer than he go under the
   layer, which is off the screen meanwhile and has small tiles; layer 3 is not in front. */
static Flow enemy_changes_to_layer_1(u8 figure)
{
    enum { DRAWS, SENDS, FRAME, SHOWS };
    struct { u8 shown_before; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case DRAWS:
        k->shown_before = battle_main_layers;
        battle_main_layers &= (u8)~SHOW_1;
        BattleGfxDrawEnemiesOnLayer(enemy_alone(figure));
        step->at = SENDS;
        /* fall through */
    case SENDS:
        if (BattleGfxSendEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxFiguresFromUnder(figure);
        step->at = FRAME;
        /* fall through */
    case FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.layer_3_front = false;
        battle_look.big_tiles_1 = false;
        battle_main_layers = k->shown_before;
        enemies_drawn = (u8)~enemy_alone(figure);
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/* Puts a figure on layer 1 and adds layer 3 to that. The enemies the attack wanted on the layer are not drawn there. */
static Flow figure_on_layer_1(u8 figure)
{
    enum { LAYERS, FIGURE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case LAYERS:
        if (ready_layers(false) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if ((figure_is_enemy(figure) ? enemy_changes_to_layer_1(figure)
                                     : ready_layer_1_for_member(figure)) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        animation.enemies_on_layers = false;
        effect_blend(SHOW_1, SHOW_3);
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F8D1 BattleGfxEffectTargetOnLayer1
 * WHAT IT DOES: Effect $1D, for Haste, Bserk, Joker Doom, Bum Rush, Dischord and WallChange, and the start of several
 * others: puts the figure that is struck on layer 1, with layer 3 added to it.
 * HOW: An enemy is drawn on the layer in place of his sprites. For a member the layer is emptied and gets his colours;
 * his figure comes from the animation's maps.
 */
Flow BattleGfxEffectTargetOnLayer1(void)
{
    return figure_on_layer_1(BattleGfxPickTarget());
}

/*
 * @routine C2:EACB BattleGfxEffectActorOnLayer1
 * WHAT IT DOES: Effect $77: the same for the figure that acts.
 */
Flow BattleGfxEffectActorOnLayer1(void)
{
    return figure_on_layer_1(BattleGfxWhoActs());
}

/*
 * @routine C2:F84E BattleGfxEffectDoom
 * WHAT IT DOES: Effect $27, for Doom, Roulette and SabreSoul: puts the figure that is struck on layer 1 and adds layer
 * 2 and the sprites to it. Nothing is done if everybody who is struck throws it back.
 * HOW: An enemy is drawn on the layer; for a member only his colours are loaded and layer 1 gets big tiles. The
 * figure's sprites are before all layers, and layer 3 is behind.
 */
Flow BattleGfxEffectDoom(void)
{
    enum { START, LAYERS, FIGURE, SHOWS };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 target = BattleGfxPickTarget();

    switch (step->at) {
    case START:
        if ((targets_struck & ~targets_apart) == 0) {
            break;
        }
        step->at = LAYERS;
        /* fall through */
    case LAYERS:
        if (ready_layers(true) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if (figure_is_enemy(target)) {
            if (draw_enemy_on_layer(target) == FLOW_WAITS) {
                return FLOW_WAITS;
            }
        } else {
            member_colours_to_layer(target);
            battle_look.big_tiles_1 = true;
        }
        animation.enemies_on_layers = false;
        target_in_front();
        step->at = SHOWS;
        /* fall through */
    case SHOWS:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.layer_3_front = false;
        battle_look.big_tiles_3 = true;
        effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F322 BattleGfxEnemyOntoLayer1
 * WHAT IT DOES: Draws one enemy alone on layer 1 in place of his sprites, the member who acts before it. For a member
 * the layer stays empty. Two slots are drawn for each figure.
 * HOW: Everybody comes before the layers first, then the target and those nearer than it go behind; layer 1 gets small
 * tiles.
 */
static Flow enemy_onto_layer_1(u8 figure)
{
    enum { FIGURES, FRAME, DRAWS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case FIGURES:
        BattleGfxFiguresOver();
        draw_marked_enemies = true;
        step->at = FRAME;
        /* fall through */
    case FRAME:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxTargetUnder();
        battle_look.big_tiles_1 = false;
        member_who_acts_in_front();
        step->at = DRAWS;
        /* fall through */
    case DRAWS:
        if (draw_enemy_on_layer(figure) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        enemies_drawn = (u8)~enemy_alone(figure);
        animation.enemies_on_layers = false;
        BattleGfxTwoEffectRecords();
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F305 BattleGfxEffectStruckEnemyOnLayer1
 * WHAT IT DOES: Effect $06: puts the enemy that is struck on layer 1.
 */
Flow BattleGfxEffectStruckEnemyOnLayer1(void)
{
    return enemy_onto_layer_1(BattleGfxPickTarget());
}

/*
 * @routine C2:ED6E BattleGfxEffectActingEnemyOnLayer1
 * WHAT IT DOES: Effect $62, for Mind Blast, Seize and Zinger: puts the enemy who acts on layer 1.
 */
Flow BattleGfxEffectActingEnemyOnLayer1(void)
{
    return enemy_onto_layer_1(BattleGfxWhoActs());
}

/*
 * @routine C2:EA65 BattleGfxEffectTargetOnLayer1Text
 * WHAT IT DOES: Effect $7C: the figure that is struck on layer 1, layer 3 in front.
 */
Flow BattleGfxEffectTargetOnLayer1Text(void)
{
    if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    battle_look.layer_3_front = true;
    return FLOW_DONE;
}

/*
 * @routine C2:EA71 BattleGfxEffectTargetHiddenOnLayer1
 * WHAT IT DOES: Effect $7B: as effect $7C, with layer 1 off the main screen.
 */
Flow BattleGfxEffectTargetHiddenOnLayer1(void)
{
    enum { HIDES, FIGURE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case HIDES:
        battle_main_layers &= (u8)~SHOW_1;
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if (BattleGfxEffectTargetOnLayer1Text() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EC4B BattleGfxEffectMirager
 * WHAT IT DOES: Effect $66, for Mirager: the figure that is struck on layer 1, the animation of that layer held back.
 */
Flow BattleGfxEffectMirager(void)
{
    if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    layer_1_picture.held = true;
    return FLOW_DONE;
}

/*
 * @routine C2:EB97 BattleGfxEffectTargetLoses
 * WHAT IT DOES: Effect $70: the figure that is struck on layer 1, with its animation six times at once. Nothing plays
 * on the layers if it is a member who was shown as fallen.
 */
Flow BattleGfxEffectTargetLoses(void)
{
    enum { COPIES, FIGURE };
    FlowStep *step = FLOW_ENTER_PLAIN();
    u8 target = BattleGfxPickTarget();

    switch (step->at) {
    case COPIES:
        BattleGfxEffectDispel();
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        layer_1_picture.held = false;
        if (!figure_is_enemy(target) && (member_figures[target].states_shown & STATE_WOUND) != 0) {
            anim_slots[SLOT_LAYER_1].kind = SLOT_FREE;
            anim_slots[SLOT_LAYER_3].kind = SLOT_FREE;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EBBC BattleGfxEffectSlow
 * WHAT IT DOES: Effect $6F, for Slow: the animation four times on each target, and the figure that is struck on layer
 * 1.
 */
Flow BattleGfxEffectSlow(void)
{
    enum { COPIES, FIGURE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case COPIES:
        BattleGfxEffectMute();
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C2:F2B9 BattleGfxEffectRegen
 * WHAT IT DOES: Effect $24, for Antdot, Regen and Star Prism: the animation six times on each target, and the figure
 * that is struck on layer 1.
 */
Flow BattleGfxEffectRegen(void)
{
    enum { COPIES, FIGURE };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case COPIES:
        BattleGfxEffectLife();
        step->at = FIGURE;
        /* fall through */
    case FIGURE:
        if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        break;
    }
    return flow_done();
}

/*
 * @routine C2:EB87 BattleGfxEffectSoulOut
 * WHAT IT DOES: Effect $73, for Soul Out: as Doom, with the animation four times on each target, all at once, and layer
 * 1's held back. The sprites are added to layer 2.
 */
Flow BattleGfxEffectSoulOut(void)
{
    if (BattleGfxEffectDoom() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    layer_1_picture.held = true;
    effect_trail(0, 3);
    effect_blend(SHOW_2, SHOW_SPRITES);
    return FLOW_DONE;
}

/*
 * @routine C2:EE99 BattleGfxEffectClear
 * WHAT IT DOES: Effect $58, for Clear: the figure that is struck on layer 1, layer 3 in front with layers 1 and 2 and
 * the sprites added to it.
 */
Flow BattleGfxEffectClear(void)
{
    if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    battle_look.layer_3_front = true;
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    return FLOW_DONE;
}

/*
 * @routine C2:EEBD BattleGfxEffectXfer
 * WHAT IT DOES: Effect $55, for X-fer: as Clear, with layer 3 seen through a window with a beam and the animation six
 * times on each target, two frames apart.
 */
Flow BattleGfxEffectXfer(void)
{
    if (BattleGfxEffectClear() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    layers_in_window(SHOW_3, WINDOW_WITH_BEAM);
    effect_trail(2, 5);
    return FLOW_DONE;
}

/*
 * @routine C2:F2BF BattleGfxEffectDarkenThroughLayer3
 * WHAT IT DOES: Effect $08: the figure that is struck on layer 1, and layer 3, seen through the window, darkened by all
 * the others.
 * HOW: Layer 3's map is emptied once more and put in front with big tiles, its first line at rest and its animation
 * held back.
 */
Flow BattleGfxEffectDarkenThroughLayer3(void)
{
    enum { FIGURE, EMPTIES };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case FIGURE:
        if (BattleGfxEffectTargetOnLayer1() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        effect_darken(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
        layers_in_window(SHOW_3, WINDOW_CIRCLE);
        step->at = EMPTIES;
        /* fall through */
    case EMPTIES:
        if (BattleGfxSendLayer3Map() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.big_tiles_3 = true;
        battle_look.layer_3_front = true;
        layer_3_lines[0] = (LineScroll){ 0, 0 };
        layer_3_picture.held = true;
        break;
    }
    return flow_done();
}

/* Everybody before the animation's layer, then the figure that acts and all that stand nearer than it under it. */
static void actor_under_layer(void)
{
    BattleGfxFiguresOver();
    BattleGfxFiguresFromUnder(BattleGfxWhoActs());
}

/*
 * @routine C2:F436 BattleGfxEffectAroundActor
 * WHAT IT DOES: Effect $04: the animation on layer 1, seen through the window, goes behind who acts and before those
 * nearer than he. Layers 1 and 2 and the sprites are added to layer 3.
 */
void BattleGfxEffectAroundActor(void)
{
    effect_blend(SHOW_3, SHOW_1 | SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    actor_under_layer();
    figure_in_front(BattleGfxWhoActs());
    set_effect_records(2);
}

/*
 * @routine C2:F748 BattleGfxEffectSpiraler
 * WHAT IT DOES: Effect $0F, for W Wind and Spiraler: the animation on layer 1 before who acts, layer 2 and the sprites
 * added to it. Layer 3 goes behind.
 */
void BattleGfxEffectSpiraler(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    actor_under_layer();
    set_effect_records(2);
    battle_look.layer_3_front = false;
}

/*
 * @routine C2:F7A8 BattleGfxEffectStorm
 * WHAT IT DOES: Effect $13, for Storm: the animation on layer 1 before who acts, seen through the window, layer 2 and
 * the sprites added to it.
 */
void BattleGfxEffectStorm(void)
{
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    actor_under_layer();
    set_effect_records(2);
}

/*
 * @routine C2:F7CE BattleGfxEffectMantra
 * WHAT IT DOES: Effect $0E, for Mantra: the animation on layer 1 before who acts, seen through a window with large
 * waves, the sprites added to it.
 */
void BattleGfxEffectMantra(void)
{
    effect_blend(SHOW_1, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_WAVES_LARGE);
    actor_under_layer();
    set_effect_records(2);
}

/*
 * @routine C2:EE8D BattleGfxEffectSlimer
 * WHAT IT DOES: Effect $5A, for Slimer: as Mantra, with middling waves and layer 2 added as well.
 */
void BattleGfxEffectSlimer(void)
{
    BattleGfxEffectMantra();
    effect_blend(SHOW_1, SHOW_2 | SHOW_SPRITES);
    effect_window_shape = WINDOW_WAVES_MIDDLING;
}

/*
 * @routine C2:F35D BattleGfxEffectImp
 * WHAT IT DOES: Effect $1F, for Imp: the figure that is struck stands before layer 1, whose animation is held back and
 * seen through the window. The sprites are added to layer 2.
 */
void BattleGfxEffectImp(void)
{
    layer_1_picture.held = true;
    effect_blend(SHOW_2, SHOW_SPRITES);
    layers_in_window(SHOW_1, WINDOW_CIRCLE);
    target_in_front();
}

/*
 * @routine C2:F351 BattleGfxEffectQuake
 * WHAT IT DOES: Effect $29, for Quake: as Imp, with a flat window and layer 1's animation running.
 */
void BattleGfxEffectQuake(void)
{
    BattleGfxEffectImp();
    effect_window_shape = WINDOW_FLAT;
    layer_1_picture.held = false;
}

/*
 * @routine C2:EFFE BattleGfxEffectHarvester
 * WHAT IT DOES: Effect $48, for Harvester and Scar Beam: the animation several times on each target, by how many they
 * are, 16 frames apart, over the figures whose feet are above line 96.
 */
void BattleGfxEffectHarvester(void)
{
    BattleGfxTrailShare(16);
    BattleGfxFiguresOver();
    BattleGfxFiguresAboveUnder(96);
}
