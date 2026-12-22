/*
 * anim_slot_paths.c: where a slot's picture is and the paths it moves along.
 *
 * A slot has a place and an offset from it; the picture shows at their sum. The commands here are those behind 0x80:
 * they begin with the script on the byte that picked them, so their first parameter is anim_script[1]. The sines are
 * given a size and reach half as far each way.
 */
#include "btlgfx/btlgfx_acts.h"
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"
#include "btlgfx/btlgfx_party.h"
#include "data/btlgfx_anim_slots_tables.h"

static void add_offset(s16 across, s16 down)
{
    anim_slot->offset_x = (s16)(anim_slot->offset_x + across);
    anim_slot->offset_y = (s16)(anim_slot->offset_y + down);
}

/*
 * @routine C1:CB1A BattleGfxAnimShowDie
 * WHAT IT DOES: Script command: makes the slot show the face a thrown die came up with. The parameter is the die, 0 to
 * 2.
 */
void BattleGfxAnimShowDie(void)
{
    anim_slot->picture_added = die_face_pictures[dice_faces[anim_script[1]]];
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:CE2E BattleGfxAnimAddCircle
 * WHAT IT DOES: Adds a point of a circle to the slot's offset.
 */
static void add_circle(u8 angle, u8 size)
{
    add_offset(BattleGfxSineTimesByte(angle, size), BattleGfxSineTimesByte((u8)(angle + QUARTER_TURN), size));
}

/*
 * @routine C1:CB5E BattleGfxAnimCircleWide
 * WHAT IT DOES: Script command: moves the slot around a wide circle, once round in 32 frames.
 */
void BattleGfxAnimCircleWide(void)
{
    add_circle((u8)(battle_frames * 8), 32);
}

/*
 * @routine C1:CE26 BattleGfxAnimCircleSmall
 * WHAT IT DOES: Script command: moves the slot around a small circle, once round in eight frames.
 */
void BattleGfxAnimCircleSmall(void)
{
    add_circle((u8)(battle_frames * 32), 16);
}

/* Half the height of the slot's picture less half that of its target, in dots. */
static s16 half_heights_apart(void)
{
    return (s16)(anim_slot->height * 8 - anim_slot->target_height * 4);
}

/*
 * @routine C2:B9C0 BattleGfxAlignBottoms
 * @routine C1:CBA9 BattleGfxAnimAlignBottoms
 * WHAT IT DOES: Script command: moves the slot so that its picture ends at the target's lower edge.
 */
void BattleGfxAnimAlignBottoms(void)
{
    anim_slot->y = (s16)(anim_slot->y - half_heights_apart());
}

/*
 * @routine C2:B999 BattleGfxAlignTops
 * @routine C1:CBAE BattleGfxAnimAlignTops
 * WHAT IT DOES: Script command: moves the slot so that its picture begins at the target's upper edge.
 */
void BattleGfxAnimAlignTops(void)
{
    anim_slot->y = (s16)(anim_slot->y + half_heights_apart());
}

/*
 * @routine C2:BBFA BattleGfxClearSlotOffset
 * @routine C1:CBD8 BattleGfxAnimClearOffset
 * WHAT IT DOES: Script command: puts the slot back on its place.
 */
void BattleGfxAnimClearOffset(void)
{
    anim_slot->offset_x = 0;
    anim_slot->offset_y = 0;
}

/*
 * @routine C1:CC01 BattleGfxAnimSwingValue
 * WHAT IT DOES: Works out how far a swinging slot is from the middle.
 * HOW: The first parameter is the swing's size; the bits of the third are always set in the angle: 0x80 gives only the
 * negative half of the wave.
 */
s16 BattleGfxAnimSwingValue(void)
{
    return BattleGfxSineTimesByte(anim_slot->shown.wave_angle | anim_script[3], anim_script[1]);
}

/*
 * @routine C1:CC24 BattleGfxAnimSwingAdvance
 * WHAT IT DOES: Turns a swinging slot's angle on by the second parameter and goes over all three.
 */
void BattleGfxAnimSwingAdvance(void)
{
    anim_slot->shown.wave_angle = (u8)(anim_slot->shown.wave_angle + anim_script[2]);
    anim_script += 3;
}

/*
 * @routine C1:CBF2 BattleGfxAnimSwingAcross
 * WHAT IT DOES: Script command: swings the slot from side to side.
 */
void BattleGfxAnimSwingAcross(void)
{
    anim_slot->offset_x = BattleGfxAnimSwingValue();
    BattleGfxAnimSwingAdvance();
}

/*
 * @routine C1:CC17 BattleGfxAnimSwingDown
 * WHAT IT DOES: Script command: swings the slot up and down.
 */
void BattleGfxAnimSwingDown(void)
{
    anim_slot->offset_y = BattleGfxAnimSwingValue();
    BattleGfxAnimSwingAdvance();
}

/*
 * @routine C1:CCDC BattleGfxAnimBob
 * WHAT IT DOES: Script command: adds a wave to the slot's offset down, by four times its angle, which then goes on by
 * one.
 */
void BattleGfxAnimBob(void)
{
    add_offset(0, BattleGfxSineTimesByte((u8)(anim_slot->shown.wave_angle * 4), 24));
    anim_slot->shown.wave_angle++;
}

/*
 * @routine C1:CEED BattleGfxAnimPlaceOnOwner
 * WHAT IT DOES: Script command: puts the slot on its owner, a party member, where he is drawn now, eight dots to the
 * right for his middle.
 */
void BattleGfxAnimPlaceOnOwner(void)
{
    const MemberFigure *member = BattleGfxSlotActingMember();

    anim_slot->x = (s16)(member->x + member->leap_x + member->shift_x + 8);
    anim_slot->y = (s16)(member->y + member->leap_y);
}

/*
 * @routine C1:CF12 BattleGfxAnimPlainPictures
 * WHAT IT DOES: Script command: shows the script's pictures as they are numbered, with nothing added.
 */
void BattleGfxAnimPlainPictures(void)
{
    anim_slot->picture_added = 0;
}

/*
 * @routine C1:CF19 BattleGfxAnimFlyFromMark
 * WHAT IT DOES: Script command: prepares a flight from the marked place to the slot's goal.
 */
void BattleGfxAnimFlyFromMark(void)
{
    anim_slot->start_x = anim_mark_x;
    anim_slot->start_y = anim_mark_y;
    BattleGfxAnimKeepFlight(anim_mark_x, anim_mark_y, seen_place(anim_slot->end_x), seen_place(anim_slot->end_y));
}

/*
 * @routine C1:CF42 BattleGfxAnimMarkPlace
 * WHAT IT DOES: Script command: marks the place where the slot's picture is.
 */
void BattleGfxAnimMarkPlace(void)
{
    anim_mark_x = seen_place((s16)(anim_slot->x + anim_slot->offset_x));
    anim_mark_y = seen_place((s16)(anim_slot->y + anim_slot->offset_y));
}

/*
 * @routine C1:CFC9 BattleGfxAnimFollowSlotBefore
 * WHAT IT DOES: Script command: puts the slot where the one before it is, with its start, goal and way of facing. The
 * very first slot has none before it.
 */
void BattleGfxAnimFollowSlotBefore(void)
{
    AnimSlot *slot = anim_slot;
    const AnimSlot *before;

    if (slot == anim_slots) {
        return;
    }
    before = slot - 1;
    slot->start_x = before->start_x;
    slot->start_y = before->start_y;
    slot->end_x = before->end_x;
    slot->end_y = before->end_y;
    slot->facing = before->facing;
    slot->hand = before->hand;
    slot->missed = before->missed;
    slot->x = before->x;
    slot->y = before->y;
    slot->offset_x = before->offset_x;
    slot->offset_y = before->offset_y;
}

/*
 * @routine C1:D12B BattleGfxAnimAimBesideTarget
 * WHAT IT DOES: Script command: aims the slot beside the feet of its target and turns its owner's flight that way.
 * HOW: The goal is 24 dots to the right of the target's middle, or to the left when the slot's pictures are mirrored,
 * and eight above its lower edge, but not off the screen. The direction is a little past the straight one.
 */
void BattleGfxAnimAimBesideTarget(void)
{
    enum { BESIDE = 24, PAST = 0x28, TURN_SPEED = 4 };
    u16 distance;
    s16 middle;
    s16 feet;

    if (figure_is_enemy(anim_slot->target)) {
        const EnemyFigure *enemy = &enemy_figures[enemy_of(anim_slot->target)];

        middle = enemy->middle_x;
        feet = enemy->feet_y;
    } else {
        const MemberFigure *member = &member_figures[anim_slot->target & 3];

        middle = member->middle_x;
        feet = member->feet_y;
    }
    middle = (s16)((anim_slot->facing & FACING_MIRRORED) != 0 ? middle - BESIDE : middle + BESIDE);
    anim_slot->end_x = seen_place(middle);
    anim_slot->end_y = seen_place((s16)(feet - 8));
    anim_slot->direction = (u8)(BattleGfxAnimMeasureMemberToTarget(&distance) + PAST);
    anim_turn_starts(TURN_SPEED);
}

/*
 * @routine C1:D364 BattleGfxAnimWaveDown
 * WHAT IT DOES: Makes the slot's offset down the sine of its second angle and turns that on by the parameter.
 */
static void wave_down(u8 size)
{
    anim_slot->offset_y = BattleGfxSineTimesByte(anim_slot->shown.wave_angle_2, size);
    anim_slot->shown.wave_angle_2 = (u8)(anim_slot->shown.wave_angle_2 + anim_script[1]);
    BattleGfxAnimSkipOne();
}

/*
 * @routine C1:D35E BattleGfxAnimWaveDownSmall
 * WHAT IT DOES: Script command: moves the slot up and down in a wave, 16 dots each way.
 */
void BattleGfxAnimWaveDownSmall(void)
{
    wave_down(32);
}

/*
 * @routine C1:D362 BattleGfxAnimWaveDownLarge
 * WHAT IT DOES: Script command: moves the slot up and down in a wave, 40 dots each way.
 */
void BattleGfxAnimWaveDownLarge(void)
{
    wave_down(80);
}

enum { FORWARD_LEFT = 0x7C, FORWARD_RIGHT = 0xFC, SCATTER_TURN_SPEED = 8 };

/*
 * @routine C1:D3AC BattleGfxAnimScatterAround
 * WHAT IT DOES: Script command: sends the slot off forward in a direction that is a little random.
 * HOW: To the left, or to the right with the second parameter added when it faces the other way; then 0 to 7 at random
 * and the first parameter.
 */
void BattleGfxAnimScatterAround(void)
{
    u8 spread = BattleGfxRandom() & 7;
    u8 ahead = anim_slot->facing != 0 ? (u8)(FORWARD_RIGHT + anim_script[2]) : FORWARD_LEFT;

    anim_turn_starts(SCATTER_TURN_SPEED);
    anim_slot->direction = (u8)(ahead + spread + anim_script[1]);
    anim_script += 2;
}

/*
 * @routine C1:D776 BattleGfxAnimScatterForward
 * WHAT IT DOES: Script command: the same without parameters.
 */
void BattleGfxAnimScatterForward(void)
{
    u8 spread = BattleGfxRandom() & 7;

    anim_turn_starts(SCATTER_TURN_SPEED);
    anim_slot->direction = (u8)((anim_slot->facing != 0 ? FORWARD_RIGHT : FORWARD_LEFT) + spread);
}

/*
 * @routine C1:D3E1 BattleGfxAnimSetPlace
 * WHAT IT DOES: Script command: puts the slot at a fixed place on the screen, across and down.
 */
void BattleGfxAnimSetPlace(void)
{
    anim_slot->x = anim_script[1];
    anim_slot->y = anim_script[2];
    anim_script += 2;
}

/*
 * @routine C1:D54B BattleGfxAnimSetCircleDepth
 * WHAT IT DOES: Script command: has a slot that goes round in a circle drawn behind the figure while it is on the far
 * side: the second and third quarter of its circle.
 */
void BattleGfxAnimSetCircleDepth(void)
{
    anim_slot->shown.behind = (u8)(anim_slot->orbit_angle + QUARTER_TURN) >= HALF_TURN;
}

/*
 * @routine C1:D62B BattleGfxAnimStandOnOwner
 * WHAT IT DOES: Script command: moves the slot so that it stands on its owner, and shows him behind it, everybody else
 * in front.
 * HOW: Down it gains eight times what the picture lacks to 16 tiles in height, less 44, or less 52 if it lacks nothing.
 * All battlers get the usual priority, then the owner and those nearer than he the one under the layer; for a party
 * member the last write takes his back.
 */
void BattleGfxAnimStandOnOwner(void)
{
    enum { FULL_HEIGHT = 16, LIFT = 44, LIFT_FULL = 52 };
    u8 lacking = (u8)(FULL_HEIGHT - shown_picture_height);

    anim_slot->y = (s16)(anim_slot->y + lacking * 8 - (lacking != 0 ? LIFT : LIFT_FULL));
    BattleGfxFiguresOver();
    BattleGfxFiguresFromUnder(anim_slot->owner);
    BattleGfxSlotActingMember()->priority = PRIORITY_OVER;
}

/*
 * @routine C1:D68B BattleGfxAnimClearAngles
 * WHAT IT DOES: Script command: sets the slot's two wave angles back to 0.
 */
void BattleGfxAnimClearAngles(void)
{
    anim_slot->shown.wave_angle = 0;
    anim_slot->shown.wave_angle_2 = 0;
}

/*
 * @routine C1:D695 BattleGfxAnimWindowOnSlot
 * WHAT IT DOES: Script command: puts the middle of the round window on the slot's picture.
 */
void BattleGfxAnimWindowOnSlot(void)
{
    round_window.middle_x = seen_place((s16)(anim_slot->x + anim_slot->offset_x));
    round_window.middle_y = seen_place((s16)(anim_slot->y + anim_slot->offset_y));
}

/*
 * @routine C1:D724 BattleGfxAnimSpiralAtRandom
 * WHAT IT DOES: Script command: begins a spiral at a random angle.
 */
void BattleGfxAnimSpiralAtRandom(void)
{
    anim_slot->orbit_angle = BattleGfxRandom();
    anim_slot->radius = 0;
}

/*
 * @routine C1:D731 BattleGfxAnimSpiralAtZero
 * WHAT IT DOES: Script command: begins a spiral at angle 0.
 */
void BattleGfxAnimSpiralAtZero(void)
{
    anim_slot->orbit_angle = 0;
    anim_slot->radius = 0;
}

/*
 * @routine C1:D73B BattleGfxAnimPlaceOnGoal
 * WHAT IT DOES: Script command: puts the slot at its goal.
 */
void BattleGfxAnimPlaceOnGoal(void)
{
    anim_slot->x = anim_slot->end_x;
    anim_slot->y = anim_slot->end_y;
}

/*
 * @routine C1:D750 BattleGfxAnimFollowFirstSlot
 * WHAT IT DOES: Script command: puts the slot where the first of its group of eight is.
 */
void BattleGfxAnimFollowFirstSlot(void)
{
    const AnimSlot *first = &anim_slots[(anim_slot - anim_slots) / SLOTS_EACH * SLOTS_EACH];

    anim_slot->x = first->x;
    anim_slot->y = first->y;
    anim_slot->offset_x = first->offset_x;
    anim_slot->offset_y = first->offset_y;
}

/*
 * @routine C1:D7C1 BattleGfxAnimLeapToEnd
 * WHAT IT DOES: Script command: takes a leaping member straight to the end of his leap: in steps of eight to the last
 * one short of the whole distance.
 */
void BattleGfxAnimLeapToEnd(void)
{
    enum { STEP = 8 };

    while (anim_slot->distance_gone + STEP < anim_slot->distance) {
        anim_slot->distance_gone = (u16)(anim_slot->distance_gone + STEP);
    }
    BattleGfxAnimMemberOnArc();
}

/*
 * @routine C1:D7E0 BattleGfxAnimSpiral
 * WHAT IT DOES: Script command: a frame of the slot going round in a circle that widens by one dot in each frame, to
 * 23.
 */
void BattleGfxAnimSpiral(void)
{
    enum { WIDEST = 48 };
    AnimSlot *slot = anim_slot;
    u8 radius = (u8)(slot->radius + 2);

    slot->offset_y = BattleGfxSineTimesByte(slot->orbit_angle, slot->radius);
    slot->offset_x = BattleGfxSineTimesByte((u8)(slot->orbit_angle + QUARTER_TURN), slot->radius);
    slot->orbit_angle = (u8)(slot->orbit_angle - 4);
    if (radius < WIDEST) {
        slot->radius = radius;
    }
}

/*
 * @routine C1:D96B BattleGfxAnimRandomOrbit
 * WHAT IT DOES: Script command: begins an orbit at a random angle, slanted at random. The slant is kept in the radius.
 */
void BattleGfxAnimRandomOrbit(void)
{
    anim_slot->orbit_angle = BattleGfxRandom();
    anim_slot->radius = BattleGfxRandom();
}

/*
 * @routine C1:D828 BattleGfxAnimSlantedOrbit
 * WHAT IT DOES: Script command: a frame of the slot going round in a slanted oval, 24 dots each way.
 * HOW: Down it goes by its angle with the bits of the slant turned over, across by the angle an eighth of a turn on.
 */
void BattleGfxAnimSlantedOrbit(void)
{
    enum { SIZE = 48, EIGHTH_TURN = 0x20 };
    AnimSlot *slot = anim_slot;

    slot->offset_y = BattleGfxSineTimesByte(slot->orbit_angle ^ slot->radius, SIZE);
    slot->offset_x = BattleGfxSineTimesByte((u8)(slot->orbit_angle + EIGHTH_TURN), SIZE);
    slot->orbit_angle = (u8)(slot->orbit_angle - 4);
}

/*
 * @routine C1:D8E8 BattleGfxAnimOffsetFromFlight
 * WHAT IT DOES: Script command: works the slot's offset out from its direction and the distance it has gone.
 */
void BattleGfxAnimOffsetFromFlight(void)
{
    BattleGfxAnimPlaceOnFlight();
}

/*
 * @routine C1:D8EF BattleGfxAnimSetSwirlMiddle
 * WHAT IT DOES: Script command: makes the slot's offset the middle of the swirl.
 */
void BattleGfxAnimSetSwirlMiddle(void)
{
    swirl_middle_x = anim_slot->offset_x;
    swirl_middle_y = anim_slot->offset_y;
}

/*
 * @routine C1:D904 BattleGfxAnimStartSwirl
 * WHAT IT DOES: Script command: prepares the swirl, in which picture and lines turn together.
 * HOW: All of it starts at 0 but the angle across, which is a sixteenth of a turn on. A random number is drawn and not
 * used, which moves the row of random numbers on.
 */
void BattleGfxAnimStartSwirl(void)
{
    enum { SIXTEENTH_TURN = 0x10, WAVE_HEIGHT = 8 };

    (void)BattleGfxRandom();
    swirl = (Swirl){ .angle_x = SIXTEENTH_TURN };
    swirl_middle_x = 0;
    swirl_middle_y = 0;
    BattleGfxMakeWaveInPairs(WAVE_HEIGHT);
    BattleGfxAnimClearLayerAWave();
}

/*
 * @routine C1:D935 BattleGfxAnimStartWeaponInHand
 * WHAT IT DOES: Script command: takes over the owner's leap as the slot's offset and begins a circle of his about it.
 * HOW: It begins half a turn on for one who looks to the left, 4 dots wide, and widens to half the target's width and
 * eight.
 */
void BattleGfxAnimStartWeaponInHand(void)
{
    const MemberFigure *member = BattleGfxSlotActingMember();

    anim_slot->offset_x = member->leap_x;
    anim_slot->offset_y = member->leap_y;
    anim_slot->circle_angle = member->facing_right ? 0 : HALF_TURN;
    anim_slot->circle_radius = 4;
    anim_slot->circle_widest = (u8)(anim_slot->target_width * 4 + 8);
}

/*
 * @routine C1:D9A6 BattleGfxAnimEndLeap
 * WHAT IT DOES: Script command: puts the slot's owner back on his place, and the slot too.
 */
void BattleGfxAnimEndLeap(void)
{
    MemberFigure *member = BattleGfxSlotActingMember();

    member->leap_x = 0;
    member->leap_y = 0;
    BattleGfxAnimClearOffset();
}

/*
 * @routine C1:D9BB BattleGfxAnimAimAtOwnerPlace
 * WHAT IT DOES: Script command: makes the owner's own place the slot's goal, for the leap back.
 */
void BattleGfxAnimAimAtOwnerPlace(void)
{
    const MemberFigure *member = BattleGfxSlotActingMember();

    anim_slot->end_x = (s16)(member->x + member->shift_x);
    anim_slot->end_y = member->y;
}
