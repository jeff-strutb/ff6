/*
 * anim_slot_flights.c: flights of an animation slot from one place to another.
 *
 * A slot flies from its start to its goal. The flight has a direction, 256 to the circle, a distance, and how far the
 * slot has come; its offset from its place follows from these.
 */
#include "btlgfx/btlgfx_anim_screen.h"
#include "btlgfx/btlgfx_anim_slots.h"

/*
 * @routine C1:F880 BattleGfxAnimSetGoal
 * WHAT IT DOES: Script command: gives the slot a fixed place on the screen to fly to, across and down. The first counts
 * from the right edge for a slot that faces the other way.
 */
void BattleGfxAnimSetGoal(void)
{
    u8 across = anim_script[0];

    anim_slot->end_x = anim_slot->facing != 0 ? 0xFF - across : across;
    anim_script++;
    anim_slot->end_y = anim_script[0];
}

/*
 * @routine C1:F961 BattleGfxAddInsideScreen
 * WHAT IT DOES: Adds an offset to a coordinate and keeps the sum on the screen, from 0 to 0xF8. In the original a sum
 * below 0 came out at the far edge.
 */
static u8 add_inside_screen(u8 place, s8 offset)
{
    enum { LAST = 0xF8 };
    int sum = place + offset;

    if (sum < 0) {
        return 0;
    }
    return sum < LAST ? (u8)sum : LAST;
}

/* A random place about the middle of a figure so many tiles wide or high. */
static u8 random_spot(u8 middle, u8 tiles)
{
    u8 half = (u8)(tiles / 2 * 4);
    u8 within = (u8)(BattleGfxRandom() * (u8)(half * 2) >> 8);

    return add_inside_screen(middle, (s8)(within - half));
}

/*
 * @routine C1:F8F3 BattleGfxAnimAimAtRandomSpot
 * WHAT IT DOES: Script command: measures the slot's flight to a random spot of its target's figure.
 */
void BattleGfxAnimAimAtRandomSpot(void)
{
    AnimSlot *slot = anim_slot;
    u8 goal_x = random_spot(seen_place(slot->end_x), slot->target_width);
    u8 goal_y = random_spot(seen_place(slot->end_y), slot->target_height);
    MeasuredLine line = BattleGfxMeasureLine(seen_place(slot->start_x), seen_place(slot->start_y), goal_x, goal_y);

    slot->direction = line.angle;
    slot->distance = line.length;
    slot->distance_gone = 0;
    anim_script--;
}

/*
 * @routine C1:F9FC BattleGfxAnimKeepFlight
 * WHAT IT DOES: Measures from one place to another and gives the slot the result; nothing of the distance is gone yet.
 */
void BattleGfxAnimKeepFlight(u8 start_x, u8 start_y, u8 goal_x, u8 goal_y)
{
    MeasuredLine line = BattleGfxMeasureLine(start_x, start_y, goal_x, goal_y);

    anim_slot->distance_across = line.across;
    anim_slot->direction = line.angle;
    anim_slot->distance = line.length;
    anim_slot->distance_gone = 0;
}

/*
 * @routine C1:F993 BattleGfxAnimMeasureBackward
 * WHAT IT DOES: Script command: measures the slot's flight from its goal to its start.
 */
void BattleGfxAnimMeasureBackward(void)
{
    const AnimSlot *slot = anim_slot;

    BattleGfxAnimKeepFlight(seen_place(slot->end_x), seen_place(slot->end_y),
                            seen_place(slot->start_x), seen_place(slot->start_y));
    anim_script--;
}

/*
 * @routine C1:F9AC BattleGfxAnimFlightDirection
 * WHAT IT DOES: Tells the direction from the slot's start to its goal. The slot itself is not changed.
 */
u8 BattleGfxAnimFlightDirection(void)
{
    const AnimSlot *slot = anim_slot;

    return BattleGfxMeasureLine(seen_place(slot->start_x), seen_place(slot->start_y),
                                seen_place(slot->end_x), seen_place(slot->end_y)).angle;
}

/*
 * @routine C1:F9B5 BattleGfxAnimTakeFlightEnds
 * @routine C1:F9F9 BattleGfxAnimMeasureFlight
 * WHAT IT DOES: Script command: measures the slot's flight from its start to its goal.
 */
void BattleGfxAnimMeasureFlight(void)
{
    const AnimSlot *slot = anim_slot;

    BattleGfxAnimKeepFlight(seen_place(slot->start_x), seen_place(slot->start_y),
                            seen_place(slot->end_x), seen_place(slot->end_y));
    anim_script--;
}

/* The sine of an angle times a distance, which can be more than the 255 that one multiplication takes. */
static s16 sine_times_distance(u8 angle, u16 distance)
{
    s16 way = 0;

    for (; distance > 0xFF; distance -= 0xFF) {
        way = (s16)(way + BattleGfxSineTimes(angle, 0xFF));
    }
    return (s16)(way + BattleGfxSineTimes(angle, (u8)distance));
}

/*
 * @routine C1:FA1C BattleGfxAnimPlaceOnFlight
 * WHAT IT DOES: Works out the slot's offset from its direction and the distance it has come.
 */
void BattleGfxAnimPlaceOnFlight(void)
{
    u16 gone = anim_slot->distance_gone;

    anim_slot->offset_x = sine_times_distance((u8)(anim_slot->direction + QUARTER_TURN), gone);
    anim_slot->offset_y = sine_times_distance(anim_slot->direction, gone);
}

