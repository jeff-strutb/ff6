/* Battle animations: where a slot's picture is and the paths it moves along. */
#include "ff6.h"

/*
 * A slot has a place ($6A3A across, $6A3C down) and an offset from it ($74CE, $74D0);
 * the picture shows at their sum. Straight flights keep a direction at $74DB, the
 * distance gone at $74D9 and the whole distance at $74DC. A circle has 256 steps.
 */
enum { QUARTER_TURN = 0x40 };

/* The byte `at` places after the script command at work. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(anim_script_at) + at);
}

/* Adds to a word in memory. */
static void add_to(u32 place, u16 change)
{
    wr16(place, (u16)(rd16(place) + change));
}

/*
 * @routine C1:CB1A BattleGfxAnimShowDie
 * WHAT IT DOES: Script command: makes the slot show the face a thrown die came up with.
 * HOW: The parameter is the die, 0 to 2. Its face at $EBFB picks the number, at C1:CB12,
 * that is added to every picture of the script.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the parameter's place. Exit: nothing.
 */
void BattleGfxAnimShowDie(u16 acc, u16 arg)
{
    u8 die = script_byte(arg);
    u8 face = rd8(dice_faces + W(HI(acc), die));
    u8 picture = rd8(die_face_pictures + W(HI(acc), face));
    u16 slot = rd16(animation_slot);

    wr8(slot_picture_added + slot, picture);
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CB5E BattleGfxAnimCircleWide
 * WHAT IT DOES: Script command: moves the slot around a wide circle.
 * HOW: Radius $20; the angle comes from the frame counter at $0E, eight steps a frame.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimCircleWide(u16 acc)
{
    wr8(display_scratch_11, 0x20);
    return BattleGfxAnimAddCircle(W(HI(acc), rd8(battle_clock)));
}

/*
 * @routine C1:CBA9 BattleGfxAnimAlignBottoms
 * WHAT IT DOES: Script command: moves the slot down by half the height at $74D3, less the
 * height at $6A30.
 * HOW: Far call to the routine in the next bank; both heights are in tiles of 8 lines.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimAlignBottoms(u16 acc)
{
    return BattleGfxAlignBottoms(acc);
}

/*
 * @routine C1:CBAE BattleGfxAnimAlignTops
 * WHAT IT DOES: Script command: moves the slot as C1:CBA9 does, but up.
 * HOW: Far call to the routine in the next bank.
 * WAITS: no.
 * Entry: acc is passed on, high byte 0. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimAlignTops(u16 acc)
{
    return BattleGfxAlignTops(acc);
}

/*
 * @routine C1:CBD8 BattleGfxAnimClearOffset
 * WHAT IT DOES: Script command: puts the slot back on its place.
 * HOW: Far call to the routine that zeroes the slot's offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimClearOffset(void)
{
    BattleGfxClearSlotOffset();
}

/*
 * @routine C1:CBF2 BattleGfxAnimSwingAcross
 * WHAT IT DOES: Script command: swings the slot from side to side.
 * HOW: The offset across becomes the sine of the slot's angle; see C1:CC01 for the three
 * parameters.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot's new
 * angle.
 */
u16 BattleGfxAnimSwingAcross(u16 acc, u16 arg)
{
    u16 slot = BattleGfxAnimSwingValue(acc, arg);

    wr16(slot_offset_x + slot, rd16(display_scratch_10));
    BattleGfxAnimSwingAdvance(slot);
    return rd8(slot_wave_angle + slot);
}

/*
 * @routine C1:CC01 BattleGfxAnimSwingValue
 * WHAT IT DOES: Works out how far a swinging slot is from the middle.
 * HOW: The first parameter is the reach, the third is joined to the angle at $64E8 with
 * an OR ($80 gives only the negative half of the wave). The value is left in $22.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot.
 */
u16 BattleGfxAnimSwingValue(u16 acc, u16 arg)
{
    u16 slot;
    u8 angle;

    wr8(display_scratch_11, script_byte(arg));
    slot = rd16(animation_slot);
    angle = rd8(slot_wave_angle + slot);
    angle |= script_byte(3);
    BattleGfxAnimSine(W(HI(acc), angle));
    return rd16(animation_slot);
}

/*
 * @routine C1:CC17 BattleGfxAnimSwingDown
 * WHAT IT DOES: Script command: swings the slot up and down.
 * HOW: As C1:CBF2, for the offset down.
 * WAITS: no.
 * Entry: acc: high byte 0; arg: 1, the first parameter's place. Exit: the slot's new
 * angle.
 */
u16 BattleGfxAnimSwingDown(u16 acc, u16 arg)
{
    u16 slot = BattleGfxAnimSwingValue(acc, arg);

    wr16(slot_offset_y + slot, rd16(display_scratch_10));
    BattleGfxAnimSwingAdvance(slot);
    return rd8(slot_wave_angle + slot);
}

/*
 * @routine C1:CC24 BattleGfxAnimSwingAdvance
 * WHAT IT DOES: Turns a swinging slot's angle on and steps over the three parameters.
 * HOW: The second parameter is what the angle gains.
 * WAITS: no.
 * Entry: slot. Exit: nothing.
 */
void BattleGfxAnimSwingAdvance(u16 slot)
{
    u8 speed = script_byte(2);
    u8 angle;

    wr8(display_scratch_10, speed);
    angle = rd8(slot_wave_angle + slot);
    wr8(slot_wave_angle + slot, (u8)(angle + speed));
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 3));
}

