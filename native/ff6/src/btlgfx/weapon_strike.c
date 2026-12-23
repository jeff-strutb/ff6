/* weapon_strike.c: the strike with a weapon: the swing at who strikes, the hit at who is struck, and the shield or
   weapon that stops it. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_enemies.h"
#include "btlgfx/btlgfx_party.h"

bool strike_left_hand;
bool second_weapon_records;
bool extra_sounds_on;
u8 animation_own_sound;

enum { TILE_WEAPON = 0x60, TILE_PARRY = 0x40 };         /* of the sprites' tiles: where a slot's pictures begin */

/*
 * @routine C1:BEB6 BattleGfxLoadParry
 * WHAT IT DOES: Loads the sound and the colours of what a blow is stopped with.
 */
static void load_parry(const Parry *parry)
{
    animation_own_sound = parry->sound;
    BattleGfxLoadUpperSpriteColours(parry->colours);
}

/* Wipes a slot and points it at an animation's script, seen by who strikes and who is struck. */
static void start_slot(AnimSlot *slot, u16 number, FrameSize size, u8 striker, u8 struck)
{
    const u8 *script = anim_script_of(number);
    FigurePlace start, end;

    *slot = (AnimSlot){ 0 };
    anim_slot_take_script(slot, script);
    slot->countdown = 1;
    slot->width = size.width;
    slot->height = size.height;
    slot->palette = PALETTE_ANIMATION;
    slot->picture_frames = 1;
    slot->owner = striker;
    slot->target = struck;
    start = BattleGfxPlaceAtStriker(striker, script, slot->height);
    slot->start_x = start.x;
    slot->start_y = start.y;
    end = BattleGfxPlaceAtStruck(struck, striker, script, slot->height);
    slot->end_x = end.x;
    slot->end_y = end.y;
}

/* Whether the figure that strikes looks to the right. */
static bool looks_right(u8 figure)
{
    if (figure_is_enemy(figure)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(figure)];

        return enemy->faces_left == enemy->mirror_now;
    }
    return member_figures[figure].facing_right;
}

/* The swing: an animation at who strikes. */
static AnimSlot *start_swing(u8 striker, u8 struck)
{
    enum { ENEMY_SWING = 0x62 };
    AnimSlot *slot = anim_slots_of(striker);
    u16 number = ENEMY_SWING;

    if (!figure_is_enemy(striker)) {
        number = weapon_animation.sprites[strike_left_hand != member_figures[striker].facing_right];
    }
    start_slot(slot, number, weapon_frame_size, striker, struck);
    slot->x = slot->start_x;
    slot->y = slot->start_y;
    slot->first_tile = TILE_WEAPON;
    slot->facing = looks_right(striker) ? FACING_MIRRORED : 0;
    slot->hand = strike_left_hand;
    slot->priority = figure_is_enemy(striker) ? 0 : PRIORITY_OVER;
    slot->kind = SLOT_ORDINARY;
    return slot;
}

/* Whether the hit is shown at all. A blow that reaches nobody has the sound of a miss instead. */
static bool hit_is_seen(u8 struck)
{
    enum { SOUND_MISS = 0x0D };

    if ((struck < MEMBERS && shown_act->blocks[struck] != 0) || shown_act->at.hit != 0) {
        return true;
    }
    animation_own_sound = SOUND_MISS;
    return false;
}

/* The hit: an animation at who is struck, on layer 1 if the weapon's picture goes there. When a member stops the blow
   it is the picture of the shield or the weapon he does it with, and the swing of an enemy is not shown. */
static void start_hit(AnimSlot *swing, u8 striker, u8 struck)
{
    enum { HIT_SLOT = 1, EFFECT_HIT_ECHOES = 1, EFFECT_SHINES_THROUGH = 0 };
    u8 blocker = struck < MEMBERS ? shown_act->blocks[struck] : 0;
    bool on_figure = weapon_animation.hit_on_figure;
    u8 first_tile = TILE_WEAPON;
    AnimSlot *slot;

    if (blocker != 0) {
        const Parry *parry = &parries[blocker - 1];

        load_parry(parry);
        if (figure_is_enemy(striker)) {
            swing->kind = SLOT_FREE;
        }
        weapon_animation.hit = parry->script;
        second_weapon_records = false;
        if (weapon_animation.effect == EFFECT_HIT_ECHOES) {
            weapon_animation.effect = EFFECT_SHINES_THROUGH;
        }
        first_tile = TILE_PARRY;
        on_figure = true;
    }
    slot = on_figure ? &anim_slots_of(struck)[HIT_SLOT] : &anim_slots[SLOT_LAYER_1];

    start_slot(slot, weapon_animation.hit, burst_frame_size, striker, struck);
    slot->x = slot->end_x;
    slot->y = slot->end_y;
    slot->on_layer_1 = !on_figure;
    slot->first_tile = first_tile;
    slot->facing = swing->facing;
    slot->priority = PRIORITY_OVER;
    if (figure_is_enemy(struck)) {
        slot->target_width = enemy_figures[enemy_of(struck)].width;
        slot->target_height = enemy_figures[enemy_of(struck)].height;
    } else {
        slot->target_width = 2;
        slot->target_height = 3;
        member_figures[struck].blocker = blocker;
    }
    slot->kind = hit_is_seen(struck) ? SLOT_ORDINARY : SLOT_FREE;
    anim_slot = slot;
}

