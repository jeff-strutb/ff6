/* animation_open.c: getting an animation ready: its record, tiles, maps, sprites and colours. */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_windows.h"
#include "system/state.h"

AnimationRecord animation;
WeaponAnimation weapon_animation;
FrameSize sprite_frame_size, layer_1_frame_size, layer_3_frame_size, actor_frame_size;
FrameSize weapon_frame_size, burst_frame_size;
u8 animation_tiles_kept;
u8 layer_1_animation_colours;
LayerPicture layer_1_picture, layer_3_picture;
STATE_LINK(layer_1_picture.map);
STATE_LINK(layer_3_picture.map);
bool drawing_order_held;

/* What this part keeps, as at a battle's start. */
void BattleGfxAnimPlayerStart(void)
{
    animation = (AnimationRecord){ 0 };
    weapon_animation = (WeaponAnimation){ 0 };
    sprite_frame_size = (FrameSize){ 0, 0 };
    layer_1_frame_size = (FrameSize){ 0, 0 };
    layer_3_frame_size = (FrameSize){ 0, 0 };
    actor_frame_size = (FrameSize){ 0, 0 };
    weapon_frame_size = (FrameSize){ 0, 0 };
    burst_frame_size = (FrameSize){ 0, 0 };
    animation_tiles_kept = 0;
    layer_1_animation_colours = 0;
    layer_1_picture = (LayerPicture){ 0 };
    layer_3_picture = (LayerPicture){ 0 };
    animation_scroll_x = 0;
    animation_scroll_y = 0;
    drawing_order_held = false;

    BattleGfxClearFrameLists();
    BattleGfxClearLayer1Maps();
    BattleGfxClearLayer3Maps();
    BattleGfxClearAnimationThreads();
    animation_threads_start();
    animation_player_start();
    summon_pictures_start();
}

/*
 * @routine C1:9C9B BattleGfxClearAnimationThreads
 * WHAT IT DOES: Wipes all animation slots.
 */
void BattleGfxClearAnimationThreads(void)
{
    for (u8 n = 0; n < ANIM_SLOTS; n++) {
        anim_slots[n] = (AnimSlot){ 0 };
    }
}

/*
 * @routine C1:9E37 BattleGfxFindLayer1Middle
 * @routine C1:9E7D BattleGfxFindLayer3Middle
 * WHAT IT DOES: Works out which point of a layer's frames belongs on the target: the frame's middle. Mirrored, the
 * frame ends at the map's right edge.
 */
static void find_middle(LayerPicture *picture, FrameSize size, bool mirrored)
{
    picture->middle_x = (s16)(size.width * 8);
    if (mirrored) {
        picture->middle_x = (s16)(256 - picture->middle_x);
    }
    picture->middle_y = (s16)(size.height * 8);
}

/* Animations that are shown the way the target looks, in the tiles of the sprites. */
static bool layer_1_by_target(void)
{
    u16 number = animation.layer_1;

    return animation.layer_1_starts && (number == 0x225 || number == 0x3C || number == 0x216 || number == 0x3B);
}

/*
 * @routine C1:9CB0 BattleGfxOpenAnimation
 * @routine C1:A188 BattleGfxReadAnimationHeader
 * WHAT IT DOES: Gets the animation of a spell, skill or item ready to run.
 */