/*
 * @routine C1:CCDC BattleGfxAnimBob
 * WHAT IT DOES: Script command: adds a wave to the slot's offset down.
 * HOW: The sine of four times the angle at $64E8, 24 high; the angle then gains one.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimBob(u16 acc)
{
    u16 slot;
    u8 angle;

    wr8(display_scratch_11, 0x18);
    slot = rd16(animation_slot);
    angle = (u8)(rd8(slot_wave_angle + slot) << 2);
    BattleGfxAnimSine(W(HI(acc), angle));
    slot = rd16(animation_slot);
    add_to(slot_offset_y + slot, rd16(display_scratch_10));
    inc8(slot_wave_angle + slot);
    return 0;
}

/*
 * @routine C1:CE26 BattleGfxAnimCircleSmall
 * WHAT IT DOES: Script command: moves the slot around a small circle, fast.
 * HOW: Radius $10; the angle comes from the frame counter at $0E, 32 steps a frame.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimCircleSmall(u16 acc)
{
    u8 turned;

    wr8(display_scratch_11, 0x10);
    turned = (u8)(rd8(battle_clock) << 2);
    return BattleGfxAnimAddCircle(W(HI(acc), turned));
}

/*
 * @routine C1:CE2E BattleGfxAnimAddCircle
 * WHAT IT DOES: Adds a point of a circle to the slot's offset.
 * HOW: The sine goes across, the cosine down; the radius is in $24.
 * WAITS: no.
 * Entry: eighth: the angle in eighths, in the low byte; high byte 0. Exit: 0.
 */
u16 BattleGfxAnimAddCircle(u16 eighth)
{
    u8 angle = (u8)(eighth << 3);
    u16 slot;

    BattleGfxAnimSine(W(HI(eighth), angle));
    slot = rd16(animation_slot);
    add_to(slot_offset_x + slot, rd16(display_scratch_10));
    BattleGfxAnimSine((u8)(angle + QUARTER_TURN));
    slot = rd16(animation_slot);
    add_to(slot_offset_y + slot, rd16(display_scratch_10));
    return 0;
}

