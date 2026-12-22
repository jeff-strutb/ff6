/*
 * anim_slot_looks.c: how a slot's pictures are shown, and the pose a member is held in.
 *
 * Which way a member looks and which hand strikes say together from which side a blow is seen.
 */
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_party.h"

/*
 * @routine C1:F268 BattleGfxAnimSetPriority
 * WHAT IT DOES: Script command: sets the priority of the slot's sprites.
 */
void BattleGfxAnimSetPriority(void)
{
    anim_slot->priority = anim_script[0] >> 4 & 3;
}

/* What the two commands below have in common: the parameter's low bit, exchanged on the other side; bit 7 says behind
   in any case, bit 6 in front. */
static void set_behind(bool other_side)
{
    enum { ALWAYS_BEHIND = 0x80, ALWAYS_IN_FRONT = 0x40, BEHIND = 0x01 };
    u8 how = anim_script[0];

    if ((how & ALWAYS_BEHIND) != 0) {
        anim_slot->shown.behind = true;
    } else if ((how & ALWAYS_IN_FRONT) != 0) {
        anim_slot->shown.behind = false;
    } else {
        anim_slot->shown.behind = ((how & BEHIND) != 0) != other_side;
    }
}

/* Whether a member's side and the striking hand are not alike. */
static bool far_hand(u8 member)
{
    return member_figures[member].facing_right != (anim_slot->hand != 0);
}

/*
 * @routine C1:F28D BattleGfxAnimSetBehindByHand
 * WHAT IT DOES: Script command: puts the slot's pictures behind its owner or in front of him, by the way he looks and
 * the hand he strikes with. Nothing happens for an enemy.
 */
void BattleGfxAnimSetBehindByHand(void)
{
    if (anim_slot->owner < MEMBERS) {
        set_behind(far_hand(anim_slot->owner));
    }
}

/*
 * @routine C1:F32D BattleGfxAnimSetBehindByTargetSide
 * WHAT IT DOES: Script command: the same for the slot's target, by the way he looks alone.
 */
void BattleGfxAnimSetBehindByTargetSide(void)
{
    if (anim_slot->target < MEMBERS) {
        set_behind(member_figures[anim_slot->target].facing_right);
    }
}

/*
 * @routine C1:F322 BattleGfxAnimSetPicturesBehind
 * WHAT IT DOES: Script command: puts the slot's pictures behind the figure, for an odd parameter, or in front.
 */
void BattleGfxAnimSetPicturesBehind(void)
{
    anim_slot->shown.behind = (anim_script[0] & 1) != 0;
}

/*
 * @routine C1:F2C9 BattleGfxAnimTurnByTargetSide
 * WHAT IT DOES: Script command: turns the slot about by the way the target looks: the first parameter for one who looks
 * to the left, the second for one who looks to the right; its FACING_ bits are turned over. Nothing happens for an
 * enemy.
 */
void BattleGfxAnimTurnByTargetSide(void)
{
    if (anim_slot->target < MEMBERS) {
        anim_slot->facing ^= anim_script[member_figures[anim_slot->target].facing_right ? 1 : 0];
    }
    anim_script++;
}

/*
 * @routine C1:F2F4 BattleGfxAnimTurnPictures
 * WHAT IT DOES: Script command: turns the slot about: the FACING_ bits set in the parameter are turned over.
 */
void BattleGfxAnimTurnPictures(void)
{
    anim_slot->facing ^= anim_script[0];
}

/*
 * @routine C1:F304 BattleGfxAnimPictureByTargetSide
 * WHAT IT DOES: Script command: shows one of two pictures, by the way the target looks.
 * HOW: The parameters are the two pictures. The one chosen is shown in place of the byte the player reaches next, which
 * is the second of them. For an enemy none is chosen, and the player goes on with the second as a picture or a command.
 */
void BattleGfxAnimPictureByTargetSide(void)
{
    if (anim_slot->target < MEMBERS) {
        script_picture_forced = anim_script[member_figures[anim_slot->target].facing_right ? 1 : 0];
    }
}

/*
 * @routine C1:F360 BattleGfxAnimPoseMember
 * WHAT IT DOES: Holds a party member in a pose, by the way he looks and the hand that strikes, and has it shown at
 * once.
 * HOW: Two parameters: the first when side and hand are alike, the second when they are not. Nothing happens for an
 * enemy.
 */
static void pose_member(u8 figure)
{
    if (figure < MEMBERS) {
        member_figures[figure].forced_pose = anim_script[far_hand(figure) ? 1 : 0];
        pose_wanted_at_once = figure;
    }
    anim_script++;
}

/*
 * @routine C1:F352 BattleGfxAnimPoseTarget
 * WHAT IT DOES: Script command: holds the target in a pose.
 */
void BattleGfxAnimPoseTarget(void)
{
    pose_member(anim_slot->target);
}

/*
 * @routine C1:F35A BattleGfxAnimPoseOwner
 * WHAT IT DOES: Script command: holds the slot's owner in a pose.
 */
void BattleGfxAnimPoseOwner(void)
{
    pose_member(anim_slot->owner);
}

/*
 * @routine C1:F7C6 BattleGfxAnimSetPictureTime
 * WHAT IT DOES: Script command: sets how many frames each of the slot's pictures stays.
 */
void BattleGfxAnimSetPictureTime(void)
{
    anim_slot->speed = anim_script[0];
}

/*
 * @routine C1:FC4A BattleGfxAnimSetPictureBits
 * WHAT IT DOES: Script command: sets the palette of the slot's sprites; the parameter is twice its number.
 */
void BattleGfxAnimSetPictureBits(void)
{
    anim_slot->palette = anim_script[0] >> 1 & 7;
}

/*
 * @routine C1:FC53 BattleGfxAnimFaceAsTarget
 * WHAT IT DOES: Script command: mirrors the slot's pictures when the target looks to the right, and else shows them as
 * drawn.
 */
void BattleGfxAnimFaceAsTarget(void)
{
    bool right;

    if (figure_is_enemy(anim_slot->target)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(anim_slot->target)];

        right = enemy->faces_left == enemy->mirror_now;
    } else {
        right = member_figures[anim_slot->target & 3].facing_right;
    }
    anim_slot->facing = right ? FACING_MIRRORED : 0;
    anim_script--;
}
