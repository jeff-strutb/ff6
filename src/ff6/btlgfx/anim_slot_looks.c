/* Battle animations: how a slot's pictures are shown, and the pose a member is held in. */
#include "ff6.h"

/*
 * A slot belongs to one figure ($6A38) and is aimed at another ($6A39): 0 to 3 for the
 * party, the top bit set for an enemy. $7B10 tells for each member on which side he
 * stands, and $6F88 which hand strikes; the two together say which way a blow is seen.
 */
enum { ENEMY = 0x80, FIRST_ENEMY = 4 };

static u8 script_byte(u16 i)
{
    return rd8(rd24(anim_script_at) + i);
}

static void script_on(s16 bytes)
{
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + bytes));
}

/*
 * @routine C1:F268 BattleGfxAnimSetPriority
 * WHAT IT DOES: Script command: sets the priority of the slot's sprites.
 * HOW: Clears bits 4 and 5 of $6F86 and sets the parameter's bits.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetPriority(void)
{
    u16 slot = rd16(animation_slot);
    u8 layers = rd8(slot_layers + slot) & 0xCF;

    layers |= script_byte(0);
    wr8(slot_layers + slot, layers);
    return slot;
}

/* What the two commands that set $64E7 by a member's side have in common: the parameter's
   low bit, exchanged on the other side. */
static struct r_a16_x16 set_behind(u16 slot, u8 high, u32 side_at, bool with_hand)
{
    enum { AS_IT_IS = 0x80, IN_FRONT = 0x40 };
    u8 behind;

    wr8(display_scratch_1, script_byte(0) & 1);
    behind = script_byte(0);
    if ((behind & AS_IT_IS) == 0) {
        if ((behind & IN_FRONT) != 0) {
            behind = 0;
            high = 0;
        } else {
            behind = rd8(side_at);
            if (with_hand) {
                behind ^= rd8(slot_hand + slot);
            }
            behind &= 1;
            behind ^= rd8(display_scratch_1);
        }
    }
    wr8(slot_behind + slot, behind);
    return (struct r_a16_x16){ W(high, behind), slot };
}

/*
 * @routine C1:F28D BattleGfxAnimSetBehindByHand
 * WHAT IT DOES: Script command: puts the slot's pictures behind its owner or in front of
 * him, by the side he stands on and the hand he strikes with.
 * HOW: $64E7 not 0 means behind. The parameter's low bit is for side 0 and hand 0; it is
 * exchanged when just one of the two is 1. Bit 6 says in front in any case, bit 7 behind.
 * Nothing happens for an enemy.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the value set, or the enemy's number; the slot.
 */
struct r_a16_x16 BattleGfxAnimSetBehindByHand(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);
    u16 member = W(HI(acc), owner);

    if ((owner & ENEMY) != 0) {
        return (struct r_a16_x16){ member, slot };
    }
    return set_behind(slot, HI(acc), member_facing_right + member, true);
}

/*
 * @routine C1:F2C9 BattleGfxAnimTurnByTargetSide
 * WHAT IT DOES: Script command: mirrors the slot's pictures by the side the target stands on.
 * HOW: Two parameters, for side 0 and side 1; the bits set in it are turned over in
 * $6F87. Nothing happens for an enemy.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimTurnByTargetSide(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & ENEMY) == 0) {
        u8 side = rd8(member_facing_right + W(HI(acc), target)) & 1;
        u8 mirrored;

        wr8(display_scratch_1, script_byte(side));
        mirrored = rd8(slot_facing + slot);
        wr8(slot_facing + slot, mirrored ^ rd8(display_scratch_1));
    }
    script_on(1);
    return slot;
}

/*
 * @routine C1:F2F4 BattleGfxAnimTurnPictures
 * WHAT IT DOES: Script command: mirrors the slot's pictures.
 * HOW: The bits set in the parameter are turned over in $6F87.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimTurnPictures(void)
{
    u16 slot = rd16(animation_slot);
    u8 mirrored;

    wr8(display_scratch_1, script_byte(0));
    mirrored = rd8(slot_facing + slot);
    wr8(slot_facing + slot, mirrored ^ rd8(display_scratch_1));
    return slot;
}

/*
 * @routine C1:F304 BattleGfxAnimPictureByTargetSide
 * WHAT IT DOES: Script command: shows one of two pictures, by the side the target stands on.
 * HOW: Two parameters, for side 0 and side 1. The one chosen is left at $9B, where the
 * script's reader takes it as the picture in place of the byte it has reached, which is
 * the second parameter. For an enemy $9B stays 0, and the reader goes on with the second
 * parameter as a picture or a command.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimPictureByTargetSide(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    if ((target & ENEMY) == 0) {
        u8 side = rd8(member_facing_right + W(HI(acc), target)) & 1;

        wr8(script_picture_forced, script_byte(side));
    }
    return slot;
}

/*
 * @routine C1:F322 BattleGfxAnimSetPicturesBehind
 * WHAT IT DOES: Script command: puts the slot's pictures behind the figure or in front.
 * HOW: The parameter's low bit goes to $64E7; 1 is behind.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetPicturesBehind(void)
{
    u16 slot = rd16(animation_slot);

    wr8(slot_behind + slot, script_byte(0) & 1);
    return slot;
}

/*
 * @routine C1:F32D BattleGfxAnimSetBehindByTargetSide
 * WHAT IT DOES: Script command: puts the slot's pictures behind the target or in front of
 * him, by the side he stands on.
 * HOW: As the command that goes by the owner's side, but the hand does not count. Nothing
 * happens for an enemy.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the value set, or the enemy's number; the slot.
 */