/*
 * @routine C1:CEED BattleGfxAnimPlaceOnOwner
 * WHAT IT DOES: Script command: puts the slot on its owner, where he is drawn now.
 * HOW: Across it is his place, his leap and his other shift at $61D4, and eight more;
 * down it is his place and his leap. For slots of party members.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimPlaceOnOwner(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 slot = at.x;
    u16 owner = at.y;
    u16 place = rd16(member_x + owner);

    place = (u16)(place + rd16(member_leap_x + owner));
    place = (u16)(place + rd16(member_shift_x_b + owner));
    wr16(slot_x + slot, (u16)(place + 8));
    place = rd16(member_y + owner);
    wr16(slot_y + slot, (u16)(place + rd16(member_leap_y + owner)));
    return 0;
}

/*
 * @routine C1:CF12 BattleGfxAnimPlainPictures
 * WHAT IT DOES: Script command: shows the script's pictures as they are numbered.
 * HOW: Zeroes what the slot adds to each picture's number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimPlainPictures(void)
{
    wr8(slot_picture_added + rd16(animation_slot), 0);
}

/*
 * @routine C1:CF19 BattleGfxAnimFlyFromMark
 * WHAT IT DOES: Script command: prepares a flight from the marked place to the slot's
 * goal.
 * HOW: The mark at $6154 becomes the slot's start; start and goal go to $7D to $80 for
 * the routine that finds direction and distance. That one takes the script back a byte
 * for commands that begin again, which the step at the end makes good.
 * WAITS: no.
 * Entry: nothing. Exit: A as C1:F9FC leaves it.
 */
u16 BattleGfxAnimFlyFromMark(void)
{
    u16 slot = rd16(animation_slot);
    u8 from = rd8(anim_mark_across);
    u16 left;

    wr8(line_to, from);
    wr8(slot_start_x + slot, from);
    wr8(slot_start_x + 1 + slot, 0);
    from = rd8(anim_mark_down);
    wr8(line_to + 1, from);
    wr8(slot_start_y + slot, from);
    wr8(slot_start_y + 1 + slot, 0);
    wr8(line_from, rd8(slot_end_x + slot));
    wr8(line_from + 1, rd8(slot_end_y + slot));
    left = BattleGfxAnimKeepFlight().a;
    BattleGfxAnimSkipOne();
    return left;
}

/*
 * @routine C1:CF42 BattleGfxAnimMarkPlace
 * WHAT IT DOES: Script command: marks the place where the slot's picture is.
 * HOW: The low bytes of place and offset together go to $6154 and $6155.
 * WAITS: no.
 * Entry: nothing. Exit: the mark's line.
 */
u16 BattleGfxAnimMarkPlace(void)
{
    u16 slot = rd16(animation_slot);
    u16 across = rd16(slot_x + slot);
    u16 down;

    across = (u16)(across + rd16(slot_offset_x + slot));
    wr16(display_scratch_1, across);
    down = rd16(slot_y + slot);
    down = (u16)(down + rd16(slot_offset_y + slot));
    wr16(display_scratch_2, down);
    wr8(anim_mark_across, LO(across));
    wr8(anim_mark_down, LO(down));
    return LO(down);
}

/*
 * @routine C1:CFC9 BattleGfxAnimFollowSlotBefore
 * WHAT IT DOES: Script command: puts the slot where the one before it is.
 * HOW: Copies start, goal, facing, place and offset from 16 bytes back.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimFollowSlotBefore(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_start_x + slot, rd16(slot_84_kind + slot));
    wr16(slot_start_y + slot, rd16(previous_slot_start_y + slot));
    wr16(slot_end_x + slot, rd16(previous_slot_end_x + slot));
    wr16(slot_end_y + slot, rd16(previous_slot_end_y + slot));
    wr16(slot_facing + slot, rd16(previous_slot_facing + slot));
    wr16(slot_x + slot, rd16(previous_slot_x + slot));
    wr16(slot_y + slot, rd16(previous_slot_y + slot));
    wr16(slot_offset_x + slot, rd16(previous_slot_offset_x + slot));
    wr16(slot_offset_y + slot, rd16(previous_slot_offset_y + slot));
    return 0;
}

/*
 * @routine C1:D12B BattleGfxAnimAimBesideTarget
 * WHAT IT DOES: Script command: aims the slot beside the feet of its target and turns it
 * that way.
 * HOW: The goal is 24 pixels to the right of the target's middle, or to the left if the
 * slot's pictures are mirrored, and eight above its lower edge. For a party member the
 * shift is left out when the sum passes 255; as going left is done by adding $E8, it is
 * then left out nearly always. The direction is a little past the straight one, by $28,
 * and the turning speed at $60AF begins at 4.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 4, under the high byte C1:E7FB leaves.
 */