Flow BattleGfxOpenAnimation(u16 record)
{
    enum { START, SPRITE_TILES, SPRITES, MESSAGE, LAYER_1_TILES, LAYER_1_MAPS, LAYER_3_TILES, LAYER_3_MAPS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    switch (step->at) {
    case START:
        animation = animation_records[record];
        animation_own_sound = animation.sound;
        BattleGfxClearAnimationThreads();
        step->at = SPRITE_TILES;
        // fall through
    case SPRITE_TILES:
        if (animation.sprites != ANIMATION_NONE && animation_tiles_kept == 0
            && summon_send_sprites() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = SPRITES;
        // fall through
    case SPRITES:
        if (animation.sprites != ANIMATION_NONE) {
            sprite_frame_size = anim_pictures[animation.sprites].size;
            BattleGfxListOwnFrames(&anim_pictures[animation.sprites]);
            summon_list_frames();
        }
        step->at = MESSAGE;
        // fall through
    case MESSAGE:
        if (BattleGfxCloseMessageLine() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_1_TILES;
        // fall through
    case LAYER_1_TILES:
        if (animation.layer_1 != ANIMATION_NONE && animation_tiles_kept == 0
            && summon_send_layer_1() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_1_MAPS;
        // fall through
    case LAYER_1_MAPS:
        if (animation.layer_1 != ANIMATION_NONE) {
            const AnimPictures *pictures = &anim_pictures[animation.layer_1];
            bool by_target = layer_1_by_target();
            bool mirrored = by_target ? BattleGfxFaceMapsByTarget() : BattleGfxFaceMapsByActor();

            layer_1_frame_size = pictures->size;
            BattleGfxMakeLayer1Maps(pictures, mirrored, by_target);
            find_middle(&layer_1_picture, pictures->size, mirrored);
        }
        step->at = LAYER_3_TILES;
        // fall through
    case LAYER_3_TILES:
        if (animation.layer_3 != ANIMATION_NONE && animation_tiles_kept == 0
            && summon_send_layer_3() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = LAYER_3_MAPS;
        // fall through
    case LAYER_3_MAPS:
        if (animation.layer_3 != ANIMATION_NONE) {
            const AnimPictures *pictures = &anim_pictures[animation.layer_3];
            bool mirrored = BattleGfxFaceMapsByActor();

            layer_3_frame_size = pictures->size;
            BattleGfxMakeLayer3Maps(pictures, mirrored);
            summon_make_layer_3();
            find_middle(&layer_3_picture, pictures->size, mirrored);
        }
    }
    if (animation.extra != ANIMATION_NONE) {
        actor_frame_size = anim_pictures[animation.extra].size;
    }
    BattleGfxListSpellFrames();
    BattleGfxLoadSpriteAnimationColours(animation.sprite_colours);
    layer_1_animation_colours = animation.layer_1_colours;
    BattleGfxLoadLayer3AnimationColours(animation.layer_3_colours);
    summon_layer_3_colours();
    BattleGfxListBlockers();
    return flow_done();
}

/*
 * @routine C1:9D92 BattleGfxOpenWeaponAnimation
 * WHAT IT DOES: Gets the animation of an attack with a weapon ready to run.
 * HOW: The weapon is seen from the one side or the other by the hand it is in and the way the striker looks.
 */
Flow BattleGfxOpenWeaponAnimation(u8 row, bool second, u8 actor)
{
    enum { START, WEAPON_TILES, WEAPON, HIT_TILES };
    struct { u16 swing; } *k;
    FlowStep *step = FLOW_ENTER(k);
    const AnimPictures *hit;
    bool mirrored;

    switch (step->at) {
    case START:
        weapon_animation = second ? weapon_animations_second[row] : weapon_animations[row];
        k->swing = weapon_animation.sprites[strike_left_hand != figure_looks_right(actor)];
        weapon_frame_size = anim_pictures[k->swing].size;
        step->at = WEAPON_TILES;
        // fall through
    case WEAPON_TILES:
        if (BattleGfxSendWeaponTiles(&anim_pictures[k->swing]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = WEAPON;
        // fall through
    case WEAPON:
        BattleGfxListOwnFrames(&anim_pictures[k->swing]);
        burst_frame_size = anim_pictures[weapon_animation.hit].size;
        layer_1_frame_size = burst_frame_size;
        step->at = HIT_TILES;
        // fall through
    case HIT_TILES:
        if (BattleGfxSendLayer1Tiles(&anim_pictures[weapon_animation.hit]) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
    }
    hit = &anim_pictures[weapon_animation.hit];
    mirrored = BattleGfxFaceMapsByActor();
    BattleGfxMakeLayer1Maps(hit, mirrored, false);
    find_middle(&layer_1_picture, hit->size, mirrored);

    BattleGfxLoadSpriteAnimationColours(weapon_animation.sprite_colours);
    layer_1_animation_colours = weapon_animation.layer_colours;
    BattleGfxListWeaponFrames();
    BattleGfxListBlockers();
    return flow_done();
}

/*
 * @routine C1:A76E BattleGfxListBlockers
 * WHAT IT DOES: Finds the members who ward the act off with something that is to be seen: nobody while the animation is
 * the actor's own.
 */
void BattleGfxListBlockers(void)
{
    targets_blocked = 0;
    for (u8 member = 0; member < MEMBERS && !animation_on_actor; member++) {
        if (shown_act->blocks[member] != 0) {
            targets_blocked |= (BattlerSet)(1 << member);
        }
    }
}