/* The picture on layer 3 that goes with a hard blow. */
static void start_hard_blow(void)
{
    enum { ANIMATION_HARD_BLOW = 424 };
    AnimSlot *hit = anim_slot;

    BattleGfxStartScriptThread(SLOT_LAYER_3, anim_pictures[ANIMATION_HARD_BLOW].script, 0, 0);
    anim_slots[SLOT_LAYER_3].on_layer_3 = true;
    anim_slot = hit;
}

/* The figures take their places and the swing and the hit are started. */
static void start_strike(void)
{
    u8 striker, struck;

    animation_own_sound = weapon_animation.sound;
    BattleGfxKeepPlaces();
    BattleGfxStepInTheWay();
    striker = BattleGfxWhoActs();
    struck = BattleGfxWhoIsAimedAt();
    start_hit(start_swing(striker, struck), striker, struck);
    if (shown_act->at.hard_blow) {
        start_hard_blow();
    }
    BattleGfxOrderByDepth();
    draw_marked_enemies = true;
}

static void end_strike(bool special_attack)
{
    BattleGfxFiguresOver();
    battle_look.big_tiles_1 = false;
    battle_look.big_tiles_3 = false;
    animation_scroll_x = 0;
    animation_scroll_y = 0;
    effect_records_enemy = 1;
    effect_records_member = 1;
    if (special_attack) {
        BattleGfxMarkActorDone();
    }
    BattleGfxClearActorPose();
    second_weapon_records = false;
}

/* The row of weapon_animations for what an order shows: a weapon's number and 1, or a number of the original's others.
   The new weapons' rows are behind all of those. */
static u8 weapon_row(u16 shown)
{
    return (u8)(shown <= FIRST_NEW_ITEM ? shown : FIRST_NEW_WEAPON_ROW + shown - 1 - FIRST_NEW_ITEM);
}

/*
 * @routine C1:BECA BattleGfxStrike
 * WHAT IT DOES: Shows one strike of a figure at another, with the weapon and the hand of the order: the swing, the hit,
 * a shield or a weapon that stops it, and a figure that steps in the way.
 * HOW: The figures' places are kept and those who protect another are moved. If no member is hit though one has stepped
 * in the way, 32 frames pass before the figures go back. After a special attack the member who acts is only marked as
 * out at the end.
 */
Flow BattleGfxStrike(void)
{
    enum { START, READYING, SENDING, OPENING, SHOWN, CLEARING, PLAYING, WAITING, CLEARING_AGAIN };
    enum { WEAPON_TILES = 32, FRAMES_IN_THE_WAY = 32 };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        second_weapon_records = shown_act->at.special_attack;
        extra_sounds_on = shown_act->at.special_attack;
        BattleGfxKeepEnemyLooks();
        BattleGfxReadTargets();
        step->at = READYING;
        /* fall through */
    case READYING:
        if (BattleGfxReadyActor() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SENDING;
        /* fall through */
    case SENDING:
        if (BattleGfxSendTiles(TILES_SPRITES + SPRITE_TILES_ANIMATION, &shared_battle_tiles[SHARED_TILES_NUMBERS],
                               WEAPON_TILES) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (!second_weapon_records) {
            BattleGfxMarkActorDone();
        }
        strike_left_hand = (shown_order->number & SHOWN_SECOND) != 0;
        step->at = OPENING;
        /* fall through */
    case OPENING:
        if (BattleGfxOpenWeaponAnimation(weapon_row(shown_order->detail), second_weapon_records, BattleGfxWhoActs())
                == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        start_strike();
        step->at = SHOWN;
        /* fall through */
    case SHOWN:
        if (BattleGfxFrameStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxLoadLayer1AnimationColours(layer_1_animation_colours);
        step->at = CLEARING;
        /* fall through */
    case CLEARING:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        battle_look.big_tiles_1 = true;
        BattleGfxSetUpWeaponEffect();
        BattleGfxFiguresOver();
        BattleGfxTargetUnder();
        step->at = PLAYING;
        /* fall through */
    case PLAYING:
        if (BattleGfxPlayAnimation() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = WAITING;
        /* fall through */
    case WAITING:
        if ((shown_act->at.hit & ALL_MEMBERS) == 0 && (shown_act->at.bounced & ALL_MEMBERS) != 0
                && BattleGfxWaitFrames(FRAMES_IN_THE_WAY) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        BattleGfxPutPlacesBack();
        step->at = CLEARING_AGAIN;
        /* fall through */
    case CLEARING_AGAIN:
        if (BattleGfxClearEnemyLayer() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        end_strike(shown_act->at.special_attack);
    }
    return flow_done();
}