u16 BattleGfxAnimAimBesideTarget(u16 acc)
{
    enum { MIRRORED = 0x40, ENEMY = 0x80, TURN_SPEED = 4 };
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 slot = at.x;
    u8 beside = (rd8(slot_facing + slot) & MIRRORED) != 0 ? 0xE8 : 0x18;
    u8 target;
    u8 goal;
    u16 left;

    wr8(display_scratch_12, beside);
    target = rd8(slot_target + slot);
    if ((target & ENEMY) == 0) {
        u16 member = W(HI(acc), (target & 3) << 1);
        bool past = false;

        goal = add8(rd8(member_middle_x + member), beside, &past);
        if (past) {
            goal = rd8(member_middle_x + member);
        }
        wr8(slot_end_x + slot, goal);
        goal = rd8(member_feet_y + member);
    } else {
        u16 enemy = W(HI(acc), (target - 4) * 2);

        goal = rd8(enemy_middle_x + enemy);
        wr8(slot_end_x + slot, (u8)(goal + beside));
        goal = rd8(enemy_feet_y + enemy);
    }
    goal = (u8)(goal - 8);
    wr8(slot_end_y + slot, goal);
    left = BattleGfxAnimMeasureMemberToTarget(W(HI(acc), goal));
    slot = rd16(animation_slot);
    wr8(slot_direction + slot, (u8)(rd8(line_angle) + 0x28));
    wr8(anim_turn_speed, TURN_SPEED);
    wr8(anim_turn_count, 0);
    return W(HI(left), TURN_SPEED);
}

/*
 * @routine C1:D35E BattleGfxAnimWaveDownSmall
 * WHAT IT DOES: Script command: moves the slot up and down in a wave 32 high.
 * HOW: Goes on in C1:D364, whose parameter is the wave's speed.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the new angle.
 */
u16 BattleGfxAnimWaveDownSmall(u16 acc)
{
    return BattleGfxAnimWaveDown(W(HI(acc), 0x20));
}

/*
 * @routine C1:D362 BattleGfxAnimWaveDownLarge
 * WHAT IT DOES: Script command: moves the slot up and down in a wave 80 high.
 * HOW: Goes on in C1:D364, whose parameter is the wave's speed.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the new angle.
 */
u16 BattleGfxAnimWaveDownLarge(u16 acc)
{
    return BattleGfxAnimWaveDown(W(HI(acc), 0x50));
}

/*
 * @routine C1:D364 BattleGfxAnimWaveDown
 * WHAT IT DOES: Makes the slot's offset down the sine of the angle at $64E9 and turns
 * that on.
 * HOW: The script's parameter is what the angle gains.
 * WAITS: no.
 * Entry: height: the wave's reach in the low byte; high byte 0. Exit: the new angle.
 */
u16 BattleGfxAnimWaveDown(u16 height)
{
    u16 slot;
    u8 angle;

    wr8(display_scratch_11, LO(height));
    slot = rd16(animation_slot);
    BattleGfxAnimSine(W(HI(height), rd8(slot_wave_angle_b + slot)));
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_10));
    angle = rd8(slot_wave_angle_b + slot);
    angle = (u8)(angle + script_byte(1));
    wr8(slot_wave_angle_b + slot, angle);
    BattleGfxAnimSkipOne();
    return angle;
}

