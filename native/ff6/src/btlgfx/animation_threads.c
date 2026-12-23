/* animation_threads.c: starting the slots an attack's animation is played in. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "system/state.h"

AnimSlot anim_slots[ANIM_SLOTS];
AnimSlot *anim_slot;
STATE_LINKS(anim_slots, loop_script);
STATE_LINKS(anim_slots, script);
STATE_LINKS(anim_slots, shown.return_script);
STATE_LINK(anim_slot);
u8 targets_loop_rounds;
u8 animation_target;

void animation_threads_start(void)
{
    anim_slot = &anim_slots[0];
    targets_loop_rounds = 0;
    animation_target = 0;
}

void anim_slot_take_script(AnimSlot *slot, const u8 *script)
{
    slot->speed = (u8)((script[0] >> 4) + 1);
    slot->script = script + 2;
}

/* What an animation is started with. */
typedef struct Start {
    SlotKind kind;
    const u8 *script;
    FrameSize size;
    u8 owner, target;
    u8 pause;                           /* frames the next one waits longer */
} Start;

/*
 * @routine C1:B2CD BattleGfxFillThread
 * @routine C1:B2A1 BattleGfxLookUpAnimation
 * @routine C1:B396 BattleGfxWipeThread
 * WHAT IT DOES: Wipes a slot and fills it in: its script, its pause, who acts and at whom, where it plays, which way it
 * looks, how large the target is. A place past the last slot only makes the next one wait.
 */
static void start_slot(u8 number, const Start *start, u8 *wait)
{
    u8 first_wait = *wait;
    AnimSlot *slot;
    FigurePlace place;

    *wait = (u8)(*wait + start->pause);
    if (number >= ANIM_SLOTS) {
        return;
    }
    slot = &anim_slots[number];
    *slot = (AnimSlot){
        .width = start->size.width, .height = start->size.height, .countdown = first_wait,
        .first_tile = SPRITE_TILES_ANIMATION, .owner = start->owner, .target = start->target,
        .priority = PRIORITY_OVER, .palette = PALETTE_ANIMATION, .picture_frames = 1
    };
    anim_slot_take_script(slot, start->script);

    place = BattleGfxPlaceAtStruck(start->target, start->owner, start->script, slot->height);
    slot->end_x = place.x;
    slot->end_y = place.y;
    slot->x = place.x;
    slot->y = place.y;
    place = BattleGfxPlaceAtStriker(start->owner, start->script, slot->height);
    slot->start_x = place.x;
    slot->start_y = place.y;

    slot->facing = figure_looks_right(BattleGfxWhoActs()) ? FACING_MIRRORED : 0;
    if (figure_is_enemy(start->target)) {
        slot->target_width = enemy_figures[enemy_of(start->target)].width;
        slot->target_height = enemy_figures[enemy_of(start->target)].height;
    } else {
        slot->target_width = 2;
        slot->target_height = 3;
    }
    slot->kind = start->kind;
}

/*
 * @routine C1:B1C1 BattleGfxStartScriptThread
 * @routine C1:B1BD BattleGfxStartScriptThreadFar
 * WHAT IT DOES: Starts a script given by its place among all scripts. It begins at once.
 */
void BattleGfxStartScriptThread(u8 slot, u16 script, u8 owner, u8 target)
{
    Start start = {
        .kind = SLOT_ORDINARY, .script = anim_scripts + script, .size = { 1, 1 }, .owner = owner, .target = target
    };
    u8 wait = 1;

    targets_struck = ALL_BATTLERS;
    targets_blocked = 0;
    animation_target = target;
    anim_slot = &anim_slots[slot];
    start_slot(slot, &start, &wait);
}

/*
 * @routine C1:B205 BattleGfxStartExtraThread
 * WHAT IT DOES: Starts an attack's extra animation.
 */
void BattleGfxStartExtraThread(u8 slot, u16 number, FrameSize size, u8 owner, u8 target, u8 *wait)
{
    enum { EFFECT_WIDE = 0x18, PAUSE = 8 };
    Start start = {
        .kind = SLOT_EXTRA_ONE, .script = anim_script_of(number), .size = size, .owner = owner, .target = target,
        .pause = PAUSE
    };
    bool wide = animation.screen_effect == EFFECT_WIDE && !animation.enemies_on_layers;

    targets_struck = ALL_BATTLERS;
    animation_target = target;
    start_slot((u8)(slot + (wide ? 6 : 1)), &start, wait);
}

/*
 * @routine C1:B23B BattleGfxStartAnimation
 * @routine C1:B277 BattleGfxStartAnimationThread
 * WHAT IT DOES: Starts an attack's animation on one target; two screen effects have it three times over.
 */
void BattleGfxStartAnimation(u8 slot, u16 number, FrameSize size, u8 target, u8 *wait)
{
    enum { ROUNDS_EACH = 8 };
    static const u8 COPIES[] = { 0, 4, 5 };
    Start start = {
        .kind = SLOT_ORDINARY, .script = anim_script_of(number), .size = size, .owner = animation_actor,
        .target = target, .pause = animation.target_pause
    };
    u8 effect = animation.screen_effect;
    u8 copies = effect == 2 || effect == 5 ? COUNT(COPIES) : 1;

    animation_target = target;
    anim_slot = &anim_slots[slot];
    for (u8 n = 0; n < copies; n++) {
        targets_loop_rounds += ROUNDS_EACH;
        start_slot((u8)(slot + COPIES[n]), &start, wait);
    }
}
