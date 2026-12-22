/*
 * anim_homing.c: pictures and party members that home in on a target.
 *
 * In every frame the flight turns toward its goal, the shorter way round, but only so far; how far grows while it
 * flies, so that it reaches the goal in the end.
 */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

enum { NEAR = 4 };

/* Shared by all slots: two that home at once widen each other's turns. */
static u8 anim_turn_speed;              /* $60AF: how far a flight may turn in one frame */
static u8 anim_turn_count;              /* $60B0: counts the frames until that grows */

void anim_turn_starts(u8 speed)
{
    anim_turn_speed = speed;
    anim_turn_count = 0;
}

/*
 * @routine C1:E7CD BattleGfxAnimLimitTurn
 * WHAT IT DOES: Finds how far a homing slot turns in this frame, and lets later turns be wider.
 * HOW: The turn is the size of the difference between the way to the goal and the slot's, and at most the turning
 * speed. While that is below 16 it grows by one each time the count of frames has none of the mask's bits.
 */
static u8 limit_turn(s8 difference, u8 grow_mask)
{
    enum { WIDEST_GROWN = 16 };
    u8 turn = (u8)(difference < 0 ? -difference : difference);

    if (turn >= anim_turn_speed) {
        turn = anim_turn_speed;
    }
    if (anim_turn_speed < WIDEST_GROWN) {
        anim_turn_count++;
        if ((anim_turn_count & grow_mask) == 0) {
            anim_turn_speed++;
        }
    }
    return turn;
}

/* Turns the slot's way toward another, the shorter way round. */
static void turn_to(u8 way, u8 grow_mask)
{
    s8 difference = (s8)(way - anim_slot->direction);
    u8 turn = limit_turn(difference, grow_mask);

    anim_slot->direction = (u8)(difference < 0 ? anim_slot->direction - turn : anim_slot->direction + turn);
}

/* Whether the next step, the command's first parameter, would reach the goal. */
static bool at_goal(u16 distance)
{
    return distance < anim_script[0] + NEAR;
}

/*
 * @routine C1:DBA2 BattleGfxAnimHomePicture
 * WHAT IT DOES: Script command: flies the slot's picture one step toward its goal, turning as it goes.
 * HOW: Parameters: the step in dots, and how far to go back in the script for the next frame. The turn allowed grows
 * every eighth frame. Within a step and four dots of the goal the script goes on instead.
 */
void BattleGfxAnimHomePicture(void)
{
    enum { GROW_MASK = 7 };
    AnimSlot *slot = anim_slot;
    u8 step = anim_script[0];
    MeasuredLine line = BattleGfxMeasureLine(seen_place(slot->x), seen_place(slot->y), seen_place(slot->end_x),
                                             seen_place(slot->end_y));

    turn_to(line.angle, GROW_MASK);
    if (at_goal(line.length)) {
        anim_script++;
        return;
    }
    slot->x = (s16)(slot->x + BattleGfxSineTimes((u8)(slot->direction + QUARTER_TURN), step));
    slot->y = (s16)(slot->y + BattleGfxSineTimes(slot->direction, step));
    anim_script_back();
}

/*
 * @routine C1:E7FB BattleGfxAnimMeasureMemberToTarget
 * WHAT IT DOES: Measures the way from the slot's party member, where he is drawn now, to the slot's goal.
 */
u8 BattleGfxAnimMeasureMemberToTarget(u16 *distance)
{
    const MemberFigure *member = BattleGfxSlotActingMember();
    s16 x = (s16)(member->x + member->leap_x + member->shift_x);
    s16 y = (s16)(member->y + member->leap_y);
    MeasuredLine line = BattleGfxMeasureLine(seen_place(x), seen_place(y), seen_place(anim_slot->end_x),
                                             seen_place(anim_slot->end_y));

    *distance = line.length;
    return line.angle;
}

/* Lets a member that comes to the edge of the screen turn straight to his goal. */
static void turn_freely_at_edge(s16 place)
{
    enum { FIRST_INSIDE = 16, FIRST_OUTSIDE = 240, NO_LIMIT = 0xFF };

    if (place < FIRST_INSIDE || place >= FIRST_OUTSIDE) {
        anim_turn_speed = NO_LIMIT;
    }
}

/*
 * @routine C1:E843 BattleGfxAnimHomeMember
 * WHAT IT DOES: Script command: flies the slot's party member one step toward its goal, turning as he goes.
 * HOW: As BattleGfxAnimHomePicture does with a picture, but it is the member's leap that changes, and the turn allowed
 * grows every fourth frame. Within 16 dots of the screen's edges, or beyond them, any turn is allowed.
 */
void BattleGfxAnimHomeMember(void)
{
    enum { GROW_MASK = 3 };
    MemberFigure *member = BattleGfxSlotActingMember();
    u8 step = anim_script[0];
    u16 distance;
    u8 way = BattleGfxAnimMeasureMemberToTarget(&distance);

    turn_to(way, GROW_MASK);
    if (at_goal(distance)) {
        anim_script++;
        return;
    }
    member->leap_x = (s16)(member->leap_x + BattleGfxSineTimes((u8)(anim_slot->direction + QUARTER_TURN), step));
    turn_freely_at_edge((s16)(member->x + member->leap_x + member->shift_x));
    member->leap_y = (s16)(member->leap_y + BattleGfxSineTimes(anim_slot->direction, step));
    turn_freely_at_edge((s16)(member->y + member->leap_y));
    anim_script_back();
}