/*
 * @routine C1:D3AC BattleGfxAnimScatterAround
 * WHAT IT DOES: Script command: sends the slot off forward in a direction that is a
 * little random.
 * HOW: The direction is $7C, or $FC with the second parameter added if $6F87 is not 0,
 * then 0 to 7 at random and the first parameter. If the random part carries the sum past
 * 255, that adds one more. The turning speed at $60AF begins at 8.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimScatterAround(u16 acc)
{
    enum { TURN_SPEED = 8 };
    u16 slot = rd16(animation_slot);
    u8 spread;
    u8 direction = 0x7C;
    bool carry = false;

    wr8(anim_turn_speed, TURN_SPEED);
    wr8(anim_turn_count, 0);
    spread = BattleGfxRandom(W(HI(acc), TURN_SPEED)) & 7;
    wr8(display_scratch_10, spread);
    if (rd8(slot_facing + slot) != 0) {
        direction = (u8)(0xFC + script_byte(2));
    }
    direction = add8(direction, spread, &carry);
    direction = add8(direction, script_byte(1), &carry);
    wr8(slot_direction + slot, direction);
    wr16(anim_script_at, (u16)(rd16(anim_script_at) + 2));
}

/*
 * @routine C1:D3E1 BattleGfxAnimSetPlace
 * WHAT IT DOES: Script command: puts the slot at a fixed place on the screen.
 * HOW: Two parameters, across and down.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimSetPlace(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_x + slot, LO(rd16(rd24(anim_script_at) + 1)));
    wr16(slot_y + slot, LO(rd16(rd24(anim_script_at) + 2)));
    inc16(anim_script_at);
    inc16(anim_script_at);
    return 0;
}

/*
 * @routine C1:D54B BattleGfxAnimSetCircleDepth
 * WHAT IT DOES: Script command: tells for a slot that goes round in a circle whether it is
 * on the near or the far side.
 * HOW: Bit 0 of $64E7 is set while the angle at $74D8 is $40 to $BF, the second and third
 * quarters of the circle, and clear for the rest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimSetCircleDepth(void)
{
    u16 slot = rd16(animation_slot);
    u8 angle = (u8)(rd8(slot_orbit_angle + slot) + QUARTER_TURN);

    if ((angle & 0x80) == 0) {
        wr8(slot_behind + slot, rd8(slot_behind + slot) & 0xFE);
    } else {
        wr8(slot_behind + slot, rd8(slot_behind + slot) | 0x01);
    }
}

/*
 * @routine C1:D62B BattleGfxAnimStandOnOwner
 * WHAT IT DOES: Script command: moves the slot so that it stands on its owner, and shows
 * him behind it, everybody else in front.
 * HOW: Down it gains eight times what the size at $616C lacks to 16, less 44, or less 52
 * if it lacks nothing. All battlers get the usual priority, then the owner his; the last
 * write takes that back for a party member.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: $30.
 */
u16 BattleGfxAnimStandOnOwner(u16 acc)
{
    enum { IN_FRONT = 0x30 };
    u8 lacking;
    u16 lift = 0x2C;
    u16 lower;
    u16 slot;
    u16 place;
    u16 left;
    u8 owner;

    wr16(display_scratch_11, lift);
    lacking = (u8)(0x10 - rd8(shown_picture_height));
    if (lacking == 0) {
        lift = 0x34;
        wr16(display_scratch_11, lift);
    }
    lower = (u16)(W(HI(acc), lacking) << 3);
    wr16(display_scratch_10, lower);
    slot = rd16(animation_slot);
    place = rd16(slot_y + slot);
    wr16(slot_y + slot, (u16)(place + lower - lift));

    left = BattleGfxFiguresOver();
    slot = rd16(animation_slot);
    BattleGfxFiguresFromUnder(W(HI(left), rd8(slot_owner + slot)));
    slot = rd16(animation_slot);
    owner = rd8(slot_owner + slot);
    wr8(member_priority + W(HI(left), owner << 5), IN_FRONT);
    return W(HI(left), IN_FRONT);
}

/*
 * @routine C1:D68B BattleGfxAnimClearAngles
 * WHAT IT DOES: Script command: zeroes the slot's two wave angles.
 * HOW: $64E8 and $64E9.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimClearAngles(void)
{
    u16 slot = rd16(animation_slot);

    wr8(slot_wave_angle + slot, 0);
    wr8(slot_wave_angle_b + slot, 0);
}

/*
 * @routine C1:D695 BattleGfxAnimWindowOnSlot
 * WHAT IT DOES: Script command: puts the middle of the round window on the slot's
 * picture.
 * HOW: The low bytes of place and offset together go to $9614 and $9615.
 * WAITS: no.
 * Entry: nothing. Exit: the middle's line.
 */