struct r_a16_x16 BattleGfxAnimSetBehindByTargetSide(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u16 member = W(HI(acc), target);

    if ((target & ENEMY) != 0) {
        return (struct r_a16_x16){ member, slot };
    }
    return set_behind(slot, HI(acc), member_facing_right + member, false);
}

/*
 * @routine C1:F352 BattleGfxAnimPoseTarget
 * WHAT IT DOES: Script command: holds the target in a pose.
 * HOW: Picks the target and goes on as the command for the owner does.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimPoseTarget(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);

    BattleGfxAnimPoseMember(W(HI(acc), target), slot, (target & ENEMY) != 0);
    return slot;
}

/*
 * @routine C1:F35A BattleGfxAnimPoseOwner
 * WHAT IT DOES: Script command: holds the slot's owner in a pose.
 * HOW: Picks the owner and runs on.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimPoseOwner(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 owner = rd8(slot_owner + slot);

    BattleGfxAnimPoseMember(W(HI(acc), owner), slot, (owner & ENEMY) != 0);
    return slot;
}

/*
 * @routine C1:F360 BattleGfxAnimPoseMember
 * WHAT IT DOES: Holds a party member in a pose, by the side he stands on and the hand he
 * strikes with, and has his figure drawn anew.
 * HOW: Two parameters: the first when side and hand are alike, the second when they are
 * not. The pose goes to $61C1 of his record, the quarter of the tiles that must be sent to
 * $7BAD. Nothing happens for an enemy.
 * WAITS: no.
 * Entry: figure: his number, high byte 0; slot: the slot; enemy: whether the number has
 * its top bit set. Exit: nothing; X still holds the slot.
 */
void BattleGfxAnimPoseMember(u16 figure, u16 slot, bool enemy)
{
    if (!enemy) {
        u8 side;
        u8 member;
        u16 record;

        wr8(display_scratch_1, LO(figure));
        side = rd8(member_facing_right + figure);
        side ^= rd8(slot_hand + slot);
        wr8(display_scratch_2, script_byte(W(HI(figure), side & 1)));
        member = rd8(display_scratch_1) & 3;
        wr8(tile_quarter_asked, member);
        record = W(HI(figure), member << 5);
        wr8(member_forced_pose + record, rd8(display_scratch_2));
    }
    script_on(1);
}

/*
 * @routine C1:F7C6 BattleGfxAnimSetPictureTime
 * WHAT IT DOES: Script command: sets how many frames each of the slot's pictures stays.
 * HOW: The parameter goes to $6A34.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetPictureTime(void)
{
    u16 slot = rd16(animation_slot);

    wr8(slot_speed + slot, script_byte(0));
    return slot;
}

/*
 * @routine C1:FC4A BattleGfxAnimSetPictureBits
 * WHAT IT DOES: Script command: sets the bits that go with the priority into the
 * attributes of the slot's pictures.
 * HOW: The parameter goes to $74D5.
 * WAITS: no.
 * Entry: nothing. Exit: the slot.
 */
u16 BattleGfxAnimSetPictureBits(void)
{
    u16 slot = rd16(animation_slot);

    wr8(slot_picture_attributes + slot, script_byte(0));
    return slot;
}

/*
 * @routine C1:FC53 BattleGfxAnimFaceAsTarget
 * WHAT IT DOES: Script command: mirrors the slot's pictures, or not, by the way the target
 * looks.
 * HOW: Bit 6 of $6F87 is set when the target's side is 1; for an enemy that is his facing,
 * turned if he is mirrored, counted the other way round. The other bits are cleared. No
 * parameter, so the pointer goes back one.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the slot.
 */
u16 BattleGfxAnimFaceAsTarget(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 target = rd8(slot_target + slot);
    u8 side;

    if ((target & ENEMY) == 0) {
        side = rd8(member_facing_right + W(HI(acc), target));
    } else {
        u16 enemy = W(HI(acc), ((target & 0x0F) - FIRST_ENEMY) << 1);

        side = rd8(enemy_facing + enemy);
        side ^= rd8(enemy_mirror_now + enemy);
        side ^= 1;
    }
    wr8(slot_facing + slot, (side & 1) << 6);
    script_on(-1);
    return slot;
}
