/* anim_battler_settings.c: battle animations: what the script sets for the battlers themselves. */
#include "btlgfx/btlgfx_anim_player.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_effects.h"
#include "btlgfx/btlgfx_party.h"

/* The parameter of the commands that show and hide. */
enum { FOR_ENEMY = 0x80, SHOW = 0x01 };

/* A priority as the scripts write it. */
static u8 script_priority(u8 parameter)
{
    return parameter >> 4 & 3;
}

/* Whether the parameter is meant for the side the figure is on. */
static bool command_is_for(u8 figure)
{
    return (anim_script[0] & FOR_ENEMY) != 0 ? figure_is_enemy(figure) : figure_is_member(figure);
}

/* Shows or hides a figure as the parameter says. */
static void show_or_hide(u8 figure)
{
    u8 *shown = figure_is_enemy(figure) ? &enemies_shown : &members_shown;
    u8 bit = (u8)(1u << (figure_is_enemy(figure) ? enemy_of(figure) : figure));

    if ((anim_script[0] & SHOW) != 0) {
        *shown |= bit;
    } else {
        *shown &= (u8)~bit;
    }
}

/*
 * @routine C1:E2D3 BattleGfxAnimShowTarget
 * WHAT IT DOES: Script command: shows or hides the slot's target.
 * HOW: Bit 0 of the parameter shows, bit 7 says that the command is for an enemy; it does nothing if the target is of
 * the other side.
 */
void BattleGfxAnimShowTarget(void)
{
    if (command_is_for(anim_slot->target)) {
        show_or_hide(anim_slot->target);
    }
}

/*
 * @routine C1:E33B BattleGfxAnimShowOwner
 * WHAT IT DOES: Script command: shows or hides the slot's owner, as C1:E2D3 does the target. For a party member the
 * state that takes him from the field goes along with it.
 */
void BattleGfxAnimShowOwner(void)
{
    u8 owner = anim_slot->owner;

    if (!command_is_for(owner)) {
        return;
    }
    show_or_hide(owner);
    if (!figure_is_member(owner)) {
        return;
    }
    if ((anim_script[0] & SHOW) != 0) {
        member_figures[owner].states &= ~STATE_HIDDEN;
    } else {
        member_figures[owner].states |= STATE_HIDDEN;
    }
}

/*
 * @routine C1:E5D8 BattleGfxAnimSetTargetPriority
 * WHAT IT DOES: Script command: sets before or behind which layers the slot's target is drawn.
 */
void BattleGfxAnimSetTargetPriority(void)
{
    u8 target = anim_slot->target;

    if (figure_is_enemy(target)) {
        enemy_figures[enemy_of(target)].priority = script_priority(anim_script[0]);
    } else if (figure_is_member(target)) {
        member_figures[target].priority = script_priority(anim_script[0]);
    }
}

/*
 * @routine C1:E603 BattleGfxAnimSetOwnerPriority
 * WHAT IT DOES: Script command: sets before or behind which layers the slot's owner, a party member, is drawn.
 */
void BattleGfxAnimSetOwnerPriority(void)
{
    BattleGfxSlotActingMember()->priority = script_priority(anim_script[0]);
}

/*
 * @routine C1:E71A BattleGfxAnimTurnTarget
 * WHAT IT DOES: Script command: turns an enemy that is the slot's target: bit 0 of the parameter to the other side, bit
 * 1 upside down. Does nothing to party members.
 * HOW: The turn he has besides is worked into the way he faces.
 */
void BattleGfxAnimTurnTarget(void)
{
    EnemyFigure *enemy;

    if (!figure_is_enemy(anim_slot->target)) {
        return;
    }
    enemy = &enemy_figures[enemy_of(anim_slot->target)];
    if ((anim_script[0] & 1) != 0) {
        enemy->faces_left = !enemy->faces_left;
    }
    if (enemy->mirror_now) {
        enemy->faces_left = !enemy->faces_left;
    }
    if ((anim_script[0] & 2) != 0) {
        enemy->upside_down = !enemy->upside_down;
    }
}

/*
 * @routine C1:E759 BattleGfxAnimSetAllPriorities
 * WHAT IT DOES: Script command: sets before or behind which layers all battlers are drawn.
 */
void BattleGfxAnimSetAllPriorities(void)
{
    u8 priority = script_priority(anim_script[0]);

    for (unsigned member = 0; member < MEMBERS; member++) {
        member_figures[member].priority = priority;
    }
    for (unsigned enemy = 0; enemy < MONSTERS; enemy++) {
        enemy_figures[enemy].priority = priority;
    }
}

/*
 * @routine C1:E77B BattleGfxClearTrail
 * WHAT IT DOES: Forgets the past places of a party member's trail.
 */
static void clear_trail(void)
{
    for (unsigned place = 0; place < TRAIL_PLACES; place++) {
        trail_sprites[place][0] = (Sprite){ .shown = false };
        trail_sprites[place][1] = (Sprite){ .shown = false };
    }
}

/*
 * @routine C1:E78C BattleGfxAnimSetTrail
 * WHAT IT DOES: Script command: lets the slot's owner, if a party member, leave a trail of his own images, or ends it.
 * HOW: Bit 7 of the parameter turns the trail on, the rest is the mask that says every how many frames an image is
 * kept. Turning it off clears the images.
 */
void BattleGfxAnimSetTrail(void)
{
    enum { TRAIL_ON = 0x80 };

    if (!figure_is_member(anim_slot->owner)) {
        return;
    }
    trail_member = anim_slot->owner;
    trail_frame_mask = anim_script[0] & (TRAIL_ON - 1);
    trail_on = (anim_script[0] & TRAIL_ON) != 0;
    if (!trail_on) {
        clear_trail();
    }
}

/*
 * @routine C1:E7AB BattleGfxAnimSetFastSteps
 * WHAT IT DOES: Script command: sets whether the slot's owner, a party member, goes through his poses twice as fast.
 */
void BattleGfxAnimSetFastSteps(void)
{
    BattleGfxSlotActingMember()->fast_steps = anim_script[0] != 0;
}

/*
 * @routine C1:E7C4 BattleGfxAnimSetPoseRow
 * WHAT IT DOES: Script command: asks for a row of poses for the slot's owner, a party member; 0 asks for none.
 */
void BattleGfxAnimSetPoseRow(void)
{
    BattleGfxSlotActingMember()->asked_pose_row = anim_script[0];
}