u16 BattleGfxAnimWindowOnSlot(void)
{
    u16 slot = rd16(animation_slot);
    u16 across = rd16(slot_x + slot);
    u16 down;

    across = (u16)(across + rd16(slot_offset_x + slot));
    wr16(display_scratch_10, across);
    down = rd16(slot_y + slot);
    down = (u16)(down + rd16(slot_offset_y + slot));
    wr16(display_scratch_11, down);
    wr8(round_window_across, LO(across));
    wr8(round_window_down, LO(down));
    return LO(down);
}

/*
 * @routine C1:D724 BattleGfxAnimSpiralAtRandom
 * WHAT IT DOES: Script command: begins a spiral at a random angle.
 * HOW: The angle at $74D8 is a random byte, the radius at $74D9 is 0.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimSpiralAtRandom(u16 acc)
{
    u8 angle = BattleGfxRandom(acc);
    u16 slot = rd16(animation_slot);

    wr8(slot_orbit_angle + slot, angle);
    wr8(slot_distance_gone + slot, 0);
}

/*
 * @routine C1:D731 BattleGfxAnimSpiralAtZero
 * WHAT IT DOES: Script command: begins a spiral at angle 0.
 * HOW: Zeroes the angle at $74D8 and the radius at $74D9.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimSpiralAtZero(void)
{
    u16 slot = rd16(animation_slot);

    wr8(slot_orbit_angle + slot, 0);
    wr8(slot_distance_gone + slot, 0);
}

/*
 * @routine C1:D73B BattleGfxAnimPlaceOnGoal
 * WHAT IT DOES: Script command: puts the slot at its goal.
 * HOW: Copies $6F82 and $6F84 to the place.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimPlaceOnGoal(void)
{
    u16 slot = rd16(animation_slot);

    wr16(slot_x + slot, rd16(slot_end_x + slot));
    wr16(slot_y + slot, rd16(slot_end_y + slot));
    return 0;
}

/*
 * @routine C1:D750 BattleGfxAnimFollowFirstSlot
 * WHAT IT DOES: Script command: puts the slot where the first of its group is.
 * HOW: A group is eight slots, $80 bytes. Place and offset are copied.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimFollowFirstSlot(void)
{
    u16 slot = rd16(animation_slot);
    u16 first = slot & 0xFF80;

    wr16(slot_x + slot, rd16(slot_x + first));
    wr16(slot_y + slot, rd16(slot_y + first));
    wr16(slot_offset_x + slot, rd16(slot_offset_x + first));
    wr16(slot_offset_y + slot, rd16(slot_offset_y + first));
    return 0;
}

/*
 * @routine C1:D776 BattleGfxAnimScatterForward
 * WHAT IT DOES: Script command: sends the slot off forward in a direction that is a
 * little random.
 * HOW: The direction is $7C, or $FC if $6F87 is not 0, and 0 to 7 at random. The turning
 * speed at $60AF begins at 8.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimScatterForward(u16 acc)
{
    enum { TURN_SPEED = 8 };
    u16 slot = rd16(animation_slot);
    u8 spread;
    u8 direction;

    wr8(anim_turn_speed, TURN_SPEED);
    wr8(anim_turn_count, 0);
    spread = BattleGfxRandom(W(HI(acc), TURN_SPEED)) & 7;
    wr8(display_scratch_10, spread);
    direction = rd8(slot_facing + slot) != 0 ? 0xFC : 0x7C;
    wr8(slot_direction + slot, (u8)(direction + spread));
}

/*
 * @routine C1:D7C1 BattleGfxAnimLeapToEnd
 * WHAT IT DOES: Script command: takes a leaping battler straight to the end of his leap.
 * HOW: Goes on in steps of eight to the last one short of the whole distance, then places
 * battler and slot there.
 * WAITS: no.
 * Entry: nothing. Exit: A as C1:E92C leaves it.
 */
u16 BattleGfxAnimLeapToEnd(void)
{
    enum { STEP = 8 };
    u16 slot = rd16(animation_slot);
    u16 gone = rd16(slot_distance_gone + slot);

    do {
        gone = (u16)(gone + STEP);
    } while (gone < rd16(slot_distance + slot));
    wr16(slot_distance_gone + slot, (u16)(gone - STEP));
    return BattleGfxAnimMemberOnArc(slot).a;
}