/*
 * @routine C1:FA50 BattleGfxAnimSetDistance
 * WHAT IT DOES: Script command: puts the slot a given distance along its flight.
 */
void BattleGfxAnimSetDistance(void)
{
    anim_slot->distance_gone = anim_script[0];
    BattleGfxAnimPlaceOnFlight();
}

/*
 * @routine C1:FA5E BattleGfxAnimLeapForward
 * WHAT IT DOES: Script command: takes a party member a step along his flight on an arc, and goes back in the script
 * until he is there.
 * HOW: Parameters: the step, and how far to go back. The member and the slot are placed first, then the step is
 * counted.
 */
void BattleGfxAnimLeapForward(void)
{
    s16 arc = BattleGfxAnimMemberOnArc();

    if (anim_slot->distance_gone >= anim_slot->distance) {
        BattleGfxSlotActingMember()->shift_y = 0;
        anim_script++;
    } else {
        anim_slot->distance_gone = (u16)(anim_slot->distance_gone + anim_script[0]);
        anim_slot->offset_y = (s16)(anim_slot->offset_y + arc);
        anim_script_back();
    }
}

/*
 * @routine C1:FAA3 BattleGfxAnimLeapBack
 * WHAT IT DOES: Script command: takes a party member a step back along his flight on an arc, and goes back in the
 * script until he is home.
 * HOW: As the command before, with the distance going down; when it falls below 0 the member stands on his place.
 */
void BattleGfxAnimLeapBack(void)
{
    s16 arc = BattleGfxAnimMemberOnArc();
    s16 left = (s16)(anim_slot->distance_gone - anim_script[0]);

    anim_slot->distance_gone = left < 0 ? 0 : (u16)left;
    if (left < 0) {
        MemberFigure *member = BattleGfxSlotActingMember();

        member->leap_x = 0;
        member->leap_y = 0;
        member->shift_y = 0;
        anim_script++;
    } else {
        anim_slot->offset_y = (s16)(anim_slot->offset_y + arc);
        anim_script_back();
    }
}

/*
 * @routine C1:FAEE BattleGfxAnimFly
 * WHAT IT DOES: Script command: flies the slot a step straight on, and goes back in the script until it is there.
 * HOW: Parameters: the step, and how far to go back; with 0 the script goes on at once. The slot is placed first and
 * the step added after.
 */
void BattleGfxAnimFly(void)
{
    BattleGfxAnimPlaceOnFlight();
    anim_slot->distance_gone = (u16)(anim_slot->distance_gone + anim_script[0]);
    if (anim_slot->distance_gone >= anim_slot->distance || anim_script[1] == 0) {
        anim_script++;
    } else {
        anim_script_back();
    }
}

/*
 * @routine C1:FB30 BattleGfxAnimPlaceOnReturnFlight
 * WHAT IT DOES: Places a slot that flies to its goal and back in a bend.
 * HOW: Its angle runs through half a turn. The sine of it times the whole distance is how far the slot has come, so
 * that it is at the goal in the middle and home at the end. A second sine, 24 high and going round twice as fast, is
 * added down.
 */
static void place_on_return_flight(void)
{
    enum { BEND = 24, BEND_START = 0x90 };
    u8 bend_angle = (u8)((anim_slot->orbit_angle + QUARTER_TURN) * 2 + BEND_START);

    anim_slot->distance_gone = (u16)sine_times_distance(anim_slot->orbit_angle, anim_slot->distance);
    BattleGfxAnimPlaceOnFlight();
    anim_slot->offset_y = (s16)(anim_slot->offset_y + BattleGfxSineTimes(bend_angle, BEND));
}

/*
 * @routine C1:FB76 BattleGfxAnimFlyAndReturn
 * WHAT IT DOES: Script command: a frame of the flight to the goal and back, going back in the script until the slot is
 * home.
 * HOW: The second byte after the command says how far to go back. The angle grows by 3 each frame, by 2 when start and
 * goal lie 128 dots or more apart across. From the middle on the pictures are drawn behind the figure.
 */
void BattleGfxAnimFlyAndReturn(void)
{
    place_on_return_flight();
    anim_slot->orbit_angle = (u8)(anim_slot->orbit_angle + (anim_slot->distance_across >= 128 ? 2 : 3));
    if (anim_slot->orbit_angle >= HALF_TURN) {
        anim_script++;
        return;
    }
    if (anim_slot->orbit_angle >= QUARTER_TURN) {
        anim_slot->shown.behind = true;
    }
    anim_script_back();
}

/*
 * @routine C1:FBEA BattleGfxAnimStartReturnFlight
 * WHAT IT DOES: Script command: starts a flight past the target and back. The parameter is the angle to begin at.
 * HOW: The goal is moved on by half the target's width, away from the start, but not off the screen.
 */
void BattleGfxAnimStartReturnFlight(void)
{
    enum { RIGHT_EDGE = 0xF8 };
    AnimSlot *slot = anim_slot;
    u8 beyond = (u8)(slot->target_width * 4);
    u8 start_x = seen_place(slot->start_x);
    u8 goal_x = seen_place(slot->end_x);

    if (goal_x < start_x) {
        goal_x = goal_x > beyond ? (u8)(goal_x - beyond) : 0;
    } else if (goal_x + beyond > 0xFF) {
        goal_x = RIGHT_EDGE;
    } else {
        goal_x = (u8)(goal_x + beyond);
    }
    BattleGfxAnimKeepFlight(start_x, seen_place(slot->start_y), goal_x, seen_place(slot->end_y));
    slot->orbit_angle = anim_script[0];
    place_on_return_flight();
}