/*
 * @routine C1:D7E0 BattleGfxAnimSpiral
 * WHAT IT DOES: Script command: a frame of the slot going round in a widening circle.
 * HOW: The angle at $74D8 goes back by four each frame; the radius at $74D9 grows by two
 * and stops below $30.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the radius two further on, kept or not.
 */
u16 BattleGfxAnimSpiral(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 radius;

    wr8(display_scratch_11, rd8(slot_distance_gone + slot));
    BattleGfxAnimSine(W(HI(acc), rd8(slot_orbit_angle + slot)));
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_10));
    BattleGfxAnimSine((u8)(rd8(slot_orbit_angle + slot) + QUARTER_TURN));
    slot = rd16(animation_slot);
    wr16(slot_offset_x + slot, rd16(display_scratch_10));
    wr8(slot_orbit_angle + slot, (u8)(rd8(slot_orbit_angle + slot) - 4));
    radius = (u8)(rd8(slot_distance_gone + slot) + 2);
    if (radius < 0x30) {
        wr8(slot_distance_gone + slot, radius);
    }
    return radius;
}

/*
 * @routine C1:D828 BattleGfxAnimSlantedOrbit
 * WHAT IT DOES: Script command: a frame of the slot going round in a slanted oval.
 * HOW: Both ways it swings $30 far. Down it goes by the angle at $74D8 with the bits of
 * $74D9 turned over, across by the angle an eighth of a turn on. The angle goes back by
 * four each frame.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the new angle.
 */
u16 BattleGfxAnimSlantedOrbit(u16 acc)
{
    u16 slot = rd16(animation_slot);
    u8 angle;

    wr8(display_scratch_11, 0x30);
    angle = rd8(slot_orbit_angle + slot);
    angle ^= rd8(slot_distance_gone + slot);
    BattleGfxAnimSine(W(HI(acc), angle));
    slot = rd16(animation_slot);
    wr16(slot_offset_y + slot, rd16(display_scratch_10));
    BattleGfxAnimSine((u8)(rd8(slot_orbit_angle + slot) + 0x20));
    slot = rd16(animation_slot);
    wr16(slot_offset_x + slot, rd16(display_scratch_10));
    angle = (u8)(rd8(slot_orbit_angle + slot) - 4);
    wr8(slot_orbit_angle + slot, angle);
    return angle;
}

/*
 * @routine C1:D865 BattleGfxAnimSine
 * WHAT IT DOES: Puts the sine of an angle, times the reach at $24, into $22 as a signed
 * word.
 * HOW: Widens the byte that C1:6B96 works out.
 * WAITS: no.
 * Entry: angle: 256 to the circle, high byte 0. Exit: nothing.
 */
void BattleGfxAnimSine(u16 angle)
{
    struct r_a8_n sine = BattleGfxSineTimesByte(angle);

    wr8(display_scratch_10, sine.a);
    wr8(display_scratch_10 + 1, sine.n ? 0xFF : 0);
}

/*
 * @routine C1:D8E8 BattleGfxAnimOffsetFromFlight
 * WHAT IT DOES: Script command: works the slot's offset out from its direction and the
 * distance it has gone.
 * HOW: Goes to C1:FA1C with the slot.
 * WAITS: no.
 * Entry: nothing. Exit: A as that routine leaves it.
 */
u16 BattleGfxAnimOffsetFromFlight(void)
{
    return BattleGfxAnimPlaceOnFlight(rd16(animation_slot)).a;
}

/*
 * @routine C1:D8EF BattleGfxAnimSetSwirlMiddle
 * WHAT IT DOES: Script command: makes the slot's offset the middle of the swirl.
 * HOW: Across to $5F9E, down to $5F8E.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 BattleGfxAnimSetSwirlMiddle(void)
{
    u16 slot = rd16(animation_slot);

    wr16(swirl_middle_across, rd16(slot_offset_x + slot));
    wr16(swirl_middle_down, rd16(slot_offset_y + slot));
    return 0;
}

/*
 * @routine C1:D904 BattleGfxAnimStartSwirl
 * WHAT IT DOES: Script command: prepares the swirl, in which picture and lines turn
 * together.
 * HOW: Zeroes its 64 bytes at $5F6D and starts the angle down at 0 and the one across at
 * $10. A wave table is made at $44F5 and the lines' shifts at $63B0 are zeroed. A random
 * number is drawn and not used.
 * WAITS: no.
 * Entry: nothing. Exit: A as C1:E5C7 leaves it.
 */
u16 BattleGfxAnimStartSwirl(void)
{
    for (u16 i = 0; i != 0x40; i++) {
        wr8(swing_angle_across + i, 0);
    }
    (void)BattleGfxRandom(0);
    wr8(swing_angle_across, 0);
    wr8(swing_angle_down, 0x10);
    wr8(display_scratch_11, 8);
    wr8(display_scratch_6, 8);
    wr16(display_scratch_7, 0x0100);
    BattleGfxMakeWaveInPairs(0, PTR(line_effect_table));
    return BattleGfxAnimClearLayerAWave();
}

/*
 * @routine C1:D935 BattleGfxAnimStartWeaponInHand
 * WHAT IT DOES: Script command: takes over the owner's leap as the slot's offset and sets
 * the slot's place afresh.
 * HOW: Across the place is $0480, or $0400 if the owner's flag at $7B10 is set; down it
 * is four times $74D2, and eight.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: the place down.
 */
u16 BattleGfxAnimStartWeaponInHand(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 slot = at.x;
    u8 owner;
    u8 down;

    wr16(slot_offset_x + slot, rd16(member_leap_x + at.y));
    wr16(slot_offset_y + slot, rd16(member_leap_y + at.y));
    owner = rd8(slot_owner + slot);
    wr8(slot_x + slot, rd8(member_facing_right + owner) != 0 ? 0 : 0x80);
    wr8(slot_x + 1 + slot, 4);
    down = (u8)((rd8(slot_target_size + slot) << 2) + 8);
    wr8(slot_y + slot, down);
    return down;
}

/*
 * @routine C1:D96B BattleGfxAnimRandomOrbit
 * WHAT IT DOES: Script command: begins an orbit at a random angle, slanted at random.
 * HOW: Two random bytes, for $74D8 and $74D9.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: nothing.
 */
void BattleGfxAnimRandomOrbit(u16 acc)
{
    u8 value = BattleGfxRandom(acc);
    u16 slot = rd16(animation_slot);

    wr8(slot_orbit_angle + slot, value);
    value = BattleGfxRandom(W(HI(acc), value));
    slot = rd16(animation_slot);
    wr8(slot_distance_gone + slot, value);
}

/*
 * @routine C1:D9A6 BattleGfxAnimEndLeap
 * WHAT IT DOES: Script command: puts the slot's owner back on his place, and the slot too.
 * HOW: Zeroes his leap at $61C5 and $61C7 and the slot's offset.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimEndLeap(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);

    wr16(member_leap_x + at.y, 0);
    wr16(member_leap_y + at.y, 0);
    wr16(slot_offset_x + at.x, 0);
    wr16(slot_offset_y + at.x, 0);
    return 0;
}

/*
 * @routine C1:D9BB BattleGfxAnimAimAtOwnerPlace
 * WHAT IT DOES: Script command: makes the owner's own place the slot's goal, for the leap
 * back.
 * HOW: Across it is his place and the shift at $61D4, down his place alone.
 * WAITS: no.
 * Entry: acc: high byte 0. Exit: 0.
 */
u16 BattleGfxAnimAimAtOwnerPlace(u16 acc)
{
    struct r_x16_y16 at = BattleGfxAnimFindOwnerRecord(acc);
    u16 place = rd16(member_x + at.y);

    wr16(slot_end_x + at.x, (u16)(place + rd16(member_shift_x_b + at.y)));
    wr16(slot_end_y + at.x, rd16(member_y + at.y));
    return 0;
}
